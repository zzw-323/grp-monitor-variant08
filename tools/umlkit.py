"""Небольшой генератор учебных UML-диаграмм в SVG и PNG.

Использует только стандартную библиотеку и Pillow. Предназначен для
воспроизводимого построения диаграмм из tools/generate_uml.py.
"""
from __future__ import annotations

import html
import math
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from PIL import Image, ImageDraw, ImageFont

INK = "#0f172a"
MUTED = "#475569"
LINE = "#334155"
WHITE = "#ffffff"

FONT_FILES = {
    ("normal", "normal"): r"C:\Windows\Fonts\arial.ttf",
    ("bold", "normal"): r"C:\Windows\Fonts\arialbd.ttf",
    ("normal", "italic"): r"C:\Windows\Fonts\ariali.ttf",
    ("bold", "italic"): r"C:\Windows\Fonts\arialbi.ttf",
}


def _font(size: float, weight: str = "normal", style: str = "normal", scale: float = 1.0):
    path = FONT_FILES.get((weight, style), FONT_FILES[("normal", "normal")])
    return ImageFont.truetype(path, max(1, int(round(size * scale))))


def _escape(value: str) -> str:
    return html.escape(value, quote=True)


def _points(values: list[tuple[float, float]]) -> str:
    return " ".join(f"{x:.1f},{y:.1f}" for x, y in values)


@dataclass
class Op:
    kind: str
    args: dict[str, Any] = field(default_factory=dict)


