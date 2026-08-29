#!/usr/bin/env python3
"""Extract the game's icon and save it as a PNG (Python standard library only).

The icon is taken from the resources of hazard.exe inside hazard.pak (LZSS-compressed there),
or from any .ico / .exe file given directly:

    python3 tools/extract_icon.py                                   # assets/hazard.pak -> assets/icon-1024.png
    python3 tools/extract_icon.py --pak path/hazard.pak --entry hazard.exe -o icon.png
    python3 tools/extract_icon.py --file HAZARD.ICO --size 512 -o icon.png
    python3 tools/extract_icon.py --list                            # show the icons found

The icon (32x32, 16 colours in the original) is scaled up with nearest-neighbour sampling, so the
pixels stay sharp; --size must be a multiple of the icon size for an exact result. Transparent
pixels stay transparent unless --background RRGGBB fills them (iOS shows transparency as black).
"""
from __future__ import annotations

import argparse
import struct
import sys
import zlib
from pathlib import Path

RT_ICON = 3
RT_GROUP_ICON = 14


def read_pak_entry(pak_path: Path, entry_name: str) -> bytes:
    data = pak_path.read_bytes()
    directory_offset, count = struct.unpack_from("<ii", data, len(data) - 9)
    p = directory_offset
    for _ in range(count):
        name_length, compressed = data[p], data[p + 1]
        start, stored_size, size = struct.unpack_from("<iii", data, p + 2)
        name = data[p + 14:p + 14 + name_length].decode("latin-1")
        p += 15 + name_length
        if name.lower() == entry_name.lower():
            raw = data[start:start + stored_size]
            return lzss_decompress(raw, size) if compressed == 1 else raw[:size]
    raise SystemExit(f"{entry_name} not found in {pak_path}")


def lzss_decompress(src: bytes, size: int) -> bytes:
    """The engine's LZSS: 8 flags per control byte, 0x2000 window."""
    window = bytearray(0x2000)
    out = bytearray()
    ip, count = 0, 0
    while len(out) < size and ip < len(src):
        control = src[ip]
        ip += 1
        for _ in range(8):
            if len(out) >= size or ip >= len(src):
                break
            if control & 1:
                pair = src[ip] | (src[ip + 1] << 8)
                ip += 2
                start = (count - (pair & 0xFFF)) & 0xFFFF
                for k in range((pair >> 12) + 2):
                    value = window[(start + k) & 0x1FFF]
                    window[count & 0x1FFF] = value
                    out.append(value)
                    count += 1
            else:
                value = src[ip]
                ip += 1
                window[count & 0x1FFF] = value
                out.append(value)
                count += 1
            control >>= 1
    return bytes(out[:size])


# ─── Icons from a Windows executable (PE resources) or an .ico file ─────────

def icons_from_exe(exe: bytes) -> list[bytes]:
    """Returns the icon images (DIB or PNG data) of the first icon group, largest first."""
    pe = struct.unpack_from("<I", exe, 0x3C)[0]
    if exe[pe:pe + 4] != b"PE\0\0":
        raise SystemExit("not a Windows executable")
    sections, optional_size = struct.unpack_from("<H12xH", exe, pe + 6)
    optional = pe + 24
    magic = struct.unpack_from("<H", exe, optional)[0]
    directories = optional + (96 if magic == 0x10B else 112)
    resource_rva = struct.unpack_from("<I", exe, directories + 2 * 8)[0]
    if resource_rva == 0:
        raise SystemExit("the executable has no resources")

    section_table = optional + optional_size
    mapping = []
    for i in range(sections):
        size, rva, raw_size, raw_offset = struct.unpack_from("<IIII", exe, section_table + i * 40 + 8)
        mapping.append((rva, max(size, raw_size), raw_offset))

    def offset(rva: int) -> int:
        for start, size, raw in mapping:
            if start <= rva < start + size:
                return rva - start + raw
        raise SystemExit(f"RVA {rva:#x} outside the sections")

    base = offset(resource_rva)

    def entries(directory: int) -> list[tuple[int, int, bool]]:
        named, numbered = struct.unpack_from("<HH", exe, base + directory + 12)
        out = []
        for i in range(named + numbered):
            ident, target = struct.unpack_from("<II", exe, base + directory + 16 + i * 8)
            out.append((ident, target & 0x7FFFFFFF, bool(target & 0x80000000)))
        return out

    def first_data(directory: int) -> bytes:
        # descend to the first language entry, then read its data entry
        ident, target, is_dir = entries(directory)[0]
        while is_dir:
            ident, target, is_dir = entries(target)[0]
        data_rva, size = struct.unpack_from("<II", exe, base + target)
        start = offset(data_rva)
        return exe[start:start + size]

    types = {ident: target for ident, target, _ in entries(0)}
    if RT_GROUP_ICON not in types or RT_ICON not in types:
        raise SystemExit("the executable contains no icon")
    icons_by_id = {ident: target for ident, target, _ in entries(types[RT_ICON])}

    group = first_data(entries(types[RT_GROUP_ICON])[0][1])
    count = struct.unpack_from("<H", group, 4)[0]
    found = []
    for i in range(count):
        width, height, _, _, _, bits, _, icon_id = struct.unpack_from("<BBBBHHIH", group, 6 + i * 14)
        if icon_id in icons_by_id:
            found.append(((width or 256) * (height or 256), bits, first_data(icons_by_id[icon_id])))
    found.sort(key=lambda item: (item[0], item[1]), reverse=True)
    return [image for _, _, image in found]


