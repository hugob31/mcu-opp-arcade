#!/usr/bin/env python3
"""
Génère à partir des PNG du projet Java :
  - src/assets/Sprites.cpp      : sprites pré-mis à l'échelle, ARGB8888, en flash (const)
  - src/gfx/Font8x8.cpp         : police 8x8 ASCII 32..126 (domaine public, D. Hepper / IBM VGA)

Pourquoi à la compilation et pas à l'exécution ? En Java, drawImage(img, x, y, w, h)
redimensionne à chaque image affichée. Ici le redimensionnement est fait UNE fois,
sur PC : à l'exécution le MCU ne fait plus qu'un blend DMA2D 1:1.

Usage :  python3 tools/gen_assets.py          (nécessite Pillow)
"""
import os, re, sys
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# nom C++, PNG source, largeur/hauteur finales = taille logique du jeu Java
SPRITES = [
    ("kBall",         "ball.png",    15, 15),   # Pong : ball.setSize(15, 15)
    ("kPaddle",       "paddle.png",  80, 15),   # Pong : paddle.setSize(80, 15)
    ("kPlayer",       "sprite8.png", 40, 30),   # SpaceInvaders : player.setSize(40, 30)
    ("kAlienRow0",    "sprite1.png", 30, 20),   # Enemies : alien.setSize(30, 20)
    ("kAlienRow1",    "sprite3.png", 30, 20),
    ("kAlienRow2",    "sprite5.png", 30, 20),
    ("kBulletPlayer", "shoot1.png",   5, 10),   # Bullet : width=5, height=10
    ("kBulletEnemy",  "shoot2.png",   5, 10),
]

def gen_sprites():
    out = ['// GENERE par tools/gen_assets.py — ne pas modifier à la main.',
           '#include "assets/Sprites.hpp"', '',
           'namespace assets {', '']
    total = 0
    for name, png, w, h in SPRITES:
        im = Image.open(os.path.join(ROOT, "assets", png)).convert("RGBA")
        im = im.resize((w, h), Image.BILINEAR)          # même interpolation que le View Java
        raw = im.tobytes()                               # R,G,B,A par pixel
        px = [(raw[i + 3] << 24) | (raw[i] << 16) | (raw[i + 1] << 8) | raw[i + 2]
              for i in range(0, len(raw), 4)]
        total += len(px) * 4
        out.append(f'alignas(4) static const uint32_t {name}_px[{w * h}] = {{')
        for i in range(0, len(px), 8):
            out.append('    ' + ', '.join(f'0x{v:08X}' for v in px[i:i + 8]) + ',')
        out += ['};', f'const gfx::Sprite {name} = {{ {w}, {h}, {name}_px }};', '']
    out += ['}  // namespace assets', f'// total données sprites : {total} octets (flash)', '']
    open(os.path.join(ROOT, "src", "assets", "Sprites.cpp"), "w").write("\n".join(out))
    print(f"Sprites.cpp : {len(SPRITES)} sprites, {total} octets")

def gen_font(header):
    txt = open(header).read()
    rows = re.findall(r'\{\s*((?:0x[0-9A-Fa-f]{2},?\s*){8})\}', txt)
    assert len(rows) == 128, len(rows)
    glyphs = [[int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]{2}', r)] for r in rows][32:127]
    out = ['// GENERE par tools/gen_assets.py depuis font8x8_basic.h (domaine public).',
           '// 95 glyphes ASCII 32..126, 8 octets/glyphe (1 octet = 1 ligne, bit0 = pixel de gauche).',
           '#include "gfx/Font8x8.hpp"', '', 'namespace gfx {', '',
           'const uint8_t kFont8x8[95][8] = {']
    for i, g in enumerate(glyphs):
        c = chr(32 + i)
        label = c if c not in '\\*/' else f'0x{32+i:02X}'
        out.append('    {' + ', '.join(f'0x{b:02X}' for b in g) + f'}},  // {label}')
    out += ['};', '', '}  // namespace gfx', '']
    open(os.path.join(ROOT, "src", "gfx", "Font8x8.cpp"), "w").write("\n".join(out))
    print("Font8x8.cpp : 95 glyphes, 760 octets")

if __name__ == "__main__":
    gen_sprites()
    hdr = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "tools", "font8x8_basic.h")
    gen_font(hdr)