class Canvas:
    def __init__(self, width: int, height: int, title: str | None = None):
        self.width = width
        self.height = height
        self.title = title
        self.ops: list[Op] = []

    # ------------------------------------------------------------------ primitives
    def rect(self, x, y, w, h, fill=WHITE, stroke=LINE, stroke_width=1.5, radius=0.0,
             dash: tuple[int, ...] | None = None, opacity: float = 1.0):
        self.ops.append(Op("rect", dict(x=x, y=y, w=w, h=h, fill=fill, stroke=stroke,
                                        stroke_width=stroke_width, radius=radius,
                                        dash=dash, opacity=opacity)))

    def ellipse(self, cx, cy, rx, ry, fill="#eef6ff", stroke="#2563eb", stroke_width=1.6,
                dash: tuple[int, ...] | None = None, opacity: float = 1.0):
        self.ops.append(Op("ellipse", dict(cx=cx, cy=cy, rx=rx, ry=ry, fill=fill,
                                           stroke=stroke, stroke_width=stroke_width,
                                           dash=dash, opacity=opacity)))

    def polyline(self, points, stroke=LINE, stroke_width=1.6, dash=None, arrow=None,
                 marker_size=10.0, opacity: float = 1.0):
        self.ops.append(Op("polyline", dict(points=list(points), stroke=stroke,
                                            stroke_width=stroke_width,
                                            dash=dash, arrow=arrow,
                                            marker_size=marker_size, opacity=opacity)))

    def text(self, x, y, text, size=15, color=INK, weight="normal", style="normal",
             anchor="mm", opacity: float = 1.0):
        self.ops.append(Op("text", dict(x=x, y=y, text=text, size=size, color=color,
                                        weight=weight, style=style, anchor=anchor,
                                        opacity=opacity)))

    def label(self, x, y, text, size=12.5, color=INK, weight="normal", anchor="mm",
              background=WHITE, pad=4.0, style="normal"):
        self.ops.append(Op("label", dict(x=x, y=y, text=text, size=size, color=color,
                                         weight=weight, anchor=anchor,
                                         background=background, pad=pad, style=style)))

    def actor(self, cx, top_y, label, head=20.0, color=INK, label_size=16):
        # head
        self.ellipse(cx, top_y + head, head, head, fill=WHITE, stroke=color, stroke_width=1.8)
        # body, arms, legs
        neck = top_y + head * 2.0
        self.polyline([(cx, neck), (cx, neck + head * 1.8)], stroke=color, stroke_width=2.0)
        self.polyline([(cx - head * 1.7, neck + head * 0.6),
                       (cx + head * 1.7, neck + head * 0.6)], stroke=color, stroke_width=2.0)
        self.polyline([(cx, neck + head * 1.8),
                       (cx - head * 1.3, neck + head * 3.3)], stroke=color, stroke_width=2.0)
        self.polyline([(cx, neck + head * 1.8),
                       (cx + head * 1.3, neck + head * 3.3)], stroke=color, stroke_width=2.0)
        self.text(cx, top_y + head * 5.8, label, size=label_size, color=color,
                  weight="bold")

    # ------------------------------------------------------------------ SVG output
    def _svg_marker_defs(self):
        defs = [
            '<marker id="arrow-filled" viewBox="0 0 10 10" refX="9" refY="5" '
            'markerWidth="10" markerHeight="10" orient="auto" markerUnits="userSpaceOnUse">'
            '<path d="M0,0 L10,5 L0,10 z" fill="#1f2937"/></marker>',
            '<marker id="arrow-open" viewBox="0 0 10 10" refX="9" refY="5" '
            'markerWidth="10" markerHeight="10" orient="auto" markerUnits="userSpaceOnUse">'
            '<path d="M1,0 L10,5 L1,10" fill="none" stroke="#1f2937" stroke-width="1.6"/></marker>',
            '<marker id="arrow-hollow" viewBox="0 0 10 10" refX="9" refY="5" '
            'markerWidth="10" markerHeight="10" orient="auto" markerUnits="userSpaceOnUse">'
            '<path d="M0,0 L10,5 L0,10 z" fill="#ffffff" stroke="#1f2937" stroke-width="1.4"/></marker>',
        ]
        return "<defs>\n" + "\n".join(defs) + "\n</defs>"

    def save_svg(self, path: Path | str):
        parts = [
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.width}" '
            f'height="{self.height}" viewBox="0 0 {self.width} {self.height}">',
        ]
        if self.title:
            parts.append(f"<title>{_escape(self.title)}</title>")
        parts.append(self._svg_marker_defs())
        parts.append(f'<rect width="{self.width}" height="{self.height}" fill="#ffffff"/>')

        for op in self.ops:
            a = op.args
            if op.kind == "rect":
                dash = f' stroke-dasharray="{",".join(map(str, a["dash"]))}"' if a["dash"] else ""
                parts.append(
                    f'<rect x="{a["x"]}" y="{a["y"]}" width="{a["w"]}" height="{a["h"]}" '
                    f'rx="{a["radius"]}" fill="{a["fill"]}" fill-opacity="{a["opacity"]}" '
                    f'stroke="{a["stroke"]}" stroke-width="{a["stroke_width"]}"{dash}/>'
                )
            elif op.kind == "ellipse":
                dash = f' stroke-dasharray="{",".join(map(str, a["dash"]))}"' if a["dash"] else ""
                parts.append(
                    f'<ellipse cx="{a["cx"]}" cy="{a["cy"]}" rx="{a["rx"]}" ry="{a["ry"]}" '
                    f'fill="{a["fill"]}" fill-opacity="{a["opacity"]}" stroke="{a["stroke"]}" '
                    f'stroke-width="{a["stroke_width"]}"{dash}/>'
                )
            elif op.kind == "polyline":
                dash = f' stroke-dasharray="{",".join(map(str, a["dash"]))}"' if a["dash"] else ""
                marker = ""
                if a["arrow"]:
                    marker = f' marker-end="url(#arrow-{a["arrow"]}-marker)"'
                points = _points(a["points"])
                parts.append(
                    f'<polyline points="{points}" fill="none" stroke="{a["stroke"]}" '
                    f'stroke-width="{a["stroke_width"]}" stroke-linejoin="round" '
                    f'stroke-linecap="round" opacity="{a["opacity"]}"{dash}{marker}/>'
                )
            elif op.kind == "text":
                self._svg_text(parts, a, background=False)
            elif op.kind == "label":
                self._svg_text(parts, a, background=True)

        parts.append("</svg>")
        Path(path).write_text("\n".join(parts), encoding="utf-8")

    def _svg_text(self, parts, a, background=False):
        lines = a["text"].split("\n")
        line_height = a["size"] * 1.22
        total = line_height * len(lines)
        anchor = a.get("anchor", "mm")
        # SVG text-anchor values; vertical centering through per-line y offsets.
        text_anchor = {"mm": "middle", "lm": "start", "rm": "end"}.get(anchor, "middle")
        x = a["x"]
        y = a["y"]
        if background:
            font = _font(a["size"], a.get("weight", "normal"))
            width = max(font.getlength(line) for line in lines)
            height = line_height * len(lines)
            pad = a["pad"]
            parts.append(
                f'<rect x="{x - width / 2 - pad:.1f}" y="{y - height / 2 - pad:.1f}" '
                f'width="{width + 2 * pad:.1f}" height="{height + 2 * pad:.1f}" '
                f'rx="3" fill="{a["background"]}" stroke="#cbd5e1" stroke-width="0.8"/>'
            )
        for index, line in enumerate(lines):
            line_y = y + (index - (len(lines) - 1) / 2.0) * line_height
            parts.append(
                f'<text x="{x}" y="{line_y:.1f}" text-anchor="{text_anchor}" '
                f'dominant-baseline="middle" font-family="Segoe UI, Arial, sans-serif" '
                f'font-size="{a["size"]}" font-weight="{a.get("weight", "normal")}" '
                f'font-style="{a.get("style", "normal")}" fill="{a["color"]}" '
                f'opacity="{a.get("opacity", 1.0)}">{_escape(line)}</text>'
            )

    # ------------------------------------------------------------------ PNG output
    def save_png(self, path: Path | str, scale: float = 2.0):
        image = Image.new("RGB", (int(self.width * scale), int(self.height * scale)), WHITE)
        draw = ImageDraw.Draw(image)

        for op in self.ops:
            a = op.args
            if op.kind == "rect":
                box = [a["x"] * scale, a["y"] * scale,
                       (a["x"] + a["w"]) * scale, (a["y"] + a["h"]) * scale]
                if a["radius"] > 0:
                    draw.rounded_rectangle(box, radius=a["radius"] * scale, fill=a["fill"],
                                           outline=a["stroke"], width=max(1, round(a["stroke_width"] * scale)))
                else:
                    draw.rectangle(box, fill=a["fill"], outline=a["stroke"],
                                   width=max(1, round(a["stroke_width"] * scale)))
                if a["dash"] and a["stroke"] != "none":
                    # Обрамление поверх сплошной заливки не воспроизводится: для схем
                    # пунктир используется только у линий и рамок групп.
                    pass
            elif op.kind == "ellipse":
                box = [(a["cx"] - a["rx"]) * scale, (a["cy"] - a["ry"]) * scale,
                       (a["cx"] + a["rx"]) * scale, (a["cy"] + a["ry"]) * scale]
                draw.ellipse(box, fill=a["fill"], outline=a["stroke"],
                             width=max(1, round(a["stroke_width"] * scale)))
            elif op.kind == "polyline":
                self._png_polyline(draw, a, scale)
            elif op.kind == "text":
                self._png_text(draw, a, scale, background=False)
            elif op.kind == "label":
                self._png_text(draw, a, scale, background=True)

        image.save(path)

    def _png_polyline(self, draw, a, scale):
        points = [(x * scale, y * scale) for x, y in a["points"]]
        width = max(1, round(a["stroke_width"] * scale))
        color = a["stroke"]
        if a["dash"]:
            for index in range(len(points) - 1):
                self._dashed_segment(draw, points[index], points[index + 1], color, width,
                                     [v * scale for v in a["dash"]])
        else:
            draw.line(points, fill=color, width=width, joint="curve")
        if a["arrow"] and len(points) >= 2:
            self._arrowhead(draw, points[-2], points[-1], a["arrow"],
                            a["marker_size"] * scale, width)

    @staticmethod
    def _dashed_segment(draw, start, end, color, width, pattern):
        x1, y1 = start
        x2, y2 = end
        length = math.hypot(x2 - x1, y2 - y1)
        if length <= 0:
            return
        dx = (x2 - x1) / length
        dy = (y2 - y1) / length
        position = 0.0
        index = 0
        while position < length:
            segment = pattern[index % len(pattern)]
            nxt = min(length, position + segment)
            if index % 2 == 0:
                draw.line([(x1 + dx * position, y1 + dy * position),
                           (x1 + dx * nxt, y1 + dy * nxt)], fill=color, width=width)
            position = nxt
            index += 1

    @staticmethod
    def _arrowhead(draw, previous, tip, arrow, size, width):
        x1, y1 = previous
        x2, y2 = tip
        angle = math.atan2(y2 - y1, x2 - x1)
        back_x = x2 - math.cos(angle) * size
        back_y = y2 - math.sin(angle) * size
        perp_x = math.cos(angle + math.pi / 2.0)
        perp_y = math.sin(angle + math.pi / 2.0)
        left = (back_x + perp_x * size * 0.5, back_y + perp_y * size * 0.5)
        right = (back_x - perp_x * size * 0.5, back_y - perp_y * size * 0.5)
        if arrow == "open":
            draw.line([left, tip, right], fill=LINE, width=width, joint="curve")
        elif arrow == "hollow":
            draw.polygon([tip, left, right], fill=WHITE, outline=LINE)
            draw.line([tip, left, right, tip], fill=LINE, width=width)
        else:
            draw.polygon([tip, left, right], fill=LINE)

    def _png_text(self, draw, a, scale, background=False):
        lines = a["text"].split("\n")
        size = a["size"] * scale
        font = _font(a["size"], a.get("weight", "normal"), a.get("style", "normal"), scale)
        line_height = size * 1.22
        count = len(lines)
        x = a["x"] * scale
        y = a["y"] * scale
        anchor = {"mm": "mm", "lm": "lm", "rm": "rm"}.get(a.get("anchor", "mm"), "mm")

        if background:
            width = max(font.getlength(line) for line in lines)
            height = line_height * count
            pad = a["pad"] * scale
            box = [x - width / 2 - pad, y - height / 2 - pad,
                   x + width / 2 + pad, y + height / 2 + pad]
            draw.rounded_rectangle(box, radius=3 * scale, fill=a["background"],
                                   outline="#cbd5e1", width=max(1, round(0.8 * scale)))

        for index, line in enumerate(lines):
            line_y = y + (index - (count - 1) / 2.0) * line_height
            draw.text((x, line_y), line, font=font, fill=a["color"], anchor=anchor)
