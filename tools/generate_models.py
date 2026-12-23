"""Генератор 3D-моделей (.obj + .mtl) для імпорту через Assimp у сцені лабораторії."""

import math
import sys
from pathlib import Path
from typing import List, Tuple

ROOT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent
MODELS_DIR = ROOT / "models"


class ObjWriter:
    """Акуратний конструктор Wavefront OBJ з коректними нормалями, UV та матеріалами."""

    def __init__(self, mtl_filename: str) -> None:
        self.mtl_filename = mtl_filename
        self.vertices: List[Tuple[float, float, float]] = []
        self.normals: List[Tuple[float, float, float]] = []
        self.uvs: List[Tuple[float, float]] = []
        self.groups: List[Tuple[str, str, List[Tuple[Tuple[int, int, int], ...]]]] = []
        self._cur_faces: List[Tuple[Tuple[int, int, int], ...]] = []

    def begin_group(self, name: str, material: str) -> None:
        self._cur_faces = []
        self.groups.append((name, material, self._cur_faces))

    def _add_v(self, p: Tuple[float, float, float]) -> int:
        self.vertices.append(p)
        return len(self.vertices)

    def _add_vn(self, n: Tuple[float, float, float]) -> int:
        l = math.sqrt(n[0] ** 2 + n[1] ** 2 + n[2] ** 2) or 1.0
        self.normals.append((n[0] / l, n[1] / l, n[2] / l))
        return len(self.normals)

    def _add_vt(self, uv: Tuple[float, float]) -> int:
        self.uvs.append(uv)
        return len(self.uvs)

    def add_lathe(
        self,
        profile: List[Tuple[float, float]],
        segments: int = 36,
        offset: Tuple[float, float, float] = (0.0, 0.0, 0.0),
        close_bottom: bool = False,
        close_top: bool = False,
    ) -> None:
        """Тіло обертання за профілем [(r, y), ...]."""
        ox, oy, oz = offset
        n_pts = len(profile)
        # Обчислюємо 2D-нормалі профілю
        p_norms: List[Tuple[float, float]] = []
        for i in range(n_pts):
            r0, y0 = profile[max(0, i - 1)]
            r1, y1 = profile[min(n_pts - 1, i + 1)]
            dr, dy = r1 - r0, y1 - y0
            nr, ny = dy, -dr
            nl = math.hypot(nr, ny) or 1.0
            p_norms.append((nr / nl, ny / nl))

        grid_v = []
        grid_vn = []
        grid_vt = []
        for i, (rad, y) in enumerate(profile):
            v_coord = i / max(1, n_pts - 1)
            row_v, row_vn, row_vt = [], [], []
            nr, ny = p_norms[i]
            for s in range(segments + 1):
                u_coord = s / segments
                ang = u_coord * 2.0 * math.pi
                ca, sa = math.cos(ang), math.sin(ang)
                row_v.append(self._add_v((ox + rad * ca, oy + y, oz + rad * sa)))
                row_vn.append(self._add_vn((nr * ca, ny, nr * sa)))
                row_vt.append(self._add_vt((u_coord, v_coord)))
            grid_v.append(row_v)
            grid_vn.append(row_vn)
            grid_vt.append(row_vt)

        for i in range(n_pts - 1):
            for s in range(segments):
                a = (grid_v[i][s], grid_vt[i][s], grid_vn[i][s])
                b = (grid_v[i][s + 1], grid_vt[i][s + 1], grid_vn[i][s + 1])
                c = (grid_v[i + 1][s + 1], grid_vt[i + 1][s + 1], grid_vn[i + 1][s + 1])
                d = (grid_v[i + 1][s], grid_vt[i + 1][s], grid_vn[i + 1][s])
                self._cur_faces.append((a, c, b))
                self._cur_faces.append((a, d, c))

        if close_bottom and profile[0][0] > 1e-5:
            r0, y0 = profile[0]
            cv = self._add_v((ox, oy + y0, oz))
            cn = self._add_vn((0.0, -1.0, 0.0))
            ct = self._add_vt((0.5, 0.5))
            ring = []
            for s in range(segments + 1):
                ang = (s / segments) * 2.0 * math.pi
                ca, sa = math.cos(ang), math.sin(ang)
                ring.append((
                    self._add_v((ox + r0 * ca, oy + y0, oz + r0 * sa)),
                    self._add_vt((0.5 + 0.5 * ca, 0.5 + 0.5 * sa)),
                    cn,
                ))
            for s in range(segments):
                self._cur_faces.append(((cv, ct, cn), ring[s], ring[s + 1]))

        if close_top and profile[-1][0] > 1e-5:
            rt, yt = profile[-1]
            cv = self._add_v((ox, oy + yt, oz))
            cn = self._add_vn((0.0, 1.0, 0.0))
            ct = self._add_vt((0.5, 0.5))
            ring = []
            for s in range(segments + 1):
                ang = (s / segments) * 2.0 * math.pi
                ca, sa = math.cos(ang), math.sin(ang)
                ring.append((
                    self._add_v((ox + rt * ca, oy + yt, oz + rt * sa)),
                    self._add_vt((0.5 + 0.5 * ca, 0.5 + 0.5 * sa)),
                    cn,
                ))
            for s in range(segments):
                self._cur_faces.append(((cv, ct, cn), ring[s + 1], ring[s]))

    def add_tube_segment(
        self,
        p0: Tuple[float, float, float],
        p1: Tuple[float, float, float],
        r0: float,
        r1: float,
        segments: int = 16,
        caps: bool = True,
    ) -> None:
        """Довільно орієнтований циліндр/усічений конус між точками p0 і p1."""
        dx, dy, dz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        length = math.sqrt(dx * dx + dy * dy + dz * dz)
        if length < 1e-6:
            return
        ax, ay, az = dx / length, dy / length, dz / length
        ref = (1.0, 0.0, 0.0) if abs(ay) > 0.9 else (0.0, 1.0, 0.0)
        # u = normalize(cross(axis, ref))
        ux = ay * ref[2] - az * ref[1]
        uy = az * ref[0] - ax * ref[2]
        uz = ax * ref[1] - ay * ref[0]
        ul = math.sqrt(ux * ux + uy * uy + uz * uz) or 1.0
        ux, uy, uz = ux / ul, uy / ul, uz / ul
        # v = cross(axis, u)
        vx = ay * uz - az * uy
        vy = az * ux - ax * uz
        vz = ax * uy - ay * ux

        ring0, ring1 = [], []
        for s in range(segments + 1):
            t = s / segments
            ang = t * 2.0 * math.pi
            ca, sa = math.cos(ang), math.sin(ang)
            nx = ux * ca + vx * sa
            ny = uy * ca + vy * sa
            nz = uz * ca + vz * sa
            vn = self._add_vn((nx, ny, nz))
            v0 = self._add_v((p0[0] + nx * r0, p0[1] + ny * r0, p0[2] + nz * r0))
            v1 = self._add_v((p1[0] + nx * r1, p1[1] + ny * r1, p1[2] + nz * r1))
            vt0 = self._add_vt((t, 0.0))
            vt1 = self._add_vt((t, 1.0))
            ring0.append((v0, vt0, vn))
            ring1.append((v1, vt1, vn))

        for s in range(segments):
            self._cur_faces.append((ring0[s], ring0[s + 1], ring1[s + 1]))
            self._cur_faces.append((ring0[s], ring1[s + 1], ring1[s]))

        if caps:
            for pt, rad, sign in ((p0, r0, -1.0), (p1, r1, 1.0)):
                if rad < 1e-6:
                    continue
                cn = self._add_vn((ax * sign, ay * sign, az * sign))
                cv = self._add_v(pt)
                ct = self._add_vt((0.5, 0.5))
                cap_r = []
                for s in range(segments + 1):
                    ang = (s / segments) * 2.0 * math.pi
                    ca, sa = math.cos(ang), math.sin(ang)
                    nx = ux * ca + vx * sa
                    ny = uy * ca + vy * sa
                    nz = uz * ca + vz * sa
                    cap_r.append((
                        self._add_v((pt[0] + nx * rad, pt[1] + ny * rad, pt[2] + nz * rad)),
                        self._add_vt((0.5 + 0.5 * ca, 0.5 + 0.5 * sa)),
                        cn,
                    ))
                for s in range(segments):
                    if sign > 0:
                        self._cur_faces.append(((cv, ct, cn), cap_r[s], cap_r[s + 1]))
                    else:
                        self._cur_faces.append(((cv, ct, cn), cap_r[s + 1], cap_r[s]))

    def add_torus(
        self,
        center: Tuple[float, float, float],
        major_r: float,
        minor_r: float,
        major_seg: int = 32,
        minor_seg: int = 12,
    ) -> None:
        cx, cy, cz = center
        grid = []
        for i in range(major_seg + 1):
            u = i / major_seg
            a = u * 2.0 * math.pi
            ca, sa = math.cos(a), math.sin(a)
            row = []
            for j in range(minor_seg + 1):
                v = j / minor_seg
                b = v * 2.0 * math.pi
                cb, sb = math.cos(b), math.sin(b)
                rr = major_r + minor_r * cb
                px = cx + rr * ca
                py = cy + minor_r * sb
                pz = cz + rr * sa
                nx, ny, nz = cb * ca, sb, cb * sa
                row.append((self._add_v((px, py, pz)), self._add_vt((u, v)), self._add_vn((nx, ny, nz))))
            grid.append(row)

        for i in range(major_seg):
            for j in range(minor_seg):
                self._cur_faces.append((grid[i][j], grid[i + 1][j], grid[i + 1][j + 1]))
                self._cur_faces.append((grid[i][j], grid[i + 1][j + 1], grid[i][j + 1]))

    def add_box(
        self,
        center: Tuple[float, float, float],
        size: Tuple[float, float, float],
    ) -> None:
        cx, cy, cz = center
        hx, hy, hz = size[0] * 0.5, size[1] * 0.5, size[2] * 0.5
        faces = [
            ((0, 0, 1), [(-hx, -hy, hz), (hx, -hy, hz), (hx, hy, hz), (-hx, hy, hz)]),
            ((0, 0, -1), [(hx, -hy, -hz), (-hx, -hy, -hz), (-hx, hy, -hz), (hx, hy, -hz)]),
            ((1, 0, 0), [(hx, -hy, hz), (hx, -hy, -hz), (hx, hy, -hz), (hx, hy, hz)]),
            ((-1, 0, 0), [(-hx, -hy, -hz), (-hx, -hy, hz), (-hx, hy, hz), (-hx, hy, -hz)]),
            ((0, 1, 0), [(-hx, hy, hz), (hx, hy, hz), (hx, hy, -hz), (-hx, hy, -hz)]),
            ((0, -1, 0), [(-hx, -hy, -hz), (hx, -hy, -hz), (hx, -hy, hz), (-hx, -hy, hz)]),
        ]
        uvs_q = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
        for n, pts in faces:
            vn = self._add_vn(n)
            quad = []
            for p, uv in zip(pts, uvs_q):
                quad.append((self._add_v((cx + p[0], cy + p[1], cz + p[2])), self._add_vt(uv), vn))
            self._cur_faces.append((quad[0], quad[1], quad[2]))
            self._cur_faces.append((quad[0], quad[2], quad[3]))

    def write(self, path: Path) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        lines = [f"mtllib {self.mtl_filename}"]
        for x, y, z in self.vertices:
            lines.append(f"v {x:.5f} {y:.5f} {z:.5f}")
        for u, v in self.uvs:
            lines.append(f"vt {u:.5f} {v:.5f}")
        for x, y, z in self.normals:
            lines.append(f"vn {x:.5f} {y:.5f} {z:.5f}")
        for gname, mat, faces in self.groups:
            lines.append(f"g {gname}")
            lines.append(f"usemtl {mat}")
            for f in faces:
                toks = " ".join(f"{v}/{vt}/{vn}" for v, vt, vn in f)
                lines.append(f"f {toks}")
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def build_stool(folder_name: str, seat_rgb: Tuple[float, float, float]) -> None:
    """Лабораторний табурет на гвинтовій стійці з круглим м'яким сидінням."""
    out_dir = MODELS_DIR / folder_name
    out_dir.mkdir(parents=True, exist_ok=True)
    mtl = f"""newmtl seat_leather
Ka 0.15 0.15 0.15
Kd {seat_rgb[0]:.3f} {seat_rgb[1]:.3f} {seat_rgb[2]:.3f}
Ks 0.38 0.38 0.38
Ns 42.0
d 1.0

newmtl chrome_steel
Ka 0.20 0.20 0.20
Kd 0.72 0.75 0.78
Ks 0.85 0.85 0.88
Ns 96.0
d 1.0

newmtl dark_rubber
Ka 0.05 0.05 0.05
Kd 0.12 0.12 0.13
Ks 0.12 0.12 0.12
Ns 12.0
d 1.0
"""
    (out_dir / "stool.mtl").write_text(mtl, encoding="utf-8")

    w = ObjWriter("stool.mtl")
    # 1. М'яка подушка сидіння з округлими краями
    w.begin_group("seat_cushion", "seat_leather")
    cushion_profile = [
        (0.001, 0.485),
        (0.165, 0.485),
        (0.178, 0.495),
        (0.183, 0.515),
        (0.180, 0.538),
        (0.168, 0.556),
        (0.145, 0.568),
        (0.100, 0.576),
        (0.045, 0.580),
        (0.001, 0.581),
    ]
    w.add_lathe(cushion_profile, segments=36, close_bottom=True, close_top=True)

    # 2. Металева основа під сидінням, центральний гвинт і 4 похилі ніжки + кільце-підніжка
    w.begin_group("metal_frame", "chrome_steel")
    w.add_tube_segment((0.0, 0.460, 0.0), (0.0, 0.486, 0.0), 0.095, 0.105, 24)
    w.add_tube_segment((0.0, 0.195, 0.0), (0.0, 0.465, 0.0), 0.022, 0.022, 20)
    w.add_tube_segment((0.0, 0.175, 0.0), (0.0, 0.215, 0.0), 0.036, 0.032, 20)
    # 4 розведені трубчасті ніжки
    for k in range(4):
        ang = k * (math.pi * 0.5) + math.pi * 0.25
        ca, sa = math.cos(ang), math.sin(ang)
        top_pt = (0.115 * ca, 0.465, 0.115 * sa)
        bot_pt = (0.205 * ca, 0.015, 0.205 * sa)
        w.add_tube_segment(bot_pt, top_pt, 0.012, 0.012, 14)
        # Радіальна перемичка від центральної осі до ніжки
        mid_pt = (0.172 * ca, 0.195, 0.172 * sa)
        w.add_tube_segment((0.0, 0.195, 0.0), mid_pt, 0.009, 0.009, 10)
    # Кільце-підніжка
    w.add_torus((0.0, 0.195, 0.0), major_r=0.172, minor_r=0.009, major_seg=36, minor_seg=10)

    # 3. Гумові наконечники на ніжках
    w.begin_group("rubber_feet", "dark_rubber")
    for k in range(4):
        ang = k * (math.pi * 0.5) + math.pi * 0.25
        ca, sa = math.cos(ang), math.sin(ang)
        w.add_tube_segment((0.208 * ca, 0.0, 0.208 * sa), (0.203 * ca, 0.026, 0.203 * sa), 0.015, 0.014, 12)

    w.write(out_dir / "stool.obj")


