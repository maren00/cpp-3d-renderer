"""Join the PPM files written by software_gallery and gl_viewer into the README figures.

Usage: python scripts/make_figures.py RENDER_DIR
"""
import sys
from pathlib import Path

from PIL import Image

FIGURES = {
    "hero": ["pipeline_wireframe", "pipeline_depth", "pipeline_phong", "gl_normal_map"],
    "rasterisation": ["raster_lines", "raster_circles", "raster_triangles"],
    "software_pipeline": ["pipeline_wireframe", "pipeline_no_depth", "pipeline_depth",
                          "pipeline_textured", "pipeline_phong"],
    "gl_lighting": ["gl_gouraud", "gl_phong", "gl_multiple_lights"],
    "gl_textures": ["gl_textured", "gl_specular_map", "gl_normal_map"],
}
GAP = 8


def main(source: Path) -> None:
    assets = Path(__file__).resolve().parent.parent / "assets"
    assets.mkdir(exist_ok=True)
    for name, panels in FIGURES.items():
        size = 320 if len(panels) > 3 else 400
        sheet = Image.new("RGB", (len(panels) * (size + GAP) - GAP, size), "white")
        for i, panel in enumerate(panels):
            image = Image.open(source / f"{panel}.ppm").resize((size, size), Image.Resampling.LANCZOS)
            sheet.paste(image, (i * (size + GAP), 0))
        sheet.save(assets / f"{name}.png", optimize=True)
    Image.open(source / "gl_materials.ppm").crop((0, 130, 800, 720)).save(assets / "gl_materials.png", optimize=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
