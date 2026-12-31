from PIL import Image, ImageDraw, ImageFont
import sys
S = 256
im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(im)
d.rounded_rectangle((14, 14, S - 14, S - 14), radius=40, fill=(46, 40, 34, 255), outline=(200, 150, 60, 255), width=10)
d.polygon([(150, 30), (92, 140), (132, 140), (104, 228), (176, 110), (134, 110), (168, 30)], fill=(250, 196, 60, 255))
try:
    f = ImageFont.truetype("DejaVuSans-Bold.ttf", 78)
except OSError:
    f = ImageFont.load_default()
d.text((36, 150), "WR", font=f, fill=(235, 225, 205, 255))
im.save(sys.argv[1], sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (256, 256)])
