"""Pauta for Windows: makes the .ico files and the installer pictures from the Mac artwork.

The source is the Mac icon set (PautaAppIcon.icns, PautaDocIcon.icns: the Colcheia icons),
so Windows always matches the Mac. Run it again whenever the .icns files change.

Writes (run from anywhere, needs Pillow):
  share/icons/AppIcon/PautaAppIcon_1024.png       app icon, 1024 px (copy of the .icns, kept in step)
  share/icons/AppIcon/PautaDocIcon_1024.png       score file icon, 1024 px (copy of the .icns, kept in step)
  share/icons/AppIcon/PautaAppIcon_96.png         window icon of dialogs (src/app/app.qrc, appIcon.png)
  share/icons/AppIcon/PautaAppIcon.ico            app icon (Pauta.exe, Start menu, Settings > Apps)
  share/icons/AppIcon/PautaDocIcon.ico            score files (.mscz, .mscx) in the File Explorer
  buildscripts/packaging/Windows/Installer/installer_banner_wix.png      top strip of the installer pages
  buildscripts/packaging/Windows/Installer/installer_background_wix.png  first and last installer page
Same sizes as the originals (2x the WiX sizes, 493x58 and 493x312).
Treco style, same colors as the app (light.cfg): orange #FF4A00, cream paper, black ink with a hard shadow.
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ICONS = os.path.join(ROOT, "share", "icons", "AppIcon")
INSTALLER = os.path.join(ROOT, "buildscripts", "packaging", "Windows", "Installer")
TITLE_FONT = os.path.join(ROOT, "src", "framework", "ui", "data", "PautaTitulo-Regular.ttf")
ORANGE, WHITE, INK, PAPER = (255, 74, 0), (255, 255, 255), (10, 10, 10), (253, 249, 238)
ICO_SIZES = [(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]


def from_icns(icns_name, png_name):
    # Pillow opens the largest picture inside the .icns (1024 px)
    img = Image.open(os.path.join(ICONS, icns_name)).convert("RGBA")
    if img.size != (1024, 1024):
        img = img.resize((1024, 1024), Image.LANCZOS)
    img.save(os.path.join(ICONS, png_name))
    return img


def logo(height):
    img = Image.open(os.path.join(ICONS, "PautaAppIcon_1024.png")).convert("RGBA")
    return img.resize((height, height), Image.LANCZOS)


def background():
    w, h, panel = 986, 624, 324
    img = Image.new("RGB", (w, h), PAPER)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, panel - 1, h - 1], fill=ORANGE)
    d.rectangle([panel, 0, panel + 5, h - 1], fill=INK)  # ink edge between the panel and the page
    icon = logo(180)
    img.paste(icon, ((panel - 180) // 2, 140), icon)
    font = ImageFont.truetype(TITLE_FONT, 64)
    text = "Pauta"
    tw = d.textlength(text, font=font)
    x, y = (panel - tw) / 2, 350
    d.text((x + 5, y + 5), text, font=font, fill=INK)  # hard shadow, like the app's buttons
    d.text((x, y), text, font=font, fill=WHITE)
    return img


def banner():
    w, h = 986, 116
    img = Image.new("RGB", (w, h), PAPER)
    d = ImageDraw.Draw(img)
    d.rectangle([0, h - 4, w - 1, h - 1], fill=INK)  # ink line under the strip
    icon = logo(96)
    img.paste(icon, (w - 96 - 16, (h - 4 - 96) // 2), icon)
    return img


def main():
    app = from_icns("PautaAppIcon.icns", "PautaAppIcon_1024.png")
    doc = from_icns("PautaDocIcon.icns", "PautaDocIcon_1024.png")
    app.save(os.path.join(ICONS, "PautaAppIcon.ico"), sizes=ICO_SIZES)
    doc.save(os.path.join(ICONS, "PautaDocIcon.ico"), sizes=ICO_SIZES)
    app.resize((96, 96), Image.LANCZOS).save(os.path.join(ICONS, "PautaAppIcon_96.png"))
    background().save(os.path.join(INSTALLER, "installer_background_wix.png"))
    banner().save(os.path.join(INSTALLER, "installer_banner_wix.png"))
    print("ok")


if __name__ == "__main__":
    sys.exit(main())
