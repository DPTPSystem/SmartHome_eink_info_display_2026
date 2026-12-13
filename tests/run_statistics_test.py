"""Build and run the statistics tests with ARM GCC and Unicorn."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB
from unicorn.arm_const import UC_ARM_REG_SP


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--toolchain", default="", help="ARM GCC bin directory")
    parser.add_argument("--runtime", action="store_true", help="Test runtime settings gating")
    parser.add_argument("--machine-packet", action="store_true", help="Test machine-room packet")
    parser.add_argument("--outdoor-runtime", action="store_true", help="Test outdoor measurements and radio")
    parser.add_argument("--machine-display", action="store_true", help="Test machine-room display fields")
    parser.add_argument("--heating", action="store_true", help="Test heating optimizer")
    args = parser.parse_args()
    gcc = str(Path(args.toolchain) / "arm-none-eabi-gcc")
    nm = str(Path(args.toolchain) / "arm-none-eabi-nm")
    root = Path(__file__).resolve().parents[1]
    project = root / "STM32F072" / ("SmartHome_Outdoor_2026" if args.outdoor_runtime
                                   else "SmartHome_2026")
    inc = [
        project / "Core" / "Inc",
        project / "Core" / "Src",
        project / "Drivers" / "BSP" / "EPD" / "UC8179",
        project / "Drivers" / "BSP" / "EPD" / "Platform" / "STM32F0",
        project / "Drivers" / "STM32F0xx_HAL_Driver" / "Inc",
        project / "Drivers" / "STM32F0xx_HAL_Driver" / "Inc" / "Legacy",
        project / "Drivers" / "CMSIS" / "Device" / "ST" / "STM32F0xx" / "Include",
        project / "Drivers" / "CMSIS" / "Include",
    ]
    with tempfile.TemporaryDirectory(prefix="statistics-test-") as temp:
        elf = Path(temp) / "test.elf"
        if args.machine_packet:
            indoor = project / "Core" / "Inc" / "machine_packet.h"
            outdoor = root / "STM32F072" / "SmartHome_Outdoor_2026" / "Core" / "Inc" / "machine_packet.h"
            if indoor.read_bytes() != outdoor.read_bytes():
                raise SystemExit("Indoor and outdoor packet headers differ")
            indoor_radio = project / "Core" / "Inc" / "nRF24L01.h"
            outdoor_radio = outdoor.with_name("nRF24L01.h")
            if indoor_radio.read_bytes() != outdoor_radio.read_bytes():
                raise SystemExit("Indoor and outdoor radio headers differ")
            if indoor.with_name("machine_control.h").read_bytes() != outdoor.with_name("machine_control.h").read_bytes():
                raise SystemExit("Indoor and outdoor control headers differ")
            if indoor.with_name("machine_history.h").read_bytes() != outdoor.with_name("machine_history.h").read_bytes():
                raise SystemExit("Indoor and outdoor history headers differ")
        sources = ([root / "tests" / "heating_optimizer_test.c"] if args.heating else
                   [root / "tests" / "machine_display_test.c"] if args.machine_display else
                   [root / "tests" / "outdoor_runtime_test.c"] if args.outdoor_runtime else
                   [root / "tests" / "machine_packet_test.c"] if args.machine_packet else
                   [root / "tests" / "settings_runtime_test.c"] if args.runtime else
                   [root / "tests" / "statistics_test.c",
                    project / "Core" / "Src" / "statistics.c",
                    project / "Core" / "Src" / "flash.c"])
        command = [
            gcc, *map(str, sources),
            "-mcpu=cortex-m0", "-mthumb", "-std=gnu11",
            "-DUSE_HAL_DRIVER", "-DSTM32F072xB",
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
        phoff, phentsize, phnum = fields[5], fields[9], fields[10]
        machine = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        machine.mem_map(0x08000000, 0x200000)
        machine.mem_map(0x20000000, 0x10000)
        for i in range(phnum):
            kind, offset, vaddr, _, size, _, _, _ = struct.unpack_from(
                "<IIIIIIII", data, phoff + i * phentsize
            )
            if kind == 1 and size:
                machine.mem_write(vaddr, data[offset:offset + size])
        symbols = {}
        for line in subprocess.check_output([nm, str(elf)], text=True, env=env).splitlines():
            parts = line.split()
            if len(parts) == 3:
                symbols[parts[2]] = int(parts[0], 16)
        machine.reg_write(UC_ARM_REG_SP, 0x2000FFF8)
        machine.emu_start(symbols["main"] | 1, symbols["test_done"] & ~1,
                          count=500_000_000)
        result = struct.unpack("<i", machine.mem_read(symbols["test_result"], 4))[0]
        if result != 1:
            raise SystemExit(f"Test failed at C line {result}")
        if args.heating:
            print("PASS: heating optimizer rules, defrost, learning, limits and persistence")
        elif args.machine_display:
            print("PASS: machine display positions, absolute difference and missing readings")
        elif args.outdoor_runtime:
            print("PASS: outdoor sensors, packet retries, acknowledgements and radio recovery")
        elif args.machine_packet:
            print("PASS: packet vectors, sensor validity, corrupt data and matching acknowledgements")
        elif args.runtime:
            print("PASS: runtime settings, LED and eight-sensor polling")
        else:
            print("PASS: measurements, recovery, interrupted writes, rollover and 31-day window")


if __name__ == "__main__":
    main()