def build_flask_set() -> None:
    """Набір лабораторного скляного посуду: мірний циліндр, 3 конічні колби, склянка, мала колба."""
    out_dir = MODELS_DIR / "flask_set"
    out_dir.mkdir(parents=True, exist_ok=True)
    mtl = """newmtl lab_glass
Ka 0.18 0.22 0.24
Kd 0.85 0.93 0.96
Ks 0.95 0.98 1.00
Ns 128.0
d 0.34

newmtl liquid_yellow
Ka 0.25 0.22 0.06
Kd 0.88 0.80 0.26
Ks 0.45 0.45 0.25
Ns 48.0
d 1.0

newmtl liquid_pink
Ka 0.28 0.12 0.15
Kd 0.88 0.46 0.52
Ks 0.45 0.35 0.38
Ns 48.0
d 1.0

newmtl liquid_pale
Ka 0.18 0.22 0.18
Kd 0.76 0.82 0.72
Ks 0.48 0.50 0.45
Ns 54.0
d 1.0
"""
    (out_dir / "flask_set.mtl").write_text(mtl, encoding="utf-8")

    w = ObjWriter("flask_set.mtl")

    # --- 1. Рідини всередині колб (непрозорі, рендеряться ДО скла!) ---
    # Жовта рідина у великій колбі 1 (x = -0.34)
    w.begin_group("liquid_flask1", "liquid_yellow")
    w.add_lathe(
        [(0.001, 0.006), (0.056, 0.006), (0.060, 0.018), (0.045, 0.072), (0.001, 0.072)],
        segments=28,
        offset=(-0.34, 0.0, -0.02),
        close_bottom=True,
        close_top=True,
    )

    # Рожева рідина у колбі 2 (x = -0.10)
    w.begin_group("liquid_flask2", "liquid_pink")
    w.add_lathe(
        [(0.001, 0.006), (0.058, 0.006), (0.062, 0.018), (0.048, 0.068), (0.001, 0.068)],
        segments=28,
        offset=(-0.10, 0.0, 0.03),
        close_bottom=True,
        close_top=True,
    )

    # Світло-зелена/прозора рідина у колбах 3, 4 та малій колбі
    w.begin_group("liquid_flask3", "liquid_pale")
    w.add_lathe(
        [(0.001, 0.006), (0.056, 0.006), (0.060, 0.018), (0.047, 0.062), (0.001, 0.062)],
        segments=28,
        offset=(0.08, 0.0, 0.02),
        close_bottom=True,
        close_top=True,
    )
    w.add_lathe(
        [(0.001, 0.006), (0.055, 0.006), (0.059, 0.018), (0.048, 0.056), (0.001, 0.056)],
        segments=28,
        offset=(0.26, 0.0, 0.02),
        close_bottom=True,
        close_top=True,
    )
    # Мала колба праворуч біля склянки
    w.add_lathe(
        [(0.001, 0.005), (0.034, 0.005), (0.036, 0.012), (0.029, 0.038), (0.001, 0.038)],
        segments=24,
        offset=(0.56, 0.0, 0.05),
        close_bottom=True,
        close_top=True,
    )

    # --- 2. Прозорі скляні оболонки посуду (lab_glass, d = 0.34) ---
    erlenmeyer = [
        (0.001, 0.000),
        (0.060, 0.000),
        (0.066, 0.014),
        (0.065, 0.024),
        (0.024, 0.145),
        (0.023, 0.195),
        (0.028, 0.205),
        (0.024, 0.206),
        (0.020, 0.195),
    ]
    small_erlenmeyer = [(r * 0.62, y * 0.62) for (r, y) in erlenmeyer]

    # Маленька колба крайня ліва
    w.begin_group("glass_small_left", "lab_glass")
    w.add_lathe(small_erlenmeyer, segments=28, offset=(-0.50, 0.0, 0.04), close_bottom=True)

    # Високий мірний циліндр із підставкою
    w.begin_group("glass_graduated_cylinder", "lab_glass")
    cyl_profile = [
        (0.001, 0.000),
        (0.048, 0.000),
        (0.048, 0.010),
        (0.020, 0.020),
        (0.020, 0.340),
        (0.024, 0.348),
        (0.018, 0.348),
    ]
    w.add_lathe(cyl_profile, segments=24, offset=(-0.42, 0.0, 0.07), close_bottom=True)

    # 4 конічні колби Ерленмейєра
    for idx, pos in enumerate([(-0.34, 0.0, -0.02), (-0.10, 0.0, 0.03), (0.08, 0.0, 0.02), (0.26, 0.0, 0.02)], start=1):
        w.begin_group(f"glass_erlenmeyer_{idx}", "lab_glass")
        w.add_lathe(erlenmeyer, segments=32, offset=pos, close_bottom=True)

    # Хімічна склянка (beaker)
    w.begin_group("glass_beaker", "lab_glass")
    beaker_profile = [
        (0.001, 0.000),
        (0.038, 0.000),
        (0.040, 0.008),
        (0.040, 0.095),
        (0.044, 0.102),
        (0.037, 0.102),
    ]
    w.add_lathe(beaker_profile, segments=28, offset=(0.45, 0.0, 0.04), close_bottom=True)

    # Мала колба крайня права
    w.begin_group("glass_small_right", "lab_glass")
    w.add_lathe(small_erlenmeyer, segments=28, offset=(0.56, 0.0, 0.05), close_bottom=True)

    w.write(out_dir / "flask_set.obj")


