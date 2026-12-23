"""Генератор процедурних текстур для сцени «Хімічна лабораторія»."""

import math
import random
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent
OUT = ROOT / "textures"
OUT.mkdir(parents=True, exist_ok=True)


def clamp(v: float) -> int:
    return max(0, min(255, int(v)))


def save_jpg(img: Image.Image, name: str, quality: int = 92) -> None:
    img.convert("RGB").save(OUT / name, "JPEG", quality=quality)


def make_floor_linoleum() -> None:
    """Сірий крапчастий лабораторний лінолеум + specular-карта."""
    rng = random.Random(101)
    size = 512
    img = Image.new("RGB", (size, size), (146, 150, 154))
    spec = Image.new("RGB", (size, size), (72, 72, 72))
    px = img.load()
    spx = spec.load()

    for y in range(size):
        for x in range(size):
            n = rng.randint(-9, 9)
            r = clamp(148 + n)
            g = clamp(152 + n)
            b = clamp(156 + n)
            px[x, y] = (r, g, b)
            s = clamp(72 + n * 2)
            spx[x, y] = (s, s, s)

    draw = ImageDraw.Draw(img)
    sdraw = ImageDraw.Draw(spec)
    # Дрібні контрастні крапки, характерні для лабораторного ПВХ-покриття
    for _ in range(3800):
        x = rng.randint(0, size - 1)
        y = rng.randint(0, size - 1)
        rad = rng.choice([1, 1, 2])
        tone = rng.choice([(105, 110, 115), (185, 189, 192), (122, 128, 134), (205, 208, 210)])
        draw.ellipse((x - rad, y - rad, x + rad, y + rad), fill=tone)
        st = rng.randint(60, 105)
        sdraw.ellipse((x - rad, y - rad, x + rad, y + rad), fill=(st, st, st))

    save_jpg(img, "floor_linoleum.jpg")
    save_jpg(spec, "floor_linoleum_spec.jpg")


def make_wall_tile() -> None:
    """Біла глянцева кахельна плитка для нижньої частини стін лабораторії."""
    rng = random.Random(202)
    size = 512
    tiles = 4  # 4x4 плитки на текстуру (1 м)
    step = size // tiles
    img = Image.new("RGB", (size, size), (235, 236, 232))
    spec = Image.new("RGB", (size, size), (155, 155, 155))
    draw = ImageDraw.Draw(img)
    sdraw = ImageDraw.Draw(spec)

    for ty in range(tiles):
        for tx in range(tiles):
            x0, y0 = tx * step, ty * step
            x1, y1 = x0 + step - 1, y0 + step - 1
            tint = rng.randint(-5, 5)
            base = (clamp(236 + tint), clamp(237 + tint), clamp(233 + tint))
            draw.rectangle((x0 + 2, y0 + 2, x1 - 2, y1 - 2), fill=base)
            # Легкий світлий блік зверху зліва плитки
            draw.line((x0 + 3, y0 + 3, x1 - 3, y0 + 3), fill=(246, 247, 244), width=2)
            draw.line((x0 + 3, y0 + 3, x0 + 3, y1 - 3), fill=(244, 245, 242), width=2)
            # Шви між плитками
            grout = (182, 184, 180)
            draw.rectangle((x0, y0, x1, y0 + 2), fill=grout)
            draw.rectangle((x0, y0, x0 + 2, y1), fill=grout)
            sdraw.rectangle((x0, y0, x1, y0 + 2), fill=(25, 25, 25))
            sdraw.rectangle((x0, y0, x0 + 2, y1), fill=(25, 25, 25))

    # Невеликий мікрошум
    px = img.load()
    for y in range(size):
        for x in range(size):
            r, g, b = px[x, y]
            d = rng.randint(-2, 2)
            px[x, y] = (clamp(r + d), clamp(g + d), clamp(b + d))

    save_jpg(img, "wall_tile.jpg")
    save_jpg(spec, "wall_tile_spec.jpg")


def make_wall_cream() -> None:
    """Тепла світло-кремова матова штукатурка верхньої частини стін."""
    rng = random.Random(303)
    size = 512
    img = Image.new("RGB", (size, size), (226, 220, 188))
    px = img.load()
    for y in range(size):
        for x in range(size):
            wave = math.sin(x * 0.04) * 2.0 + math.cos(y * 0.05) * 2.0
            n = rng.randint(-4, 4) + wave
            px[x, y] = (clamp(225 + n), clamp(219 + n), clamp(186 + n))
    save_jpg(img, "wall_cream.jpg")


