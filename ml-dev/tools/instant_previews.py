"""Generate missing 7D gallery files from existing Instant JPEGs. Requires Pillow."""
import argparse
from pathlib import Path
import re
import struct
import sys
from PIL import Image, ImageOps

WIDTH, HEIGHT = 720, 480
OFFSET = 54 + 256 * 4 + 64
SIZE = OFFSET + WIDTH * HEIGHT + 120 * 80 * 3


def encode(source):
    with Image.open(source) as image:
        if image.format != "JPEG":
            raise ValueError("not a JPEG")
        photo = ImageOps.exif_transpose(image).convert("RGB")
    photo.thumbnail((WIDTH, HEIGHT), Image.Resampling.LANCZOS)
    x = (WIDTH - photo.width) // 2
    canvas = Image.new("RGB", (WIDTH, HEIGHT))
    canvas.paste(photo, (x, (HEIGHT - photo.height) // 2))
    indexed = canvas.quantize(colors=240)
    # Match the 7D writer's top-down indexed BMP and FOP2 data.
    h = bytearray(OFFSET)
    struct.pack_into("<2sI4xIIiiHHIIiiI", h, 0, b"BM", SIZE, OFFSET, 40,
                     WIDTH, -HEIGHT, 1, 8, 0, WIDTH * HEIGHT, 2835, 2835, 256)
    rgb = indexed.getpalette()
    for i in range(min(240, len(rgb) // 3)):
        r, g, b = rgb[3*i:3*i+3]
        struct.pack_into("BBB", h, 54 + (i+1)*4, b, g, r)
    meta = OFFSET - 64
    struct.pack_into("<4sBxH", h, meta, b"FOP2", 255, 1)
    struct.pack_into("<HH", h, meta + 36, x, photo.width)
    pixels = indexed.tobytes().translate(bytes(range(1, 256)) + b"\0")
    return bytes(h) + pixels + canvas.resize((120, 80)).tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="card root or PC copy containing DCIM/INSTANT")
    args = parser.parse_args()
    base = args.root / "DCIM" / "INSTANT"
    if not base.is_dir():
        parser.error(f"Missing directory {base}")
    made = skipped = errors = 0
    for jpg in sorted(base.glob("*/*")):
        if not re.fullmatch(r"[0-9]{3}", jpg.parent.name) or not re.fullmatch(
                r"F[0-9]{2}_[0-9]{4}\.JPG", jpg.name, re.I):
            continue
        dest = args.root / "ML" / "INSTANT" / jpg.parent.name / (jpg.stem.upper() + ".FOS")
        if dest.exists():
            skipped += 1
            continue
        try:
            data = encode(jpg)
            dest.parent.mkdir(parents=True, exist_ok=True)
            with dest.open("xb") as out:
                out.write(data)
            made += 1
        except (OSError, ValueError) as exc:
            print(f"{jpg}: {exc}", file=sys.stderr)
            errors += 1
    print(f"Created {made}, kept {skipped}, errors {errors}")
    return int(errors > 0)


if __name__ == "__main__":
    sys.exit(main())
