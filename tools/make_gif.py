
import argparse
from pathlib import Path

from PIL import Image

DEFAULT_FRAME_COUNT = 72
MAXIMUM_FRAME_COUNT = 360
PREVIEW_SIZE = (480, 360)
FRAME_DELAY_MS = 40
MODES = ("level1", "level2", "level3", "level4", "opengl", "near", "clip_wire", "clip_solid")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=MODES)
    parser.add_argument("count", nargs="?", type=int, default=DEFAULT_FRAME_COUNT)
    args = parser.parse_args()
    if not 1 <= args.count <= MAXIMUM_FRAME_COUNT:
        parser.error(f"Число кадров должно быть от 1 до {MAXIMUM_FRAME_COUNT}.")

    frames = []
    for frame_number in range(1, args.count + 1):
        path = Path("frames") / args.mode / f"frame_{frame_number:04}.ppm"
        try:
            with Image.open(path) as frame:
                preview = frame.resize(PREVIEW_SIZE, Image.Resampling.LANCZOS)
                frames.append(preview.quantize(colors=256))
        except OSError as error:
            parser.exit(1, f"Не удалось прочитать {path}: {error}\n")

    output = Path("animations") / f"{args.mode}.gif"
    output.parent.mkdir(exist_ok=True)
    frames[0].save(output, save_all=True, append_images=frames[1:],
                   duration=FRAME_DELAY_MS, loop=0, disposal=2, optimize=False)
    print(output)


if __name__ == "__main__":
    main()
