"""Генерация UML-диаграмм проекта в docs/uml (SVG и PNG)."""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))

from umlkit import Canvas, INK, LINE, MUTED, WHITE  # noqa: E402

OUT = ROOT / "docs" / "uml"
OUT.mkdir(parents=True, exist_ok=True)

USE_CASE_FILL = "#eef6ff"
USE_CASE_STROKE = "#2563eb"
NOTE_FILL = "#fffbeb"
NOTE_STROKE = "#d97706"

DATA_HEADER = "#e2e8f0"
SOURCE_HEADER = "#ede9fe"
CORE_HEADER = "#dbeafe"
COMMAND_HEADER = "#d1fae5"


def title(canvas: Canvas, caption: str, subtitle: str):
    canvas.text(canvas.width / 2, 44, caption, size=28, weight="bold")
    canvas.text(canvas.width / 2, 78, subtitle, size=15, color=MUTED)


def include_arrow(canvas: Canvas, points, label_at):
    canvas.polyline(points, stroke=LINE, stroke_width=1.5, dash=(7, 5), arrow="open", marker_size=11)
    canvas.label(label_at[0], label_at[1], "«include»", size=12.5, color=MUTED, style="italic")


def group(canvas: Canvas, x, y, w, h, caption, fill="#f8fafc"):
    canvas.rect(x, y, w, h, fill=fill, stroke="#94a3b8", stroke_width=1.5, radius=10)
    canvas.text(x + 18, y + 27, caption, size=19, weight="bold", color="#1e293b", anchor="lm")


def class_box(canvas: Canvas, x, y, w, name, stereotype=None, attrs=(), methods=(),
              header_fill=DATA_HEADER, line_h=16.5, title_size=16):
    header_h = 48 if stereotype else 34
    attr_h = len(attrs) * line_h + 12 if attrs else 0
    method_h = len(methods) * line_h + 12 if methods else 0
    height = header_h + attr_h + method_h

    canvas.rect(x, y, w, height, fill=WHITE, stroke=LINE, stroke_width=1.5, radius=3)
    canvas.rect(x, y, w, header_h, fill=header_fill, stroke=LINE, stroke_width=1.5, radius=3)
    if stereotype:
        canvas.text(x + w / 2, y + 14, stereotype, size=11.5, color=MUTED, style="italic")
        canvas.text(x + w / 2, y + 32, name, size=title_size, weight="bold")
    else:
        canvas.text(x + w / 2, y + 17, name, size=title_size, weight="bold")

    cursor = y + header_h
    if attrs:
        canvas.polyline([(x, cursor), (x + w, cursor)], stroke=LINE, stroke_width=1.0)
        for index, line in enumerate(attrs):
            canvas.text(x + 10, cursor + 7 + line_h * (index + 0.5), line, size=12.5,
                        anchor="lm", color="#0f172a")
        cursor += attr_h
    if methods:
        canvas.polyline([(x, cursor), (x + w, cursor)], stroke=LINE, stroke_width=1.0)
        for index, line in enumerate(methods):
            canvas.text(x + 10, cursor + 7 + line_h * (index + 0.5), line, size=12.5,
                        anchor="lm", color="#0f172a")
    return height


