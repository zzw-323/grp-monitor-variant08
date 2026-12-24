# GRP Monitor — мониторинг газорегуляторного пункта (вариант 08)

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?logo=cmake&logoColor=white)](CMakeLists.txt)
[![GoogleTest](https://img.shields.io/badge/tests-54%20passed-brightgreen)](docs/REPORT.md#7-测试)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

[![CMake CI](https://github.com/zzw-323/grp-monitor-variant08/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/zzw-323/grp-monitor-variant08/actions/workflows/ci.yml)
[![Documentation](https://github.com/zzw-323/grp-monitor-variant08/actions/workflows/docs.yml/badge.svg?branch=main)](https://zzw-323.github.io/grp-monitor-variant08/)
[![Release](https://img.shields.io/github/v/release/zzw-323/grp-monitor-variant08)](https://github.com/zzw-323/grp-monitor-variant08/releases)

**GitHub:** https://github.com/zzw-323/grp-monitor-variant08  
**Документация (GitHub Pages):** https://zzw-323.github.io/grp-monitor-variant08/

Консольное приложение на **C++17** для регистрации, контроля и мониторинга параметров
газорегуляторного пункта (ГРП). Проект выполнен по семестровому заданию
«Технологии программирования»: реализация завершённого программного продукта с
конфигурацией, источником данных, контролем порогов, журналированием, расчётом
производственных показателей, отчётом, UML-моделью, модульными тестами, CMake и
Doxygen.

> Приложение, модульная библиотека и тесты полностью собираются как **C++17**.
> Модульные интерфейсы оформлены через таблицы операций (function-pointer vtable),
> что позволяет независимо заменять реализации и тестировать модули.

## Команда

| Участник | Вклад |
|---|---:|
| Чжан Цзывэнь ([zzw-323](https://github.com/zzw-323)) | 50 % |
| [zhouyuan-918](https://github.com/zhouyuan-918) | 50 % |

## Возможности

| Требование варианта 08 | Реализация |
|---|---|
| Настройка набора датчиков, порогов и единиц | `src/config.cpp`, файл `config/grp.conf`, параметры `--set key=value` |
| Получение измерений: PRNG и чтение журнала | `src/source.cpp`, `src/source_sim.cpp`, `src/source_file.cpp` |
| Контроль порогов: норма / предупреждение / авария | `src/classifier.cpp` |
| Оповещение подписчиков: консоль и файл | `GrpEventBus`, `GrpObserver`, `src/observer.cpp` |
| Журналирование значений и событий | консольный и файловый наблюдатели, `--log` |
| Расчёт средних, минимумов, максимумов и интегрального расхода | `src/stats.cpp` |
| Формирование отчёта по запросу | `src/report.cpp`, команда `report [файл]` |
| Суммарный расход газа и переключения линий | статистика и события `LINE_SWITCH` |
| Отчёт о событиях ГРП и газоснабжении | разделы отчёта, события `GAS_SUPPLY_*` |
| Не менее трёх паттернов проектирования | Adapter, Strategy, Factory Method, Observer, Command |
| UML, тесты GoogleTest, CMake, Doxygen | см. разделы ниже и [отчёт](docs/REPORT.md) |

Приложение поддерживает контролируемые параметры:

- давление на входе (МПа) — предупреждение при значении вне `[0,3; 0,6]`;
- давление на выходе (МПа) — предупреждение при отклонении от уставки на `±10 %`,
  авария при `±20 %`;
- расход газа (м³/ч) — контролируется по дополнительным необязательным границам;
- температура газа (°C) — дополнительный необязательный контроль;
- загазованность (% НКПР) — предупреждение `>10`, авария `>20`;
- состояние фильтра — предупреждение при перепаде давления `≥6 кПа`;
- состояние регулятора (рабочая линия, резерв, отказ);
- состояние предохранительного клапана и признак газоснабжения.

## Архитектура

```text
                 +---------------------------+
 config/grp.conf |        GrpConfig          |
   CLI --set --->| пороги, единицы, параметры|
                 +-------------+-------------+
                               |
                     +---------v----------+
                     | GrpReadingSource   |<---- Adapter + Factory Method
                     +---------+----------+
                     /                    \
          GrpSimSource                 GrpFileSource
       + Strategy (4 профиля)         (CSV-журнал)
                     \                    /
                      +--------v---------+
                      |     GrpEngine    |
                      | классификация    |
                      | события, статистика|
                      +---+----------+---+
                          |          |
                   GrpStatistics  GrpEventBus ---> GrpObserver
                                        +---> ConsoleObserver
                                        +---> FileObserver
                                          (Observer)

         GrpCommandRegistry -> GrpCommand -> GrpApplication
                                  (Command)   /          \
                                          GrpEngine    GrpReadingSource
```

Подробное описание модулей, диаграммы и обоснование паттернов приведены в
[docs/REPORT.md](docs/REPORT.md).

### Паттерны в C-реализации

- **Adapter** — `GrpFileSource` адаптирует CSV-строки к интерфейсу `GrpReadingSource`.
- **Strategy** — `GrpSimStrategy` выбирает один из профилей `normal`, `warning`,
  `emergency`, `mixed`; смена стратегии меняет поведение источника без изменения ядра.
- **Factory Method** — `grp_source_factory_create()` выбирает и создаёт источник по
  виду; профиль выступает фабрикой конкретной стратегии.
- **Observer** — `GrpEventBus` рассылает `GrpEvent` подписчикам; консоль и файл
  подключаются без изменения ядра.
- **Command** — `GrpCommandRegistry` хранит команды `read`, `status`, `stats`, `events`,
  `report`, `reset`, `help`, `quit`; каждая команда инкапсулирует запрос пользователя.

## Сборка

Требования: CMake 3.16+, компилятор C++17, Doxygen (необязательно). GoogleTest
1.14.0 уже находится в `third_party/googletest`, поэтому сеть при сборке не нужна.

Одноконфигурационный генератор (Ninja, Makefiles):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Многоконфигурационный генератор (Visual Studio):

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Исполняемый файл будет находиться в `build/grp-monitor` (или
`build/Release/grp-monitor.exe` для Visual Studio). Отключить тесты:
`-DGRP_BUILD_TESTS=OFF`.

Сборка Doxygen-документации:

```sh
doxygen docs/Doxyfile
# или
cmake --build build --target docs
```

Готовый HTML-отчёт появится в `docs/doxygen/html/index.html`.

## Запуск

Демонстрационный сценарий с 24 измерениями, журналом и отчётом:

```powershell
.\build\Release\grp-monitor.exe --config config\grp.conf --profile mixed --cycles 24 `
    --log logs\grp.log --report reports\grp_report.txt --quiet
```

Чтение CSV-журнала:

```powershell
.\build\Release\grp-monitor.exe --source file --readings data\readings.csv --batch
```

Интерактивный режим:

```text
grp> read 24
grp> stats
grp> events 20
grp> report reports\grp_report.txt
grp> quit
```

### Параметры командной строки

| Параметр | Назначение |
|---|---|
| `--config <файл>` | загрузить INI-подобную конфигурацию |
| `--source <sim\|file>` | выбрать источник измерений |
| `--readings <файл>` | CSV-журнал; подразумевает `--source file` |
| `--profile <имя>` | профиль имитации `normal`, `warning`, `emergency`, `mixed` |
| `--seed <n>` | зерно генератора PRNG |
| `--interval <сек>` | шаг времени имитации |
| `--set key=value` | переопределить параметр конфигурации (можно повторять) |
| `--cycles <n>` | сразу прочитать `n` измерений |
| `--log <файл>` | журнал значений и событий в текстовый файл |
| `--report <файл>` | сформировать отчёт после чтения и выйти |
| `--batch` | не запускать интерактивный режим |
| `--quiet` | не выводить события в консоль |
| `--help`, `--version` | справка и версия |

Приоритет настроек: значения по умолчанию → файл конфигурации → `--set` →
отдельные флаги (`--profile`, `--seed`, `--interval`).

### Команды интерактивного режима

| Команда | Назначение |
|---|---|
| `read [N]` | прочитать `N` измерений (по умолчанию `default_cycles`) |
| `status` | текущее состояние и активные отклонения |
| `stats` | статистика и производственные показатели текущего интервала |
| `events [N]` | последние `N` событий |
| `report [файл]` | отчёт в консоль или в файл |
| `reset` | начать новый интервал учёта |
| `help` | список команд |
| `quit` | выход |

Аргументы с пробелами заключаются в кавычки: `report "reports\my report.txt"`.

## Конфигурация

Пример находится в [config/grp.conf](config/grp.conf). Основные ключи:

```ini
[grp]
setpoint_out_mpa=0.300
history_limit=4096

[thresholds]
inlet_warn_low_mpa=0.300
inlet_warn_high_mpa=0.600
outlet_warn_pct=10.0
outlet_alarm_pct=20.0
contamination_warn_pct=10.0
contamination_alarm_pct=20.0
filter_warn_kpa=6.0
flow_warn_enabled=false
flow_warn_low_m3h=100.0
flow_warn_high_m3h=2000.0
temperature_warn_enabled=false
temperature_warn_low_c=-10.0
temperature_warn_high_c=50.0

[simulation]
seed=20260808
interval_s=1.0
default_cycles=24
profile=mixed

[units]
unit_pressure=МПа
unit_flow=м³/ч
unit_temperature=°C
unit_contamination=% НКПР
unit_filter_dp=кПа
```

Расход и температура по умолчанию не влияют на состояние, поскольку в варианте 08
для них не заданы пороги; контроль включается флагами `flow_warn_enabled` и
`temperature_warn_enabled`. Единицы измерения являются отображаемыми: расчётная
модель оперирует МПа, м³/ч, °C, % НКПР и кПа.

Правила классификации:

| Параметр | Норма | Предупреждение | Авария |
|---|---|---|---|
| Давление на входе | `[low; high]` | `< low` или `> high` | — |
| Давление на выходе | отклонение `< warn` | `≥ warn` | `≥ alarm` |
| Загазованность | `≤ warn` | `> warn` | `> alarm` |
| Перепад на фильтре | `< warn` | `≥ warn` | — |
| Регулятор | рабочая/резервная | — | отказ |
| Предохранительный клапан | норма | — | сработал |

Резервная линия считается нормальным режимом, но её переключение учитывается
счётчиком и событием `LINE_SWITCH`. Газоснабжение считается прерванным при
срабатывании предохранительного клапана или отказе регулятора.

## Источник измерений

### Имитация

Генератор `xorshift32` детерминирован для выбранного `seed`; время идёт с шагом
`interval_s`. Профили:

- `normal` — штатные значения без нарушений;
- `warning` — циклическая выдача предупреждений (входное давление, выходное
  давление `+12…17 %`, засорение фильтра, загазованность `12…18 %`);
- `emergency` — аварийные ситуации (выход `+25…35 %`, загазованность `>20 %`,
  срабатывание ПК с потерей газа, отказ регулятора);
- `mixed` — 24-шаговый сценарий: норма → резерв → предупреждения → аварии →
  восстановление. Используется для демонстрации и отчётов.

### CSV-журнал

Файл [data/readings.csv](data/readings.csv) содержит заголовок и 11 измерений.
Формат строки (9 полей):

```text
timestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve
```

`regulator` принимает значения `working`, `reserve`, `failed` (также `0/1/2` и
русские наименования), `safety_valve` — `0/1`, `true/false`. Поддерживаются
комментарии `#`, пустые строки, UTF-8 BOM и переводы строк CRLF. При ошибке разбора
сообщение содержит номер строки; при исчерпании файла источник возвращает
`GRP_SOURCE_EOF`.

## Журнал и отчёт

Файл журнала содержит строки с разделителем табуляции:

```text
id<TAB>time_s<TAB>event<TAB>severity<TAB>message
```

Типы событий: `READING`, `PARAM_CHANGE`, `STATE_CHANGE`, `LINE_SWITCH`,
`REGULATOR_FAILURE`, `SAFETY_VALVE`, `GAS_SUPPLY_LOST`, `GAS_SUPPLY_RESTORED`,
`COMMAND`, `SYSTEM`. Журнал сбрасывается на диск после каждого события.

Отчёт содержит:

- период, число измерений, длительность, текущее состояние и газоснабжение;
- настройки порогов;
- суммарный расход газа (интеграл расхода методом трапеций), количество
  переключений линий и прерываний газоснабжения;
- число измерений в каждом состоянии;
- средние, минимальные и максимальные значения шести числовых параметров;
- хронологию событий ГРП и газоснабжения.

`reset` начинает новый интервал учёта: очищает статистику и историю событий, но
сохраняет последнее измерение как базу для обнаружения переходов.

Примеры сформированных файлов: [docs/examples/grp.log](docs/examples/grp.log) и
[docs/examples/grp_report.txt](docs/examples/grp_report.txt).

## Тестирование

GoogleTest-набор содержит **54 теста** в 7 наборах:

| Набор | Что проверяет |
|---|---|
| `ConfigTest` | значения по умолчанию, применение параметров, загрузка файла, ошибки и границы |
| `ClassifierTest` | все пороги, резерв/отказ, ПК, необязательные границы расхода и температуры |
| `SourceTest` | профили PRNG, детерминизм, CSV, BOM/CRLF, ошибки, фабрика |
| `StatsTest` | минимум/максимум/среднее, интеграл расхода, сброс, некорректные интервалы |
| `EngineTest` | события, переходы состояний, переключения линий, газоснабжение, история, сброс |
| `ReportTest` | содержимое отчёта, файл, консольный и файловый наблюдатели |
| `CommandsTest` | выполнение команд, кавычки, сброс, `quit`, некорректный ввод |

Результат последнего прогона: `54 tests from 7 test suites`, все успешно. Подробности —
в разделе 7 [отчёта](docs/REPORT.md#7-测试).

## Структура проекта

```text
.
├── CMakeLists.txt
├── include/grp/            публичные заголовки
├── src/                    реализация C++17
├── tests/                  GoogleTest-тесты (C++17)
├── config/grp.conf         конфигурация
├── data/readings.csv       пример CSV-журнала
├── docs/REPORT.md          отчёт (китайская версия)
├── docs/REPORT_RU.md       отчёт (русский оригинал)
├── docs/uml/               диаграммы (SVG, PNG)
├── docs/Doxyfile           конфигурация Doxygen
├── logs/, reports/         каталоги для результатов запуска
├── tools/                  генератор UML (Python + Pillow)
└── third_party/googletest  GoogleTest 1.14.0 (BSD-3-Clause)
```

## GitHub, документация и Git

- Полный отчёт: [docs/REPORT.md](docs/REPORT.md) (китайская версия); русский
  оригинал — [docs/REPORT_RU.md](docs/REPORT_RU.md).
- Требования варианта 08: [docs/requirements/variant_08_requirements.md](docs/requirements/variant_08_requirements.md);
  китайский перевод — [docs/requirements/variant_08_requirements_zh.md](docs/requirements/variant_08_requirements_zh.md).
- Doxygen: `docs/Doxyfile`; локально документация генерируется в
  `docs/doxygen/html`, а в GitHub Pages её публикует workflow `Documentation`.
- Соглашения по веткам и коммитам: [docs/GIT_WORKFLOW.md](docs/GIT_WORKFLOW.md).
- Пошаговая публикация и настройка GitHub: [docs/GITHUB_SETUP.md](docs/GITHUB_SETUP.md).
- Репозиторий опубликован: [zzw-323/grp-monitor-variant08](https://github.com/zzw-323/grp-monitor-variant08)
  (ветки `main`, `develop` и тег `v1.1.0`; remote `origin` настроен).
- GitHub Actions:
  - `CMake CI` — сборка и 54 теста GoogleTest на Ubuntu/GCC и Windows/MSVC;
  - `Documentation` — сборка Doxygen и публикация на GitHub Pages;
  - `Release` — по тегу `v*` собирает Windows/Linux-архивы, SHA256 и GitHub Release.
- Dependabot обновляет версии GitHub Actions (`dependabot.yml`).
- Шаблоны: [pull request](.github/pull_request_template.md),
  [баг](.github/ISSUE_TEMPLATE/bug_report.yml),
  [предложение](.github/ISSUE_TEMPLATE/feature_request.yml).
- [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md),
  [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), [CHANGELOG.md](CHANGELOG.md).

## Лицензия

Код проекта распространяется по лицензии MIT (см. [LICENSE](LICENSE)).
Вендоренная библиотека GoogleTest имеет собственную лицензию BSD-3-Clause.
