"""Exercise the real DS18B20 driver against emulated GPIO and SysTick."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from unicorn import (Uc, UC_ARCH_ARM, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_MODE_MCLASS, UC_MODE_THUMB)
from unicorn.arm_const import UC_ARM_REG_R1, UC_ARM_REG_SP


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--toolchain", default="", help="ARM GCC bin directory")
    parser.add_argument("--optimization", choices=("0", "2"), default="0")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    project = root / "STM32F072" / "SmartHome_2026"
    gcc = str(Path(args.toolchain) / "arm-none-eabi-gcc")
    nm = str(Path(args.toolchain) / "arm-none-eabi-nm")
    inc = [project / "Core" / "Inc",
           project / "Drivers" / "STM32F0xx_HAL_Driver" / "Inc",
           project / "Drivers" / "CMSIS" / "Device" / "ST" / "STM32F0xx" / "Include",
           project / "Drivers" / "CMSIS" / "Include"]
    env = os.environ.copy()
    if args.toolchain:
        env["PATH"] = args.toolchain + os.pathsep + env["PATH"]
    scratchpad = [0x78, 0x01, 0x4B, 0x46, 0x7F, 0xFF, 0x0C, 0x10]
    crc = 0
    for value in scratchpad:
        for _ in range(8):
            mix = (crc ^ value) & 1
            crc = (crc >> 1) ^ (0x8C if mix else 0)
            value >>= 1
    scratchpad.append(crc)
    bits = [(byte >> bit) & 1 for byte in scratchpad for bit in range(8)]

    with tempfile.TemporaryDirectory(prefix="ds18b20-test-") as temp:
        elf = Path(temp) / "test.elf"
        subprocess.run([
            gcc, str(root / "tests" / "ds18b20_test.c"),
            str(project / "Core" / "Src" / "ds18b20.c"),
            str(project / "Drivers" / "STM32F0xx_HAL_Driver" / "Src" / "stm32f0xx_hal_gpio.c"),
            "-mcpu=cortex-m0", "-mthumb", "-O" + args.optimization, "-std=gnu11",
            "-DUSE_HAL_DRIVER", "-DSTM32F072xB", *["-I" + str(path) for path in inc],
            "-ffunction-sections", "-fdata-sections", "-nostartfiles",
            "--specs=nano.specs", "--specs=nosys.specs",
            "-T" + str(project / "STM32F072CBTX_FLASH.ld"),
            "-Wl,--gc-sections", "-Wl,-e,main", "-o", str(elf),
        ], check=True, env=env)
        symbols = {}
        for line in subprocess.check_output([nm, str(elf)], text=True, env=env).splitlines():
            parts = line.split()
            if len(parts) == 3:
                symbols[parts[2]] = int(parts[0], 16)
        data = elf.read_bytes()
        fields = struct.unpack_from("<16sHHIIIIIHHHHHH", data)
        machine = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        machine.mem_map(0x08000000, 0x200000)
        machine.mem_map(0x20000000, 0x10000)
        machine.mem_map(0x48000000, 0x10000)
        machine.mem_map(0xE000E000, 0x1000)
        for i in range(fields[10]):
            kind, offset, vaddr, _, size, _, _, _ = struct.unpack_from(
                "<IIIIIIII", data, fields[5] + i * fields[9])
            if kind == 1 and size:
                machine.mem_write(vaddr, data[offset:offset + size])
        machine.mem_write(0xE000E014, struct.pack("<I", 47999))
        samples = []
        cycles = 0
        read_pin = symbols["HAL_GPIO_ReadPin"] & ~1
        current_pin = 0
        low_start = {}
        sample_ticks = []
        pulse_ticks = []

        def instruction(uc, address, size, user_data):
            nonlocal cycles, current_pin
            del size, user_data
            cycles += 2
            if address == read_pin:
                current_pin = uc.reg_read(UC_ARM_REG_R1)

        def peripheral_read(uc, access, address, size, value, user_data):
            del access, size, value, user_data
            if address == 0xE000E018:
                uc.mem_write(address, struct.pack("<I", 47999 - cycles % 48000))
            elif address == 0x48000410:
                index = len(samples)
                if index < 4 * 74:
                    within_sensor = index % 74
                    level = 0 if within_sensor < 2 else bits[within_sensor - 2]
                    if within_sensor >= 2:
                        sample_ticks.append(cycles - low_start[current_pin])
                elif index == 4 * 74:
                    level = 1
                elif index == 4 * 74 + 1:
                    level = 0
                elif index < 4 * 74 + 74:
                    bit_index = index - (4 * 74 + 2)
                    level = bits[bit_index] ^ (bit_index == 71)
                else:
                    level = 1
                samples.append(current_pin)
                uc.mem_write(address, struct.pack("<I", current_pin if level else 0))

        def gpio_write(uc, access, address, size, value, user_data):
            del access, size, user_data
            previous = struct.unpack("<I", uc.mem_read(address, 4))[0]
            for pin in (5, 8, 12, 13):
                shift = pin * 2
                old_mode = (previous >> shift) & 3
                new_mode = (value >> shift) & 3
                if old_mode != 1 and new_mode == 1:
                    low_start[1 << pin] = cycles
                elif old_mode == 1 and new_mode != 1:
                    pulse_ticks.append(cycles - low_start[1 << pin])

        machine.hook_add(UC_HOOK_CODE, instruction)
        machine.hook_add(UC_HOOK_MEM_READ, peripheral_read,
                         begin=0xE000E018, end=0xE000E01B)
        machine.hook_add(UC_HOOK_MEM_READ, peripheral_read,
                         begin=0x48000410, end=0x48000413)
        machine.hook_add(UC_HOOK_MEM_WRITE, gpio_write,
                         begin=0x48000400, end=0x48000403)
        machine.reg_write(UC_ARM_REG_SP, 0x2000FFF8)
        machine.emu_start(symbols["main"] | 1, symbols["test_done"] & ~1,
                          count=500_000_000)
        result = struct.unpack("<i", machine.mem_read(symbols["test_result"], 4))[0]
        if result != 1:
            raise SystemExit(f"DS18B20 test failed at C line {result}")
        expected = [1 << pin for pin in (5, 8, 12, 13) for _ in range(74)]
        if samples[:len(expected)] != expected or len(samples) != len(expected) + 82:
            raise SystemExit("DS18B20 test used unexpected GPIO pins or sample count")
        if not sample_ticks or min(sample_ticks) < 48 or max(sample_ticks) >= 15 * 48:
            raise SystemExit(f"Simulated read sampling outside 1-15 us: {min(sample_ticks)}-{max(sample_ticks)} ticks")
        command_bits = lambda byte: [(byte >> bit) & 1 for bit in range(8)]
        pulse_types = (["reset"] + command_bits(0xCC) + command_bits(0x44) +
                       ["reset"] + command_bits(0xCC) + command_bits(0xBE) + [1] * 72)
        if len(pulse_ticks) < len(pulse_types) * 4:
            raise SystemExit("Missing simulated one-wire pulses")
        for index, duration in enumerate(pulse_ticks[:len(pulse_types) * 4]):
            pulse = pulse_types[index % len(pulse_types)]
            low, high = (480, 960) if pulse == "reset" else (1, 15) if pulse == 1 else (60, 120)
            if not low * 48 <= duration <= high * 48:
                raise SystemExit(f"Simulated {pulse} pulse outside {low}-{high} us: {duration} ticks")
        print(f"PASS: PB5/PB8/PB12/PB13 one-wire transactions, CRC and IRQ restoration (-O{args.optimization})")


if __name__ == "__main__":
    main()
