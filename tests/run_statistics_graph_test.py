"""Exercise the actual row renderer and partial-refresh driver on ARM."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

from unicorn import Uc, UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_THUMB
from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_SP


def save_png(path, rows):
    def chunk(name, data):
        body = name + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    raw = bytearray()
    for row in rows:
        raw.append(0)
        raw.extend(0 if row[x // 8] & (0x80 >> (x % 8)) else 255
                   for x in range(400, 793))
    path.write_bytes(
        b"\x89PNG\r\n\x1a\n" +
        chunk(b"IHDR", struct.pack(">IIBBBBB", 393, len(rows), 8, 0, 0, 0, 0)) +
        chunk(b"IDAT", zlib.compress(bytes(raw))) + chunk(b"IEND", b"")
    )


def save_screen_png(path, rows):
    def chunk(name, data):
        body = name + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    raw = bytearray()
    for row in rows:
        raw.append(0)
        raw.extend(255 if row[x // 8] & (0x80 >> (x % 8)) else 0
                   for x in range(800))
    path.write_bytes(
        b"\x89PNG\r\n\x1a\n" +
        chunk(b"IHDR", struct.pack(">IIBBBBB", 800, len(rows), 8, 0, 0, 0, 0)) +
        chunk(b"IDAT", zlib.compress(bytes(raw))) + chunk(b"IEND", b"")
    )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--toolchain", default="", help="ARM GCC bin directory")
    parser.add_argument("--mode", choices=("live", "demo", "off"), default="live")
    parser.add_argument("--preview", type=Path, help="Optional PNG preview path")
    parser.add_argument("--detail-preview", type=Path, help="Optional detailed page PNG")
    args = parser.parse_args()
    gcc = str(Path(args.toolchain) / "arm-none-eabi-gcc")
    nm = str(Path(args.toolchain) / "arm-none-eabi-nm")
    root = Path(__file__).resolve().parents[1]
    project = root / "STM32F072" / "SmartHome_2026"
    inc = [
        project / "Core" / "Inc",
        project / "Drivers" / "BSP" / "EPD" / "UC8179",
        project / "Drivers" / "STM32F0xx_HAL_Driver" / "Inc",
        project / "Drivers" / "STM32F0xx_HAL_Driver" / "Inc" / "Legacy",
        project / "Drivers" / "CMSIS" / "Device" / "ST" / "STM32F0xx" / "Include",
        project / "Drivers" / "CMSIS" / "Include",
    ]
    with tempfile.TemporaryDirectory(prefix="statistics-graph-test-") as temp:
        elf = Path(temp) / "test.elf"
        command = [
            gcc, str(root / "tests" / "statistics_graph_test.c"),
            str(project / "Core" / "Src" / "statistics_graph.c"),
            str(project / "Core" / "Src" / "app_ui.c"),
            str(project / "Drivers" / "BSP" / "EPD" / "UC8179" / "epd_uc8179.c"),
            str(project / "Drivers" / "BSP" / "EPD" / "UC8179" / "epd_uc8179_font_5x7.c"),
            "-mcpu=cortex-m0", "-mthumb", "-std=gnu11",
            "-DUSE_HAL_DRIVER", "-DSTM32F072xB",
            "-DSTATISTICS_MODE=STATISTICS_" + args.mode.upper(),
            *["-I" + str(path) for path in inc],
            "-ffunction-sections", "-fdata-sections", "-nostartfiles",
            "--specs=nano.specs", "--specs=nosys.specs",
            "-T" + str(project / "STM32F072CBTX_FLASH.ld"),
            "-Wl,--gc-sections", "-Wl,-e,main", "-o", str(elf),
        ]
        env = os.environ.copy()
        if args.toolchain:
            env["PATH"] = args.toolchain + os.pathsep + env["PATH"]
        subprocess.run(command, check=True, env=env)
        data = elf.read_bytes()
        fields = struct.unpack_from("<16sHHIIIIIHHHHHH", data)
        machine = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        machine.mem_map(0x08000000, 0x200000)
        machine.mem_map(0x20000000, 0x10000)
        for i in range(fields[10]):
            kind, offset, vaddr, _, size, _, _, _ = struct.unpack_from(
                "<IIIIIIII", data, fields[5] + i * fields[9]
            )
            if kind == 1 and size:
                machine.mem_write(vaddr, data[offset:offset + size])
        symbols = {}
        for line in subprocess.check_output([nm, str(elf)], text=True, env=env).splitlines():
            parts = line.split()
            if len(parts) == 3:
                symbols[parts[2]] = int(parts[0], 16)
        preview = []
        detail_preview = []

        def capture(machine, address, size, user_data):
            del address, size, user_data
            y = machine.reg_read(UC_ARM_REG_R1)
            if y != 11 + len(preview):
                raise RuntimeError("Unexpected preview row")
            preview.append(bytes(machine.mem_read(machine.reg_read(UC_ARM_REG_R0), 100)))

        capture_address = symbols["capture_preview"] & ~1
        machine.hook_add(UC_HOOK_CODE, capture, begin=capture_address, end=capture_address)

        def capture_detail(machine, address, size, user_data):
            del address, size, user_data
            y = machine.reg_read(UC_ARM_REG_R1)
            if y != len(detail_preview):
                raise RuntimeError("Unexpected detailed page row")
            detail_preview.append(bytes(machine.mem_read(machine.reg_read(UC_ARM_REG_R0), 100)))

        detail_address = symbols["capture_detail_screen"] & ~1
        machine.hook_add(UC_HOOK_CODE, capture_detail, begin=detail_address, end=detail_address)
        inversion = {phase: bytearray() for phase in range(1, 16)}

        def capture_inversion(machine, address, size, user_data):
            del address, size, user_data
            phase = machine.reg_read(UC_ARM_REG_R2)
            length = machine.reg_read(UC_ARM_REG_R1)
            inversion[phase].extend(machine.mem_read(machine.reg_read(UC_ARM_REG_R0), length))

        inversion_address = symbols["capture_inversion"] & ~1
        machine.hook_add(UC_HOOK_CODE, capture_inversion,
                         begin=inversion_address, end=inversion_address)
        machine.reg_write(UC_ARM_REG_SP, 0x2000FFF8)
        machine.emu_start(symbols["main"] | 1, symbols["test_done"] & ~1,
                          count=3_000_000_000)
        result = struct.unpack("<i", machine.mem_read(symbols["test_result"], 4))[0]
        if result != 1 or len(preview) != 218 or len(detail_preview) != 480:
            raise SystemExit(f"Graph test failed at C line {result}; rows: {len(preview)}, {len(detail_preview)}")
        for normal, dark, restored in ((1, 3, 5), (2, 4, 6)):
            if not inversion[normal] or inversion[normal] != inversion[restored]:
                raise SystemExit("Inversion test failed: restored frame differs")
            if bytes(b ^ 0xFF for b in inversion[normal]) != inversion[dark]:
                raise SystemExit("Inversion test failed: dark frame is not the complement")
        if len(inversion[7]) != 48000 or inversion[7] != inversion[8]:
            raise SystemExit("Clock settings incorrectly display an error")
        if len(inversion[9]) != 48000 or len(inversion[10]) != 48000 or inversion[9] == inversion[10]:
            raise SystemExit("Home page did not reflect the changed error")
        if (len(inversion[11]) != 48000 or len(inversion[12]) != 48000 or
                not any(inversion[11][y * 100 + 50:y * 100 + 53] !=
                        inversion[12][y * 100 + 50:y * 100 + 53]
                        for y in range(342, 366))):
            raise SystemExit("Sensor count change is not visible on the settings page")
        before, after = inversion[13], inversion[14]
        if len(before) != 48000 or len(after) != 48000:
            raise SystemExit("Missing floor sensor screen captures")
        for start, end in ((37, 97), (120, 180)):
            if not any((before[y * 100 + x // 8] ^ after[y * 100 + x // 8]) &
                       (0x80 >> (x % 8)) for y in range(444, 460)
                       for x in range(start, end)):
                raise SystemExit(f"Floor sensor value not rendered at x={start}")
        partial = inversion[15]
        if len(partial) != 81 * 16:
            raise SystemExit("Unexpected floor partial refresh size")
        for y in range(444, 460):
            for x in range(32, 680):
                mask = 0x80 >> (x % 8)
                if (partial[(y - 444) * 81 + (x - 32) // 8] ^ after[y * 100 + x // 8]) & mask:
                    raise SystemExit(f"Floor partial refresh differs at ({x}, {y})")
        if any((before[y * 100 + x // 8] ^ after[y * 100 + x // 8]) &
               (0x80 >> (x % 8)) for y in range(444, 460)
               for x in range(181, 678)):
            raise SystemExit("Floor sensors 1/2 changed another sensor's field")
        if args.preview:
            save_png(args.preview, preview)
        if args.detail_preview:
            save_screen_png(args.detail_preview, detail_preview)
        print(f"PASS: chart, partial/full refresh, dates and {args.mode} UI updates")


if __name__ == "__main__":
    main()