def icons_from_ico(ico: bytes) -> list[bytes]:
    reserved, kind, count = struct.unpack_from("<HHH", ico, 0)
    if reserved != 0 or kind != 1:
        raise SystemExit("not an .ico file")
    found = []
    for i in range(count):
        width, height, _, _, _, bits, size, start = struct.unpack_from("<BBBBHHII", ico, 6 + i * 16)
        found.append(((width or 256) * (height or 256), bits, ico[start:start + size]))
    found.sort(key=lambda item: (item[0], item[1]), reverse=True)
    return [image for _, _, image in found]


def decode_dib(dib: bytes) -> tuple[int, int, list[tuple[int, int, int, int]]]:
    """Icon bitmap (BITMAPINFOHEADER, colour image + 1-bit mask, bottom-up) -> RGBA rows top-down."""
    header, width, double_height, _, bits = struct.unpack_from("<IiiHH", dib, 0)
    height = double_height // 2
    colours = struct.unpack_from("<I", dib, 32)[0] or (1 << bits if bits <= 8 else 0)
    palette_start = header
    palette = [tuple(dib[palette_start + 4 * i:palette_start + 4 * i + 3]) for i in range(colours)]  # B, G, R
    image_start = palette_start + 4 * colours
    row_bytes = ((width * bits + 31) // 32) * 4
    mask_start = image_start + row_bytes * height
    mask_row_bytes = ((width + 31) // 32) * 4

    pixels = []
    for y in range(height - 1, -1, -1):  # bitmap rows are stored bottom-up
        row = dib[image_start + y * row_bytes:image_start + (y + 1) * row_bytes]
        mask = dib[mask_start + y * mask_row_bytes:mask_start + (y + 1) * mask_row_bytes]
        for x in range(width):
            if bits == 32:
                b, g, r, a = row[4 * x:4 * x + 4]
            elif bits == 24:
                b, g, r = row[3 * x:3 * x + 3]
                a = 255
            else:
                bit_offset = x * bits
                index = (row[bit_offset // 8] >> (8 - bits - bit_offset % 8)) & ((1 << bits) - 1)
                b, g, r = palette[index]
                a = 255
            if bits != 32 and mask and (mask[x // 8] >> (7 - x % 8)) & 1:
                a = 0  # the AND mask marks transparent pixels
            pixels.append((r, g, b, a))
    return width, height, pixels


# ─── PNG output ─────────────────────────────────────────────────────────────

def write_png(path: Path, width: int, height: int, pixels: list[tuple[int, int, int, int]]) -> None:
    rows = bytearray()
    for y in range(height):
        rows.append(0)  # filter: none
        for r, g, b, a in pixels[y * width:(y + 1) * width]:
            rows += bytes((r, g, b, a))

    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))  # 8-bit RGBA
    png += chunk(b"IDAT", zlib.compress(bytes(rows), 9))
    png += chunk(b"IEND", b"")
    path.write_bytes(png)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--pak", type=Path, default=Path("assets/hazard.pak"), help="archive (default: %(default)s)")
    parser.add_argument("--entry", default="hazard.exe", help="file inside the archive (default: %(default)s)")
    parser.add_argument("--file", type=Path, help="use this .ico or .exe file instead of the archive")
    parser.add_argument("--size", type=int, default=1024, help="output width and height (default: %(default)s)")
    parser.add_argument("--background", help="fill transparent pixels with this colour, e.g. 000000")
    parser.add_argument("--list", action="store_true", help="only list the icon images found")
    parser.add_argument("-o", "--output", type=Path, default=Path("assets/icon-1024.png"), help="(default: %(default)s)")
    args = parser.parse_args()

    if args.file:
        source = args.file.read_bytes()
        label = str(args.file)
    else:
        source = read_pak_entry(args.pak, args.entry)
        label = f"{args.pak}:{args.entry}"
    images = icons_from_ico(source) if source[:4] == b"\0\0\1\0" else icons_from_exe(source)
    if not images:
        raise SystemExit(f"no icon in {label}")

    if args.list:
        for image in images:
            if image[:8] == b"\x89PNG\r\n\x1a\n":
                width, height = struct.unpack_from(">II", image, 16)
                print(f"{width}x{height} PNG")
            else:
                width, double_height, _, bits = struct.unpack_from("<iiHH", image, 4)
                print(f"{width}x{double_height // 2}, {bits} bits per pixel")
        return

    image = images[0]
    if image[:8] == b"\x89PNG\r\n\x1a\n":
        raise SystemExit("the largest icon is stored as PNG; scaling PNG input is not supported")
    width, height, pixels = decode_dib(image)

    if args.background:
        fill = tuple(bytes.fromhex(args.background))
        pixels = [p if p[3] == 255 else fill + (255,) for p in pixels]

    size = args.size
    scaled = [pixels[(y * height // size) * width + (x * width // size)] for y in range(size) for x in range(size)]
    args.output.parent.mkdir(parents=True, exist_ok=True)
    write_png(args.output, size, size, scaled)
    print(f"{label}: {width}x{height} icon -> {args.output} ({size}x{size})")
    if size % width or size % height:
        print("note: --size is not a multiple of the icon size, so the pixels are not all equally wide",
              file=sys.stderr)


if __name__ == "__main__":
    main()