def make_ceiling_grid() -> None:
    """Підвісна стеля типу Армстронг з металевими напрямними."""
    rng = random.Random(404)
    size = 512
    img = Image.new("RGB", (size, size), (228, 229, 224))
    px = img.load()
    for y in range(size):
        for x in range(size):
            n = rng.randint(-4, 4)
            px[x, y] = (clamp(228 + n), clamp(229 + n), clamp(224 + n))

    draw = ImageDraw.Draw(img)
    # Мікроперфорація акустичних плит
    for _ in range(1800):
        x = rng.randint(6, size - 7)
        y = rng.randint(6, size - 7)
        draw.point((x, y), fill=(195, 197, 193))

    # Сітка 2x2 на 1.2 м
    grid_color = (165, 168, 166)
    shadow_color = (195, 198, 195)
    for pos in (0, size // 2):
        draw.rectangle((pos, 0, pos + 5, size), fill=grid_color)
        draw.rectangle((pos + 5, 0, pos + 7, size), fill=shadow_color)
        draw.rectangle((0, pos, size, pos + 5), fill=grid_color)
        draw.rectangle((0, pos + 5, size, pos + 7), fill=shadow_color)

    save_jpg(img, "ceiling_grid.jpg")


def make_bench_top() -> None:
    """Темна хімічно стійка глянцева стільниця лабораторного столу."""
    rng = random.Random(505)
    size = 512
    img = Image.new("RGB", (size, size), (36, 33, 30))
    spec = Image.new("RGB", (size, size), (165, 165, 165))
    px = img.load()
    spx = spec.load()
    for y in range(size):
        for x in range(size):
            streak = math.sin(x * 0.03 + math.sin(y * 0.015)) * 3.0
            n = rng.randint(-3, 3) + streak
            px[x, y] = (clamp(38 + n), clamp(35 + n), clamp(32 + n))
            s = clamp(160 + n * 4)
            spx[x, y] = (s, s, s)
    save_jpg(img, "bench_top.jpg")
    save_jpg(spec, "bench_top_spec.jpg")


def make_cabinet_white() -> None:
    """Світло-сірий / білий ламінований фасад лабораторних меблів."""
    rng = random.Random(606)
    size = 256
    img = Image.new("RGB", (size, size), (222, 224, 220))
    px = img.load()
    for y in range(size):
        for x in range(size):
            n = rng.randint(-2, 2)
            px[x, y] = (clamp(222 + n), clamp(224 + n), clamp(220 + n))
    save_jpg(img, "cabinet_white.jpg")


def make_steel_brushed() -> None:
    """Шліфована нержавіюча сталь для витяжної шафи, мийки та стелажа."""
    rng = random.Random(707)
    size = 512
    img = Image.new("RGB", (size, size), (178, 182, 184))
    spec = Image.new("RGB", (size, size), (210, 210, 210))
    px = img.load()
    spx = spec.load()
    for y in range(size):
        row_shift = rng.randint(-8, 8)
        for x in range(size):
            n = row_shift + rng.randint(-4, 4)
            px[x, y] = (clamp(176 + n), clamp(180 + n), clamp(182 + n))
            s = clamp(205 + n * 2)
            spx[x, y] = (s, s, s)
    save_jpg(img, "steel_brushed.jpg")
    save_jpg(spec, "steel_brushed_spec.jpg")


def make_cardboard() -> None:
    """Гофрокартон із пакувальною стрічкою для коробок під стелажем."""
    rng = random.Random(808)
    size = 512
    img = Image.new("RGB", (size, size), (168, 130, 88))
    px = img.load()
    for y in range(size):
        rib = math.sin(y * 0.45) * 4.0
        for x in range(size):
            n = rng.randint(-6, 6) + rib
            px[x, y] = (clamp(166 + n), clamp(128 + n * 0.85), clamp(86 + n * 0.7))

    draw = ImageDraw.Draw(img)
    # Смужка скотчу по центру
    draw.rectangle((0, size // 2 - 22, size, size // 2 + 22), fill=(192, 162, 118))
    draw.line((0, size // 2 - 22, size, size // 2 - 22), fill=(135, 102, 66), width=2)
    draw.line((0, size // 2 + 22, size, size // 2 + 22), fill=(135, 102, 66), width=2)
    # Тонка рамка-штамп
    draw.rectangle((28, 34, 185, 118), outline=(92, 66, 44), width=3)
    draw.line((44, 62, 168, 62), fill=(92, 66, 44), width=3)
    draw.line((44, 86, 140, 86), fill=(92, 66, 44), width=3)

    save_jpg(img, "cardboard.jpg")


def make_vent_grille() -> None:
    """Темна решітка стельової вентиляції."""
    size = 256
    img = Image.new("RGB", (size, size), (56, 58, 60))
    draw = ImageDraw.Draw(img)
    draw.rectangle((0, 0, size - 1, size - 1), outline=(95, 98, 100), width=10)
    for y in range(16, size - 16, 14):
        draw.rectangle((14, y, size - 14, y + 6), fill=(26, 28, 30))
        draw.line((14, y + 7, size - 14, y + 7), fill=(88, 90, 92), width=2)
    save_jpg(img, "vent_grille.jpg")


def make_periodic_table() -> None:
    """Чітка періодична таблиця хімічних елементів Д. І. Менделєєва."""
    w, h = 1024, 720
    img = Image.new("RGB", (w, h), (245, 244, 238))
    draw = ImageDraw.Draw(img)

    try:
        font_title = ImageFont.truetype("arialbd.ttf", 28)
        font_sym = ImageFont.truetype("arialbd.ttf", 19)
        font_num = ImageFont.truetype("arial.ttf", 11)
    except OSError:
        font_title = ImageFont.load_default()
        font_sym = font_title
        font_num = font_title

    # Зовнішня тонка рамка плаката
    draw.rectangle((10, 10, w - 11, h - 11), outline=(70, 72, 76), width=4)
    draw.text((190, 26), "PERIODIC TABLE OF THE ELEMENTS", fill=(35, 40, 48), font=font_title)

    # Кольори груп (м'які академічні кольори як на реальних шкільних/університетських стендах)
    colors = {
        "alkali": (244, 198, 192),
        "alkaline": (248, 224, 185),
        "trans": (214, 228, 242),
        "post": (205, 232, 212),
        "metalloid": (222, 235, 192),
        "nonmetal": (242, 240, 192),
        "halogen": (235, 212, 238),
        "noble": (198, 224, 236),
        "lanth": (232, 218, 200),
    }

    # (row, col, Z, sym, group)
    elements = [
        (0, 0, 1, "H", "nonmetal"), (0, 17, 2, "He", "noble"),
        (1, 0, 3, "Li", "alkali"), (1, 1, 4, "Be", "alkaline"),
        (1, 12, 5, "B", "metalloid"), (1, 13, 6, "C", "nonmetal"), (1, 14, 7, "N", "nonmetal"),
        (1, 15, 8, "O", "nonmetal"), (1, 16, 9, "F", "halogen"), (1, 17, 10, "Ne", "noble"),
        (2, 0, 11, "Na", "alkali"), (2, 1, 12, "Mg", "alkaline"),
        (2, 12, 13, "Al", "post"), (2, 13, 14, "Si", "metalloid"), (2, 14, 15, "P", "nonmetal"),
        (2, 15, 16, "S", "nonmetal"), (2, 16, 17, "Cl", "halogen"), (2, 17, 18, "Ar", "noble"),
    ]
    row4 = ["K", "Ca", "Sc", "Ti", "V", "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn", "Ga", "Ge", "As", "Se", "Br", "Kr"]
    row5 = ["Rb", "Sr", "Y", "Zr", "Nb", "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn", "Sb", "Te", "I", "Xe"]
    row6 = ["Cs", "Ba", "*", "Hf", "Ta", "W", "Re", "Os", "Ir", "Pt", "Au", "Hg", "Tl", "Pb", "Bi", "Po", "At", "Rn"]
    row7 = ["Fr", "Ra", "**", "Rf", "Db", "Sg", "Bh", "Hs", "Mt", "Ds", "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og"]

    def group_for(col: int) -> str:
        if col == 0:
            return "alkali"
        if col == 1:
            return "alkaline"
        if 2 <= col <= 11:
            return "trans"
        if col == 16:
            return "halogen"
        if col == 17:
            return "noble"
        if col in (12, 13):
            return "post"
        return "metalloid"

    for r_idx, (syms, start_z) in enumerate([(row4, 19), (row5, 37), (row6, 55), (row7, 87)], start=3):
        z = start_z
        for c_idx, sym in enumerate(syms):
            elements.append((r_idx, c_idx, z, sym, group_for(c_idx)))
            z += 15 if sym in ("*", "**") else 1

    lanth = ["La", "Ce", "Pr", "Nd", "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho", "Er", "Tm", "Yb", "Lu"]
    actin = ["Ac", "Th", "Pa", "U", "Np", "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm", "Md", "No", "Lr"]

    cw, ch = 51, 56
    ox, oy = 52, 86

    def draw_cell(r: int, c: int, z: int, sym: str, grp: str, y_extra: int = 0) -> None:
        x0 = ox + c * cw
        y0 = oy + r * ch + y_extra
        x1 = x0 + cw - 3
        y1 = y0 + ch - 3
        draw.rectangle((x0, y0, x1, y1), fill=colors[grp], outline=(90, 95, 100), width=1)
        draw.text((x0 + 4, y0 + 3), str(z), fill=(65, 68, 72), font=font_num)
        draw.text((x0 + 10, y0 + 21), sym, fill=(25, 28, 34), font=font_sym)

    for r, c, z, sym, grp in elements:
        draw_cell(r, c, z, sym, grp)

    for i, sym in enumerate(lanth):
        draw_cell(7, i + 2, 57 + i, sym, "lanth", y_extra=28)
    for i, sym in enumerate(actin):
        draw_cell(8, i + 2, 89 + i, sym, "lanth", y_extra=28)

    save_jpg(img, "periodic_table.jpg", quality=94)


def make_bottle_label() -> None:
    """Етикетка для скляних бутлів із хімічними реактивами."""
    w, h = 512, 256
    img = Image.new("RGB", (w, h), (242, 238, 224))
    draw = ImageDraw.Draw(img)
    try:
        font_big = ImageFont.truetype("arialbd.ttf", 48)
        font_sm = ImageFont.truetype("arial.ttf", 22)
    except OSError:
        font_big = ImageFont.load_default()
        font_sm = font_big

    draw.rectangle((14, 14, w - 15, h - 15), outline=(45, 42, 38), width=4)
    draw.rectangle((22, 22, w - 23, h - 23), outline=(140, 52, 42), width=2)
    draw.text((48, 38), "REAGENT GRADE", fill=(140, 48, 40), font=font_sm)
    draw.text((48, 86), "H2SO4  98%", fill=(28, 28, 30), font=font_big)
    draw.text((48, 166), "CHEM. LAB  500 mL  CAS 7664-93-9", fill=(60, 60, 62), font=font_sm)
    # Попереджувальний ромб
    cx, cy, r = 425, 118, 42
    draw.polygon([(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)], fill=(238, 185, 58), outline=(35, 35, 35))
    save_jpg(img, "bottle_label.jpg")


def make_balance_panel() -> None:
    """Передня панель електронних аналітичних ваг із РК-дисплеєм та кнопками."""
    w, h = 512, 256
    img = Image.new("RGB", (w, h), (235, 236, 232))
    draw = ImageDraw.Draw(img)
    try:
        font_lcd = ImageFont.truetype("consolab.ttf", 52)
        font_btn = ImageFont.truetype("arialbd.ttf", 18)
    except OSError:
        font_lcd = ImageFont.load_default()
        font_btn = font_lcd

    # Рамка дисплея
    draw.rectangle((28, 24, w - 28, 134), fill=(52, 58, 64), outline=(110, 115, 120), width=3)
    draw.rectangle((42, 36, w - 42, 122), fill=(158, 188, 168), outline=(40, 46, 48), width=2)
    draw.text((78, 52), "0.0000 g", fill=(22, 36, 28), font=font_lcd)

    # Кнопки керування
    labels = ["ON/OFF", "TARE", "CAL", "MODE", "PRINT"]
    bx = 38
    for i, lbl in enumerate(labels):
        col = (64, 112, 168) if i == 1 else (92, 98, 105)
        draw.rounded_rectangle((bx, 160, bx + 78, 220), radius=8, fill=col, outline=(45, 48, 52), width=2)
        draw.text((bx + 10, 180), lbl, fill=(242, 244, 246), font=font_btn)
        bx += 90

    save_jpg(img, "balance_panel.jpg")


def main() -> None:
    make_floor_linoleum()
    make_wall_tile()
    make_wall_cream()
    make_ceiling_grid()
    make_bench_top()
    make_cabinet_white()
    make_steel_brushed()
    make_cardboard()
    make_vent_grille()
    make_periodic_table()
    make_bottle_label()
    make_balance_panel()
    print(f"Generated textures in {OUT}")


if __name__ == "__main__":
    main()
