gimport argparse
import struct
import sys
from pathlib import Path


WIDTH = 800
HEIGHT = 480
OUTPUT_SIZE = WIDTH * HEIGHT // 8
LUMINANCE_THRESHOLD = 128000

PROJECT_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_INPUT = PROJECT_ROOT / "IMG" / "bg800x480.bmp"
DEFAULT_OUTPUT = (
    PROJECT_ROOT
    / "STM32F072"
    / "SmartHome_2026"
    / "Drivers"
    / "BSP"
    / "EPD"
    / "UC8179"
    / "bg800x480_1bit.h"
)


def read_bitmap(path):
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b"BM":
        raise ValueError(f"{path} is not a supported Windows BMP file")

    pixel_offset = struct.unpack_from("<I", data, 10)[0]
    dib_size = struct.unpack_from("<I", data, 14)[0]
    if dib_size < 40 or 14 + dib_size > len(data):
        raise ValueError("Only BMP files with a BITMAPINFOHEADER or later are supported")

    width, signed_height = struct.unpack_from("<ii", data, 18)
    planes, bits_per_pixel = struct.unpack_from("<HH", data, 26)
    compression = struct.unpack_from("<I", data, 30)[0]

    if width != WIDTH or abs(signed_height) != HEIGHT:
        raise ValueError(
            f"Expected an {WIDTH}x{HEIGHT} BMP; got {width}x{abs(signed_height)}"
        )
    if planes != 1:
        raise ValueError(f"Expected 1 BMP plane; got {planes}")
    if bits_per_pixel not in (1, 4, 8, 24, 32):
        raise ValueError(
            f"Unsupported BMP bit depth: {bits_per_pixel}; use 1, 4, 8, 24, or 32"
        )
    if compression != 0:
        raise ValueError("Compressed BMP files are not supported; save as uncompressed BMP")

    height = abs(signed_height)
    row_stride = ((width * bits_per_pixel + 31) // 32) * 4
    pixel_data_end = pixel_offset + row_stride * height
    if pixel_offset < 14 + dib_size or pixel_data_end > len(data):
        raise ValueError("BMP pixel data is incomplete or has an invalid offset")

    palette = None
    if bits_per_pixel <= 8:
        colors_used = struct.unpack_from("<I", data, 46)[0]
        palette_size = colors_used or (1 << bits_per_pixel)
        palette_start = 14 + dib_size
        palette_end = palette_start + palette_size * 4
        if palette_size > (1 << bits_per_pixel) or palette_end > pixel_offset:
            raise ValueError("BMP color palette is incomplete or invalid")
        palette = [
            (
                data[offset + 2],
                data[offset + 1],
                data[offset],
            )
            for offset in range(palette_start, palette_end, 4)
        ]

    output = bytearray()
    for y in range(height):
        source_y = y if signed_height < 0 else height - 1 - y
        row_start = pixel_offset + source_y * row_stride
        row = data[row_start : row_start + row_stride]

        packed_row = bytearray(width // 8)
        for x in range(width):
            if bits_per_pixel == 1:
                palette_index = (row[x // 8] >> (7 - (x % 8))) & 1
            elif bits_per_pixel == 4:
                packed_pixel = row[x // 2]
                palette_index = (
                    (packed_pixel >> 4) if x % 2 == 0 else (packed_pixel & 0x0F)
                )
            elif bits_per_pixel == 8:
                palette_index = row[x]

            if bits_per_pixel <= 8:
                if palette_index >= len(palette):
                    raise ValueError(
                        f"BMP pixel uses palette index {palette_index}, "
                        f"but the palette has only {len(palette)} entries"
                    )
                red, green, blue = palette[palette_index]
            else:
                pixel_offset_in_row = x * (bits_per_pixel // 8)
                blue = row[pixel_offset_in_row]
                green = row[pixel_offset_in_row + 1]
                red = row[pixel_offset_in_row + 2]

            luminance = 299 * red + 587 * green + 114 * blue
            if luminance < LUMINANCE_THRESHOLD:
                packed_row[x // 8] |= 0x80 >> (x % 8)

        output.extend(packed_row)

    if len(output) != OUTPUT_SIZE:
        raise ValueError(f"Internal conversion error: expected {OUTPUT_SIZE} bytes")
    return output


def make_header(image_data):
    lines = [
        "#ifndef BG800X480_1BIT_H",
        "#define BG800X480_1BIT_H",
        "",
        "#include <stdint.h>",
        "",
        f"static const uint8_t bg800x480_1bit[{OUTPUT_SIZE}] =",
        "{",
    ]

    for offset in range(0, len(image_data), 16):
        chunk = image_data[offset : offset + 16]
        values = ", ".join(f"0x{value:02X}U" for value in chunk)
        lines.append(f"  {values},")

    lines.extend(["};", "", "#endif", ""])
    return "\n".join(lines)


def write_header(path, contents):
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary_path = path.with_name(path.name + ".tmp")
    try:
        with temporary_path.open("w", encoding="ascii", newline="\n") as output_file:
            output_file.write(contents)
        temporary_path.replace(path)
    except OSError:
        if temporary_path.exists():
            temporary_path.unlink()
        raise


def parse_arguments():
    parser = argparse.ArgumentParser(
        description="Convert the 800x480 background BMP to the UC8179 C header."
    )
    parser.add_argument("--input", type=Path, default=DEFAULT_INPUT, help="source BMP")
    parser.add_argument(
        "--output", type=Path, default=DEFAULT_OUTPUT, help="generated C header"
    )
    return parser.parse_args()


def main():
    arguments = parse_arguments()
    try:
        image_data = read_bitmap(arguments.input)
        write_header(arguments.output, make_header(image_data))
    except (OSError, ValueError, struct.error) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1

    print(f"Generated {arguments.output} ({len(image_data)} image bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
