"""Gathers the rendered pieces into art/images, which is built into the plugin. Usage: pack.py rendered_folder. The knobs and levers are Plucked Sound's."""
import sys, os
from PIL import Image
src = sys.argv[1]; dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), "images"); os.makedirs(dst, exist_ok=True)
i = Image.open(os.path.join(src, "window.png")).convert("RGBA"); b = Image.new("RGBA", i.size, (0, 0, 0, 255)); b.alpha_composite(i); b.convert("RGB").save(os.path.join(dst, "window.jpg"), quality=91)      # twice the size of the window as designed
for n in ("ours", "own", "pulley"): Image.open(os.path.join(src, n + ".png")).convert("RGBA").save(os.path.join(dst, n + ".png"))