def build_use_cases() -> Canvas:
    canvas = Canvas(1500, 1020, "Диаграмма прецедентов")
    title(canvas, "Диаграмма прецедентов (вариант 08)",
          "Система регистрации и мониторинга параметров газорегуляторного пункта")

    canvas.rect(300, 105, 900, 790, fill="#f8fafc", stroke="#64748b", stroke_width=1.8, radius=12)
    canvas.text(750, 136, "Система мониторинга ГРП", size=23, weight="bold")
    canvas.polyline([(300, 158), (1200, 158)], stroke="#cbd5e1", stroke_width=1.2)

    # Actors.
    canvas.actor(150, 190, "Настройщик", head=18)
    canvas.actor(150, 620, "Оператор", head=18)
    canvas.actor(1350, 190, "Источник\nизмерений", head=18)
    canvas.actor(1350, 500, "Подписчики\n(журнал, консоль)", head=18)

    # Use cases.
    use_cases = [
        (520, 222, "Настроить конфигурацию\n(пороги, единицы)"),
        (900, 222, "Получить измерения\n(PRNG / CSV)"),
        (520, 356, "Классифицировать\nсостояние"),
        (900, 356, "Оповестить\nподписчиков"),
        (520, 490, "Рассчитать\nпоказатели"),
        (900, 490, "Вести журнал\nсобытий"),
        (520, 624, "Выполнить\nкоманду"),
        (900, 624, "Сформировать\nотчёт"),
    ]
    for cx, cy, label in use_cases:
        canvas.ellipse(cx, cy, 145, 45, fill=USE_CASE_FILL, stroke=USE_CASE_STROKE, stroke_width=1.7)
        canvas.text(cx, cy - 2, label, size=17, color="#1e3a8a")

    # Actor associations.
    canvas.polyline([(181, 237), (375, 222)], stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.polyline([(1319, 237), (1045, 222)], stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.polyline([(181, 667), (375, 624)], stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.polyline([(181, 700), (1120, 700), (1120, 624), (1045, 624)],
                    stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.polyline([(1319, 547), (1120, 547), (1120, 356), (1045, 356)],
                    stroke=LINE, stroke_width=1.6, arrow="filled")

    # Include dependencies.
    include_arrow(canvas, [(900, 267), (900, 283), (520, 283), (520, 311)], (705, 272))
    include_arrow(canvas, [(665, 356), (755, 356)], (710, 338))
    include_arrow(canvas, [(520, 401), (520, 445)], (574, 422))
    include_arrow(canvas, [(900, 401), (900, 445)], (954, 422))
    include_arrow(canvas, [(665, 490), (718, 490), (718, 624), (755, 624)], (774, 552))

    # Explanatory note.
    canvas.rect(440, 735, 620, 105, fill=NOTE_FILL, stroke=NOTE_STROKE, stroke_width=1.4, radius=8)
    canvas.text(750, 762, "Внешние события ГРП", size=16, weight="bold", color="#92400e")
    canvas.text(750, 790,
                "переключение рабочей/резервной линии, отказ регулятора,\n"
                "срабатывание предохранительного клапана, потеря и восстановление газа",
                size=14, color="#78350f")

    canvas.polyline([(450, 932), (530, 932)], stroke=LINE, stroke_width=1.5)
    canvas.polyline([(450, 972), (530, 972)], stroke=LINE, stroke_width=1.5, dash=(7, 5), arrow="open")
    canvas.text(545, 932, "ассоциация актора с прецедентом", size=14, color=MUTED, anchor="lm")
    canvas.text(545, 972, "зависимость «include»", size=14, color=MUTED, anchor="lm")
    return canvas


def build_classes() -> Canvas:
    canvas = Canvas(1900, 1440, "Диаграмма классов")
    title(canvas, "Диаграмма классов (вариант 08)",
          "Основные типы, модули и использованные паттерны проектирования")

    # Groups.
    group(canvas, 30, 100, 350, 600, "Данные и конфигурация", fill="#f8fafc")
    group(canvas, 405, 100, 690, 600, "Источники: Adapter, Factory Method, Strategy", fill="#faf5ff")
    group(canvas, 1115, 100, 755, 700, "Ядро и наблюдение: Observer", fill="#f8fbff")
    group(canvas, 405, 860, 1465, 470, "Приложение и команды: Command", fill="#f7fefb")

    # Data classes.
    class_box(canvas, 55, 155, 300, "GrpConfig",
              attrs=("+ setpoint_out_mpa", "+ inlet/outlet threshold", "+ contamination threshold",
                     "+ filter_warn_kpa", "+ units[5]", "+ seed, interval, profile"),
              methods=("+ load(path)", "+ apply_value(key, value)", "+ validate()"))
    class_box(canvas, 55, 365, 300, "GrpReading",
              attrs=("+ timestamp_s", "+ pressure_in_mpa", "+ pressure_out_mpa", "+ flow_m3h",
                     "+ temperature_c", "+ contamination_pct", "+ filter_dp_kpa",
                     "+ regulator, safety_valve"))
    class_box(canvas, 55, 550, 300, "GrpEvaluation",
              attrs=("+ overall: GrpStatus", "+ sensor[GRP_SENSOR_COUNT]",
                     "+ outlet_deviation_pct", "+ gas_supply_available"))

    # Source cluster.
    interface_h = class_box(canvas, 450, 155, 290, "GrpReadingSource", stereotype="«interface»",
                            methods=("+ next(out, err): GrpSourceResult", "+ destroy()"),
                            header_fill=SOURCE_HEADER)
    class_box(canvas, 780, 155, 280, "GrpSourceFactory", stereotype="«Factory Method»",
              methods=("+ create(kind, config, profile, path)",),
              header_fill=SOURCE_HEADER)
    class_box(canvas, 440, 300, 290, "GrpSimSource", stereotype="«Adapter»",
              attrs=("- strategy: GrpSimStrategy", "- rng_state, sample_index"),
              methods=("+ next(out, err)", "+ destroy()"), header_fill=SOURCE_HEADER)
    class_box(canvas, 750, 300, 290, "GrpFileSource", stereotype="«Adapter»",
              attrs=("- file: FILE *", "- line_number, header_checked"),
              methods=("+ next(out, err)", "+ destroy()"), header_fill=SOURCE_HEADER)
    class_box(canvas, 440, 480, 290, "GrpSimStrategy", stereotype="«Strategy»",
              attrs=("- generate: GrpSimGenerateFn", "- rng_state", "- timestamp, sample_index"),
              methods=("+ generate(out)",), header_fill=SOURCE_HEADER)
    class_box(canvas, 750, 480, 290, "Профили Strategy", attrs=(
        "normal — штатный режим", "warning — предупреждения",
        "emergency — аварии", "mixed — полный сценарий"),
        header_fill=SOURCE_HEADER, title_size=15)

    # Core cluster.
    class_box(canvas, 1150, 170, 300, "GrpEngine", attrs=(
        "- config: GrpConfig", "- bus: GrpEventBus *", "- last_reading, statistics",
        "- events[history_limit]", "- previous evaluation", "- event_sequence"),
        methods=("+ process(reading)", "+ reset_interval()", "+ events(count)"),
        header_fill=CORE_HEADER)
    class_box(canvas, 1510, 155, 300, "GrpEventBus", attrs=(
        "- observers: GrpObserver **", "- count, capacity"),
        methods=("+ subscribe(observer)", "+ publish(event)", "+ destroy()"),
        header_fill=CORE_HEADER)
    class_box(canvas, 1510, 330, 300, "GrpObserver", stereotype="«interface»",
              methods=("+ on_event(event)", "+ destroy()"), header_fill=CORE_HEADER)
    class_box(canvas, 1460, 470, 160, "ConsoleObserver", methods=("+ on_event()", "+ destroy()"),
              header_fill=CORE_HEADER, title_size=11.5)
    class_box(canvas, 1650, 470, 190, "FileObserver", methods=("+ on_event()", "+ destroy()"),
              header_fill=CORE_HEADER, title_size=12.5)
    class_box(canvas, 1510, 600, 300, "GrpEvent", attrs=(
        "- id, timestamp_s", "- type, severity", "- message[512]"), header_fill=CORE_HEADER)
    class_box(canvas, 1150, 470, 300, "GrpStatistics", attrs=(
        "- sample_count, timestamps", "- total_volume_m3", "- series[6]: min/max/sum"),
        methods=("+ add(reading, previous)", "+ reset()"), header_fill=CORE_HEADER)
    class_box(canvas, 1150, 680, 300, "GrpReport", stereotype="«utility»",
              methods=("+ write(engine, FILE *)", "+ save(engine, path)"),
              header_fill=CORE_HEADER)

    # Application cluster.
    class_box(canvas, 440, 910, 350, "GrpApplication", attrs=(
        "- engine: GrpEngine *", "- source: GrpReadingSource *", "- out: FILE *", "- running"),
        methods=("+ read(requested)", "+ print_status()", "+ print_statistics()", "+ print_events()"),
        header_fill=COMMAND_HEADER)
    class_box(canvas, 830, 920, 300, "GrpCommandRegistry", attrs=(
        "- items: GrpCommand **", "- count"), methods=("+ create()", "+ execute(line)"),
        header_fill=COMMAND_HEADER)
    class_box(canvas, 1170, 920, 300, "GrpCommand", stereotype="«interface»",
              attrs=("- ops: GrpCommandOps *",), methods=("+ execute(app, argc, argv)",),
              header_fill=COMMAND_HEADER)
    canvas.rect(1510, 900, 330, 190, fill="#ecfdf5", stroke="#059669", stroke_width=1.4, radius=5)
    canvas.text(1675, 925, "Конкретные команды", size=15, weight="bold", color="#065f46")
    command_lines = ["ReadCommand", "StatusCommand", "StatsCommand", "EventsCommand",
                     "ReportCommand", "ResetCommand", "HelpCommand", "QuitCommand"]
    for index, line in enumerate(command_lines):
        canvas.text(1530 + (index % 2) * 150, 951 + (index // 2) * 24, line, size=12.5,
                    color="#064e3b", anchor="lm")

    # Relations: sources.
    canvas.polyline([(585, 300), (585, 247)], stroke=LINE, stroke_width=1.4, dash=(7, 5),
                    arrow="hollow", marker_size=12)
    canvas.polyline([(820, 300), (820, 265), (700, 265), (700, 247)], stroke=LINE,
                    stroke_width=1.4, dash=(7, 5), arrow="hollow", marker_size=12)
    canvas.polyline([(780, 200), (740, 200)], stroke=LINE, stroke_width=1.4, dash=(7, 5),
                    arrow="open", marker_size=11)
    canvas.polyline([(585, 436), (585, 480)], stroke=LINE, stroke_width=1.4,
                    arrow="filled", marker_size=11)
    canvas.label(642, 456, "strategy", size=11.5, color=MUTED, style="italic", pad=3)
    canvas.polyline([(730, 552), (750, 552)], stroke=LINE, stroke_width=1.4, dash=(7, 5),
                    arrow="open", marker_size=11)

    # Relations: core.
    canvas.polyline([(1450, 240), (1510, 240)], stroke=LINE, stroke_width=1.4,
                    arrow="filled", marker_size=11)
    canvas.label(1480, 224, "publish", size=11.5, color=MUTED, style="italic", pad=3)
    canvas.polyline([(1660, 298), (1660, 330)], stroke=LINE, stroke_width=1.4,
                    arrow="filled", marker_size=11)
    canvas.label(1736, 314, "уведомляет", size=11.5, color=MUTED, style="italic", pad=3)
    canvas.polyline([(1540, 470), (1540, 422)], stroke=LINE, stroke_width=1.4, dash=(7, 5),
                    arrow="hollow", marker_size=12)
    canvas.polyline([(1745, 470), (1745, 422)], stroke=LINE, stroke_width=1.4, dash=(7, 5),
                    arrow="hollow", marker_size=12)
    canvas.polyline([(1300, 372), (1300, 470)], stroke=LINE, stroke_width=1.4,
                    arrow="filled", marker_size=11)
    canvas.label(1358, 424, "обновляет", size=11.5, color=MUTED, style="italic", pad=3)

    # Relations: commands and application.
    canvas.polyline([(790, 1020), (810, 1020), (810, 830), (1475, 830),
                     (1475, 300), (1450, 300)],
                    stroke=LINE, stroke_width=1.4, dash=(7, 5), arrow="open", marker_size=11)
    canvas.label(1120, 812, "engine", size=11.5, color=MUTED, style="italic", pad=3)
    canvas.polyline([(440, 1020), (392, 1020), (392, 225), (450, 225)],
                    stroke=LINE, stroke_width=1.4, dash=(7, 5), arrow="open", marker_size=11)
    canvas.polyline([(1130, 970), (1170, 970)], stroke=LINE, stroke_width=1.4,
                    arrow="filled", marker_size=11)
    canvas.label(1150, 950, "хранит", size=11.5, color=MUTED, style="italic", pad=3)
    canvas.polyline([(1510, 1010), (1470, 1010)], stroke=LINE, stroke_width=1.4, dash=(7, 5),
                    arrow="hollow", marker_size=12)
    canvas.polyline([(1320, 1034), (1320, 1150), (790, 1150), (790, 1118)],
                    stroke=LINE, stroke_width=1.4, dash=(7, 5), arrow="open", marker_size=11)
    canvas.label(1040, 1132, "execute(app, ...)", size=11.5, color=MUTED, style="italic", pad=3)

    # Legend.
    canvas.polyline([(455, 1372), (535, 1372)], stroke=LINE, stroke_width=1.4, arrow="open")
    canvas.text(550, 1372, "зависимость / использование", size=13, color=MUTED, anchor="lm")
    canvas.polyline([(920, 1372), (1000, 1372)], stroke=LINE, stroke_width=1.4, dash=(7, 5),
                    arrow="hollow")
    canvas.text(1015, 1372, "реализация интерфейса", size=13, color=MUTED, anchor="lm")
    canvas.polyline([(1420, 1372), (1500, 1372)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.text(1515, 1372, "ассоциация / вызов", size=13, color=MUTED, anchor="lm")
    return canvas


def build_sequence() -> Canvas:
    canvas = Canvas(1800, 1120, "Диаграмма последовательности")
    title(canvas, "Диаграмма последовательности (цикл чтения)",
          "Получение измерения, классификация, уведомление наблюдателей и учёт показателей")

    participants = [
        (100, 170, "Оператор", "#f1f5f9"),
        (330, 230, "GrpCommandRegistry\n(ReadCommand)", "#d1fae5"),
        (565, 180, "GrpApplication", "#d1fae5"),
        (805, 210, "GrpReadingSource\n(PRNG / CSV)", "#ede9fe"),
        (1045, 180, "GrpEngine", "#dbeafe"),
        (1285, 180, "GrpEventBus", "#dbeafe"),
        (1570, 230, "GrpObserver\n(журнал / консоль)", "#ede9fe"),
    ]
    for cx, width, label, fill in participants:
        canvas.rect(cx - width / 2, 110, width, 54, fill=fill, stroke=LINE, stroke_width=1.4, radius=4)
        canvas.text(cx, 137, label, size=14, weight="bold")
        canvas.polyline([(cx, 164), (cx, 1000)], stroke="#94a3b8", stroke_width=1.2, dash=(5, 6))

    # Loop frame border.
    frame = [(205, 300), (1715, 300), (1715, 815), (205, 815), (205, 300)]
    canvas.polyline(frame, stroke="#64748b", stroke_width=1.4, dash=(8, 6))

    # Activation bars.
    for x, y1, y2 in [(330, 202, 905), (565, 246, 858), (805, 350, 410),
                      (1045, 440, 792), (1285, 558, 694), (1570, 586, 694)]:
        canvas.rect(x - 7, y1, 14, y2 - y1, fill="#e2e8f0", stroke="#64748b", stroke_width=0.8)

    # Messages before the loop.
    canvas.polyline([(100, 214), (330, 214)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(215, 198, 'execute("read N")', size=13, color=INK, style="italic", pad=3)
    canvas.polyline([(330, 254), (565, 254)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(447, 238, "grp_app_read(N)", size=13, color=INK, style="italic", pad=3)

    # Reading loop.
    canvas.polyline([(565, 360), (805, 360)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(685, 344, "next()", size=13, color=INK, style="italic", pad=3)
    canvas.polyline([(805, 395), (565, 395)], stroke=LINE, stroke_width=1.4, dash=(6, 5),
                    arrow="open")
    canvas.label(688, 379, "GrpReading / EOF", size=13, color=INK, style="italic", pad=3)

    canvas.polyline([(565, 450), (1045, 450)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(805, 434, "process(reading)", size=13, color=INK, style="italic", pad=3)

    # Self-calls of the engine.
    canvas.polyline([(1045, 492), (990, 492), (990, 522), (1045, 522)],
                    stroke=LINE, stroke_width=1.3, arrow="filled")
    canvas.label(925, 507, "classify_reading();\nобнаружение переходов", size=12.5,
                 color=INK, style="italic", pad=3)
    canvas.polyline([(1045, 720), (990, 720), (990, 750), (1045, 750)],
                    stroke=LINE, stroke_width=1.3, arrow="filled")
    canvas.label(928, 735, "stats_add();\nобновление состояния", size=12.5,
                 color=INK, style="italic", pad=3)

    # Publication.
    canvas.polyline([(1045, 558), (1285, 558)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(1165, 542, "publish(READING)", size=13, color=INK, style="italic", pad=3)
    canvas.polyline([(1285, 594), (1570, 594)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(1430, 578, "on_event(event)", size=13, color=INK, style="italic", pad=3)
    canvas.polyline([(1045, 640), (1285, 640)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(1165, 624, "publish(остальные события)", size=13, color=INK,
                 style="italic", pad=3)
    canvas.polyline([(1285, 676), (1570, 676)], stroke=LINE, stroke_width=1.4, arrow="filled")
    canvas.label(1428, 660, "on_event(event)", size=13, color=INK, style="italic", pad=3)

    # Returns.
    canvas.polyline([(1045, 780), (565, 780)], stroke=LINE, stroke_width=1.4, dash=(6, 5),
                    arrow="open")
    canvas.label(800, 764, "true / false", size=13, color=INK, style="italic", pad=3)
    canvas.polyline([(565, 860), (330, 860)], stroke=LINE, stroke_width=1.4, dash=(6, 5),
                    arrow="open")
    canvas.label(448, 844, "processed", size=13, color=INK, style="italic", pad=3)
    canvas.polyline([(330, 892), (100, 892)], stroke=LINE, stroke_width=1.4, dash=(6, 5),
                    arrow="open")
    canvas.label(215, 876, "результат команды", size=13, color=INK, style="italic", pad=3)

    # Frame title sits on top of lifelines, so it is drawn last.
    canvas.label(430, 300, "loop [для каждого из N измерений; пока источник не исчерпан]",
                 size=13, style="italic", color=MUTED, background=WHITE)

    # Footer note.
    canvas.text(900, 1018,
                "Отчёт по требованию: report [file] → GrpReport::write() / save() → "
                "GrpEngine (статистика и история событий).",
                size=14, color=MUTED)
    canvas.text(900, 1048,
                "События READING, PARAM_CHANGE, STATE_CHANGE, LINE_SWITCH, REGULATOR_FAILURE, "
                "SAFETY_VALVE, GAS_SUPPLY_LOST/RESTORED публикуются через шину.",
                size=13.5, color=MUTED)
    return canvas


def build_states() -> Canvas:
    canvas = Canvas(1500, 900, "Диаграмма состояний")
    title(canvas, "Диаграмма состояний ГРП",
          "Состояние определяется как максимум статусов датчиков и оборудования")
    canvas.text(750, 112, "state = max(статусы датчиков); статусы: НОРМА / ПРЕДУПРЕЖДЕНИЕ / АВАРИЯ",
                size=14.5, color=MUTED)

    # Direct normal -> emergency arc.
    canvas.polyline([(270, 280), (270, 210), (1230, 210), (1230, 280)],
                    stroke=LINE, stroke_width=1.6, arrow="filled", marker_size=11)
    canvas.label(750, 190, "ПК сработал / отказ регулятора / Pвых ±20 % / C>20 %",
                 size=13.5, color="#7f1d1d", pad=4)

    # States.
    canvas.rect(120, 280, 300, 170, fill="#dcfce7", stroke="#15803d", stroke_width=2.0, radius=18)
    canvas.text(270, 312, "НОРМА", size=22, weight="bold", color="#166534")
    canvas.text(270, 350, "Pвых в пределах ±10 %", size=14, color="#166534")
    canvas.text(270, 378, "Pвх в [0.3; 0.6]; C ≤10 %", size=14, color="#166534")
    canvas.text(270, 406, "dPфильтра <6 кПа; регулятор исправен", size=14, color="#166534")
    canvas.text(270, 434, "предохранительный клапан — норма", size=14, color="#166534")

    canvas.rect(600, 280, 320, 170, fill="#fef3c7", stroke="#b45309", stroke_width=2.0, radius=18)
    canvas.text(760, 312, "ПРЕДУПРЕЖДЕНИЕ", size=21, weight="bold", color="#92400e")
    canvas.text(760, 350, "предупреждение хотя бы", size=14, color="#92400e")
    canvas.text(760, 378, "по одному датчику,", size=14, color="#92400e")
    canvas.text(760, 406, "аварийных признаков нет", size=14, color="#92400e")
    canvas.text(760, 434, "например ±10 % или dP ≥6 кПа", size=14, color="#92400e")

    canvas.rect(1080, 280, 300, 170, fill="#fee2e2", stroke="#b91c1c", stroke_width=2.0, radius=18)
    canvas.text(1230, 312, "АВАРИЯ", size=22, weight="bold", color="#991b1b")
    canvas.text(1230, 350, "Pвых вне ±20 %", size=14, color="#991b1b")
    canvas.text(1230, 378, "C >20 %", size=14, color="#991b1b")
    canvas.text(1230, 406, "ПК сработал / регулятор — отказ", size=14, color="#991b1b")
    canvas.text(1230, 434, "или иной аварийный признак", size=14, color="#991b1b")

    # Initial state.
    canvas.ellipse(64, 365, 11, 11, fill=INK, stroke=INK, stroke_width=1.0)
    canvas.polyline([(75, 365), (120, 365)], stroke=LINE, stroke_width=1.6, arrow="filled")

    # Normal -> warning.
    canvas.polyline([(420, 365), (600, 365)], stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.label(510, 345, "порог\nпредупреждения", size=13, color="#78350f", pad=3)

    # Warning -> emergency.
    canvas.polyline([(920, 365), (1080, 365)], stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.label(1000, 345, "аварийный\nпорог", size=13, color="#7f1d1d", pad=3)

    # Warning -> normal.
    canvas.polyline([(700, 450), (700, 492), (205, 492), (205, 450)],
                    stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.label(485, 516, "устранение отклонений", size=13, color="#166534", pad=3)

    # Emergency -> warning.
    canvas.polyline([(1230, 450), (1230, 555), (820, 555), (820, 450)],
                    stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.label(1025, 579, "снижение до предупреждения", size=13, color="#92400e", pad=3)

    # Emergency -> normal.
    canvas.polyline([(1310, 450), (1310, 655), (345, 655), (345, 450)],
                    stroke=LINE, stroke_width=1.6, arrow="filled")
    canvas.label(790, 680, "все параметры снова в норме", size=13, color="#166534", pad=3)

    # Note.
    canvas.rect(160, 735, 1180, 95, fill=NOTE_FILL, stroke=NOTE_STROKE, stroke_width=1.4, radius=8)
    canvas.text(750, 761, "Каждое измерение журналируется независимо от смены состояния.", size=14,
                color="#78350f")
    canvas.text(750, 788,
                "При переходе формируются события STATE_CHANGE и PARAM_CHANGE; "
                "смена резервной/рабочей линии считается событием LINE_SWITCH,",
                size=13.5, color="#78350f")
    canvas.text(750, 812,
                "но не переводит ГРП в предупреждение или аварию.",
                size=13.5, color="#78350f")
    return canvas


def save(canvas: Canvas, name: str):
    canvas.save_svg(OUT / f"{name}.svg")
    canvas.save_png(OUT / f"{name}.png", scale=2.0)
    print(f"written {name}.svg / {name}.png")


def main():
    save(build_use_cases(), "use_cases")
    save(build_classes(), "classes")
    save(build_sequence(), "sequence")
    save(build_states(), "states")


if __name__ == "__main__":
    main()
