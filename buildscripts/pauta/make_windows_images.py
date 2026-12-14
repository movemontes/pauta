"""Pauta for Windows: makes the .ico files and the installer pictures from the Mac artwork.

Writes (run from anywhere, needs Pillow):
  share/icons/AppIcon/PautaAppIcon.ico            app icon (Pauta.exe, Start menu, Settings > Apps)
  share/icons/AppIcon/PautaDocIcon.ico            score files (.mscz, .mscx) in the File Explorer
  buildscripts/packaging/Windows/Installer/installer_banner_wix.png      top strip of the installer pages
  buildscripts/packaging/Windows/Installer/installer_background_wix.png  first and last installer page
Same sizes as the originals (2x the WiX sizes, 493x58 and 493x312). Treco style: blue, white, black.
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ICONS = os.path.join(ROOT, "share", "icons", "AppIcon")
INSTALLER = os.path.join(ROOT, "buildscripts", "packaging", "Windows", "Installer")
TITLE_FONT = os.path.join(ROOT, "src", "framework", "ui", "data", "PautaTitulo-Regular.ttf")
BLUE, WHITE, BLACK, PAPER = (0, 0, 255), (255, 255, 255), (0, 0, 0), (247, 247, 247)
ICO_SIZES = [(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]


def ico(png_name, ico_name):
    img = Image.open(os.path.join(ICONS, png_name)).convert("RGBA")
    img.save(os.path.join(ICONS, ico_name), sizes=ICO_SIZES)


def logo(height):
    img = Image.open(os.path.join(ICONS, "PautaAppIcon_1024.png")).convert("RGBA")
    return img.resize((height, height), Image.LANCZOS)


def background():
    w, h, panel = 986, 624, 324
    img = Image.new("RGB", (w, h), PAPER)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, panel - 1, h - 1], fill=BLUE)
    icon = logo(150)
    img.paste(icon, ((panel - 150) // 2, 170), icon)
    font = ImageFont.truetype(TITLE_FONT, 64)
    text = "Pauta"
    tw = d.textlength(text, font=font)
    x, y = (panel - tw) / 2, 350
    d.text((x + 5, y + 5), text, font=font, fill=BLACK)  # hard shadow, like the icon
    d.text((x, y), text, font=font, fill=WHITE)
    return img


def banner():
    w, h = 986, 116
    img = Image.new("RGB", (w, h), WHITE)
    icon = logo(84)
    img.paste(icon, (w - 84 - 20, (h - 84) // 2), icon)
    return img


def main():
    ico("PautaAppIcon_1024.png", "PautaAppIcon.ico")
    ico("PautaDocIcon_1024.png", "PautaDocIcon.ico")
    background().save(os.path.join(INSTALLER, "installer_background_wix.png"))
    banner().save(os.path.join(INSTALLER, "installer_banner_wix.png"))
    print("ok")


if __name__ == "__main__":
    sys.exit(main())
