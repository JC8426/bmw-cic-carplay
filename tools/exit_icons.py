"""Draw an original car silhouette for the CarPlay return button, offline."""
from pathlib import Path
import sys

from PIL import Image, ImageDraw


def draw(size):
    alpha = Image.new("L", (1024, 1024))
    pen = ImageDraw.Draw(alpha)
    pen.rounded_rectangle((92, 464, 932, 715), 95, 255)
    pen.polygon([(153, 489), (265, 294), (315, 269), (709, 269),
                 (759, 294), (871, 489)], 255)
    pen.polygon([(255, 457), (325, 337), (699, 337), (769, 457)], 0)
    for x in (151, 729):
        pen.rounded_rectangle((x, 531, x+144, 602), 32, 0)
        pen.rounded_rectangle((x, 650, x+144, 795), 38, 255)
    pen.rounded_rectangle((360, 569, 664, 642), 34, 0)
    icon = Image.new("RGBA", (size, size), "white")
    icon.putalpha(alpha.resize((size, size), Image.Resampling.LANCZOS))
    return icon


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    for size in (104, 156, 256):
        draw(size).save(folder / f"icon_{size}.png")