def build_distiller() -> None:
    """Дистиляційний апарат із холодильником Лібіха на штативі."""
    out_dir = MODELS_DIR / "distiller"
    out_dir.mkdir(parents=True, exist_ok=True)
    mtl = """newmtl brass_metal
Ka 0.22 0.18 0.09
Kd 0.68 0.56 0.30
Ks 0.80 0.72 0.45
Ns 84.0
d 1.0

newmtl dark_iron
Ka 0.08 0.08 0.09
Kd 0.22 0.23 0.25
Ks 0.45 0.45 0.48
Ns 48.0
d 1.0

newmtl condenser_glass
Ka 0.18 0.22 0.25
Kd 0.84 0.92 0.96
Ks 0.96 0.98 1.00
Ns 128.0
d 0.38
"""
    (out_dir / "distiller.mtl").write_text(mtl, encoding="utf-8")

    w = ObjWriter("distiller.mtl")

    # 1. Основа штатива та вертикальна стійка
    w.begin_group("stand_base", "dark_iron")
    w.add_box((0.02, 0.012, 0.0), (0.20, 0.024, 0.14))
    w.add_tube_segment((0.07, 0.020, -0.02), (0.07, 0.44, -0.02), 0.007, 0.007, 14)

    # 2. Латунні затискачі, лапки й трубки
    w.begin_group("clamps_and_fittings", "brass_metal")
    w.add_tube_segment((0.07, 0.31, -0.02), (-0.06, 0.31, 0.01), 0.006, 0.006, 12)
    w.add_tube_segment((0.07, 0.18, -0.02), (0.02, 0.18, 0.02), 0.006, 0.006, 12)
    w.add_box((0.07, 0.31, -0.02), (0.028, 0.024, 0.028))
    w.add_box((0.07, 0.18, -0.02), (0.028, 0.024, 0.028))
    # Верхня насадка та вигин відводу
    w.add_tube_segment((-0.18, 0.42, 0.01), (-0.12, 0.37, 0.01), 0.010, 0.010, 14)
    w.add_tube_segment((0.08, 0.16, 0.01), (0.11, 0.11, 0.01), 0.009, 0.009, 14)
    # Внутрішня конденсаційна трубка всередині холодильника
    w.add_tube_segment((-0.14, 0.39, 0.01), (0.09, 0.15, 0.01), 0.008, 0.008, 16)

    # 3. Прозорий скляний кожух холодильника Лібіха та приймальна колба
    w.begin_group("condenser_jacket", "condenser_glass")
    w.add_tube_segment((-0.11, 0.36, 0.01), (0.06, 0.18, 0.01), 0.024, 0.024, 24)
    # Патрубки охолоджувальної води
    w.add_tube_segment((-0.07, 0.33, 0.02), (-0.05, 0.36, 0.05), 0.006, 0.006, 10)
    w.add_tube_segment((0.03, 0.21, 0.02), (0.05, 0.18, 0.05), 0.006, 0.006, 10)

    w.begin_group("receiving_vessel", "condenser_glass")
    vessel = [
        (0.001, 0.024),
        (0.052, 0.024),
        (0.054, 0.034),
        (0.054, 0.115),
        (0.036, 0.130),
        (0.026, 0.155),
        (0.030, 0.162),
    ]
    w.add_lathe(vessel, segments=28, offset=(0.01, 0.0, 0.02), close_bottom=True)

    w.write(out_dir / "distiller.obj")


def main() -> None:
    build_stool("stool_green", (0.10, 0.28, 0.14))
    build_stool("stool_cyan", (0.34, 0.72, 0.72))
    build_flask_set()
    build_distiller()
    print(f"Generated 3D models in {MODELS_DIR}")


if __name__ == "__main__":
    main()
