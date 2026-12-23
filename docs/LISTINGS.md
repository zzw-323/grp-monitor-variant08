# Полные листинги исходного кода / 完整源代码清单

> Список сформирован из файлов репозитория `grp-monitor-variant08`.

> Полные листинги включают `CMakeLists.txt`, заголовки `include/grp/*.h`,
> исходники `src/*.c`, тесты `tests/test_*.cpp` и `tests/test_support.h`.

## Состав

- `CMakeLists.txt`
- `include/grp/app.h`
- `include/grp/classifier.h`
- `include/grp/commands.h`
- `include/grp/config.h`
- `include/grp/engine.h`
- `include/grp/event.h`
- `include/grp/observer.h`
- `include/grp/report.h`
- `include/grp/source.h`
- `include/grp/stats.h`
- `include/grp/types.h`
- `include/grp/util.h`
- `src/app.c`
- `src/classifier.c`
- `src/commands.c`
- `src/config.c`
- `src/engine.c`
- `src/event.c`
- `src/main.c`
- `src/observer.c`
- `src/report.c`
- `src/source.c`
- `src/source_file.c`
- `src/source_sim.c`
- `src/stats.c`
- `src/types.c`
- `src/util.c`
- `tests/test_classifier.cpp`
- `tests/test_commands.cpp`
- `tests/test_config.cpp`
- `tests/test_engine.cpp`
- `tests/test_report.cpp`
- `tests/test_source.cpp`
- `tests/test_stats.cpp`
- `tests/test_support.h`

## CMakeLists.txt

`````cmake
cmake_minimum_required(VERSION 3.16)

project(grp_monitor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(GRP_BUILD_TESTS "Build GoogleTest unit tests" ON)

function(grp_enable_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target_name} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

set(GRP_CORE_SOURCES
    src/util.c
    src/types.c
    src/config.c
    src/classifier.c
    src/source.c
    src/source_sim.c
    src/source_file.c
    src/event.c
    src/observer.c
    src/stats.c
    src/engine.c
    src/report.c
    src/app.c
    src/commands.c
)

add_library(grp_core STATIC ${GRP_CORE_SOURCES})
target_include_directories(grp_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
grp_enable_warnings(grp_core)
if(NOT MSVC)
    target_link_libraries(grp_core PUBLIC m)
endif()

add_executable(grp-monitor src/main.c)
target_link_libraries(grp-monitor PRIVATE grp_core)
grp_enable_warnings(grp-monitor)

if(GRP_BUILD_TESTS)
    enable_testing()
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest/CMakeLists.txt")
        add_subdirectory(third_party/googletest EXCLUDE_FROM_ALL)
    else()
        find_package(GTest QUIET)
        if(NOT GTest_FOUND)
            include(FetchContent)
            FetchContent_Declare(
                googletest
                URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
                DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            )
            set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
            FetchContent_MakeAvailable(googletest)
        endif()
    endif()

    add_executable(grp_tests
        tests/test_config.cpp
        tests/test_classifier.cpp
        tests/test_source.cpp
        tests/test_stats.cpp
        tests/test_engine.cpp
        tests/test_report.cpp
        tests/test_commands.cpp
    )
    target_link_libraries(grp_tests PRIVATE grp_core GTest::gtest_main)
    target_include_directories(grp_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_compile_definitions(grp_tests PRIVATE
        GRP_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )
    grp_enable_warnings(grp_tests)

    include(CTest)
    add_test(NAME grp_tests COMMAND grp_tests)
endif()

find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    add_custom_target(docs
        COMMAND ${DOXYGEN_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating Doxygen documentation"
        VERBATIM
    )
endif()

install(TARGETS grp-monitor RUNTIME DESTINATION bin)
`````

## include/grp/app.h

`````c
/**
 * @file app.h
 * @brief Состояние приложения и общие операции чтения/вывода.
 */
#ifndef GRP_APP_H
#define GRP_APP_H

#include "grp/engine.h"
#include "grp/source.h"

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Контекст консольного приложения. */
typedef struct GrpApplication {
    GrpEngine *engine;              /**< Ядро мониторинга. */
    GrpReadingSource *source;       /**< Источник измерений. */
    FILE *out;                      /**< Поток вывода (по умолчанию stdout). */
    bool running;                   /**< Признак продолжения работы REPL. */
    bool source_exhausted;          /**< Источник вернул EOF. */
} GrpApplication;

/**
 * Создать приложение: источник измерений и ядро мониторинга.
 * Приложение владеет source и engine, но не владеет шиной событий.
 */
GrpApplication *grp_app_create(const GrpConfig *config,
                               GrpSourceKind kind,
                               const char *source_path,
                               GrpSimProfile profile,
                               GrpEventBus *bus,
                               char *err, size_t errsz);

/** Уничтожить приложение. */
void grp_app_destroy(GrpApplication *app);

/**
 * Прочитать и обработать заданное число измерений.
 * @param app приложение с источником и ядром мониторинга.
 * @param requested желаемое число измерений.
 * @param processed фактически обработанное число измерений (может быть NULL).
 * @param reached_eof установить в true, если источник закончился (может быть NULL).
 * @param err буфер сообщения об ошибке.
 * @param errsz размер буфера ошибки.
 * @return false при ошибке источника или обработки.
 */
bool grp_app_read(GrpApplication *app, uint32_t requested,
                  uint32_t *processed, bool *reached_eof,
                  char *err, size_t errsz);

/** Напечатать текущее состояние ГРП. */
void grp_app_print_status(const GrpApplication *app, FILE *output);

/** Напечатать статистику текущего интервала. */
void grp_app_print_statistics(const GrpApplication *app, FILE *output);

/** Напечатать последние события (max_events == 0 — все). */
void grp_app_print_events(const GrpApplication *app, size_t max_events, FILE *output);

#ifdef __cplusplus
}
#endif

#endif /* GRP_APP_H */
`````

## include/grp/classifier.h

`````c
/**
 * @file classifier.h
 * @brief Контроль порогов и классификация состояния ГРП.
 */
#ifndef GRP_CLASSIFIER_H
#define GRP_CLASSIFIER_H

#include "grp/config.h"
#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Результат классификации одного измерения. */
typedef struct GrpEvaluation {
    GrpStatus overall;                              /**< Итоговое состояние (максимум по датчикам). */
    GrpStatus sensor[GRP_SENSOR_COUNT];             /**< Состояние каждого датчика/оборудования. */
    double outlet_deviation_pct;                    /**< Отклонение выхода от уставки, %. */
    bool gas_supply_available;                      /**< Признак наличия газоснабжения. */
} GrpEvaluation;

/**
 * Классифицировать измерение по порогам конфигурации.
 *
 * Правила:
 *  - входное давление: предупреждение при значении ниже нижней или выше верхней границы;
 *  - выходное давление: предупреждение при |отклонение| >= outlet_warn_pct,
 *    авария при |отклонение| >= outlet_alarm_pct;
 *  - загазованность: предупреждение > contamination_warn_pct,
 *    авария > contamination_alarm_pct;
 *  - фильтр: предупреждение при перепаде >= filter_warn_kpa;
 *  - резервная линия — норма, отказ регулятора — авария;
 *  - срабатывание предохранительного клапана — авария;
 *  - расход и температура проверяются только при включённых границах.
 */
GrpStatus grp_classify_reading(const GrpConfig *config, const GrpReading *reading,
                               GrpEvaluation *evaluation);

/** Строковое описание значения датчика с единицей измерения. */
void grp_format_sensor_value(const GrpConfig *config, const GrpReading *reading,
                             GrpSensorId sensor, char *buffer, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* GRP_CLASSIFIER_H */
`````

## include/grp/commands.h

`````c
/**
 * @file commands.h
 * @brief Команды консольного интерфейса (паттерн Command).
 */
#ifndef GRP_COMMANDS_H
#define GRP_COMMANDS_H

#include "grp/app.h"

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Результат выполнения команды. */
typedef enum GrpCommandStatus {
    GRP_COMMAND_OK = 0,
    GRP_COMMAND_ERROR = 1,
    GRP_COMMAND_QUIT = 2
} GrpCommandStatus;

/** Реестр команд. */
typedef struct GrpCommandRegistry GrpCommandRegistry;

/** Создать реестр и зарегистрировать встроенные команды. */
GrpCommandRegistry *grp_command_registry_create(void);

/** Уничтожить реестр. */
void grp_command_registry_destroy(GrpCommandRegistry *registry);

/**
 * Разобрать и выполнить строку команды.
 * Поддерживаются одинарные и двойные кавычки для аргументов с пробелами.
 */
GrpCommandStatus grp_command_registry_execute(GrpCommandRegistry *registry,
                                              GrpApplication *app,
                                              const char *line,
                                              char *err, size_t errsz);

/** Напечатать справку по командам. */
void grp_command_registry_print_help(const GrpCommandRegistry *registry, FILE *output);

/** Число зарегистрированных команд. */
size_t grp_command_registry_count(const GrpCommandRegistry *registry);

#ifdef __cplusplus
}
#endif

#endif /* GRP_COMMANDS_H */
`````

## include/grp/config.h

`````c
/**
 * @file config.h
 * @brief Конфигурация набора датчиков, порогов, единиц измерения и имитации.
 */
#ifndef GRP_CONFIG_H
#define GRP_CONFIG_H

#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Конфигурация приложения. */
typedef struct GrpConfig {
    double setpoint_out_mpa;          /**< Уставка давления на выходе, МПа. */

    double inlet_warn_low_mpa;        /**< Нижняя граница предупреждения по входу. */
    double inlet_warn_high_mpa;       /**< Верхняя граница предупреждения по входу. */
    double outlet_warn_pct;           /**< Предупреждение по выходу, % от уставки. */
    double outlet_alarm_pct;          /**< Авария по выходу, % от уставки. */
    double contamination_warn_pct;    /**< Предупреждение по загазованности. */
    double contamination_alarm_pct;   /**< Авария по загазованности. */
    double filter_warn_kpa;           /**< Предупреждение по засорению фильтра. */

    bool flow_warn_enabled;           /**< Включены ли границы предупреждения по расходу. */
    double flow_warn_low_m3h;         /**< Нижняя граница расхода. */
    double flow_warn_high_m3h;        /**< Верхняя граница расхода. */

    bool temperature_warn_enabled;    /**< Включены ли границы предупреждения по температуре. */
    double temperature_warn_low_c;    /**< Нижняя граница температуры. */
    double temperature_warn_high_c;   /**< Верхняя граница температуры. */

    uint32_t seed;                    /**< Зерно генератора псевдослучайных чисел. */
    double interval_s;                /**< Шаг времени имитации, с. */
    uint32_t default_cycles;          /**< Число циклов по умолчанию для команды read. */
    GrpSimProfile default_profile;    /**< Профиль имитации по умолчанию. */
    size_t history_limit;             /**< Максимальное число хранимых событий. */

    char unit_pressure[GRP_UNIT_SIZE];       /**< Единица давления. */
    char unit_flow[GRP_UNIT_SIZE];           /**< Единица расхода. */
    char unit_temperature[GRP_UNIT_SIZE];    /**< Единица температуры. */
    char unit_contamination[GRP_UNIT_SIZE];  /**< Единица загазованности. */
    char unit_filter_dp[GRP_UNIT_SIZE];      /**< Единица перепада давления. */
} GrpConfig;

/** Заполнить конфигурацию значениями по умолчанию. */
void grp_config_init_defaults(GrpConfig *config);

/**
 * Применить один параметр по ключу.
 * @return true при успехе; иначе false и текст ошибки в err.
 */
bool grp_config_apply_value(GrpConfig *config, const char *key, const char *value,
                            char *err, size_t errsz);

/** Проверить корректность конфигурации. */
bool grp_config_validate(const GrpConfig *config, char *err, size_t errsz);

/**
 * Загрузить конфигурацию из INI-подобного файла.
 * Поддерживаются секции [grp], [thresholds], [simulation], [units],
 * комментарии, начинающиеся с '#' или ';'.
 */
bool grp_config_load(const char *path, GrpConfig *config, char *err, size_t errsz);

#ifdef __cplusplus
}
#endif

#endif /* GRP_CONFIG_H */
`````

## include/grp/engine.h

`````c
/**
 * @file engine.h
 * @brief Ядро мониторинга: классификация, события, статистика.
 */
#ifndef GRP_ENGINE_H
#define GRP_ENGINE_H

#include "grp/classifier.h"
#include "grp/config.h"
#include "grp/event.h"
#include "grp/stats.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Непрозрачный тип ядра мониторинга. */
typedef struct GrpEngine GrpEngine;

/**
 * Создать ядро мониторинга.
 * @param config конфигурация (копируется внутрь).
 * @param bus шина событий (не освобождается ядром, может быть NULL).
 * @param err буфер сообщения об ошибке.
 * @param errsz размер буфера ошибки.
 * @return указатель на ядро или NULL при ошибке.
 */
GrpEngine *grp_engine_create(const GrpConfig *config, GrpEventBus *bus,
                             char *err, size_t errsz);

/** Уничтожить ядро. */
void grp_engine_destroy(GrpEngine *engine);

/**
 * Обработать одно измерение.
 * Классифицирует параметры, формирует события, обновляет статистику.
 * @return false при некорректных данных или нехватке памяти.
 */
bool grp_engine_process(GrpEngine *engine, const GrpReading *reading,
                        char *err, size_t errsz);

/**
 * Начать новый интервал учёта: обнулить статистику, счётчики и историю событий.
 * Текущее состояние и последнее измерение сохраняются для корректного
 * обнаружения переходов.
 */
void grp_engine_reset_interval(GrpEngine *engine);

const GrpConfig *grp_engine_config(const GrpEngine *engine);
GrpStatus grp_engine_state(const GrpEngine *engine);
bool grp_engine_has_reading(const GrpEngine *engine);
const GrpReading *grp_engine_last_reading(const GrpEngine *engine);
const GrpEvaluation *grp_engine_last_evaluation(const GrpEngine *engine);
const GrpStatistics *grp_engine_statistics(const GrpEngine *engine);

uint64_t grp_engine_line_switch_count(const GrpEngine *engine);
uint64_t grp_engine_gas_supply_interruptions(const GrpEngine *engine);
uint64_t grp_engine_state_sample_count(const GrpEngine *engine, GrpStatus status);

/** История событий текущего интервала (в хронологическом порядке). */
const GrpEvent *grp_engine_events(const GrpEngine *engine, size_t *count);
uint64_t grp_engine_events_dropped(const GrpEngine *engine);

#ifdef __cplusplus
}
#endif

#endif /* GRP_ENGINE_H */
`````

## include/grp/event.h

`````c
/**
 * @file event.h
 * @brief События, шина событий и интерфейс наблюдателей (паттерн Observer).
 */
#ifndef GRP_EVENT_H
#define GRP_EVENT_H

#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Тип события журнала. */
typedef enum GrpEventType {
    GRP_EVENT_READING = 0,          /**< Зафиксировано измерение. */
    GRP_EVENT_PARAM_CHANGE,         /**< Изменился уровень состояния датчика. */
    GRP_EVENT_STATE_CHANGE,         /**< Изменилось итоговое состояние ГРП. */
    GRP_EVENT_LINE_SWITCH,          /**< Переключение рабочей/резервной линии. */
    GRP_EVENT_REGULATOR_FAILURE,    /**< Отказ регулятора. */
    GRP_EVENT_SAFETY_VALVE,         /**< Срабатывание предохранительного клапана. */
    GRP_EVENT_GAS_SUPPLY_LOST,      /**< Потеря газоснабжения. */
    GRP_EVENT_GAS_SUPPLY_RESTORED,  /**< Восстановление газоснабжения. */
    GRP_EVENT_COMMAND,              /**< Команда пользователя. */
    GRP_EVENT_SYSTEM                /**< Системное сообщение. */
} GrpEventType;

/** Событие, публикуемое подписчикам. */
typedef struct GrpEvent {
    uint64_t id;                         /**< Порядковый номер события. */
    double timestamp_s;                  /**< Время события, с. */
    GrpEventType type;                   /**< Тип события. */
    GrpStatus severity;                  /**< Уровень события. */
    char message[GRP_MESSAGE_SIZE];      /**< Текстовое описание. */
} GrpEvent;

struct GrpObserver;

/** Указатели операций наблюдателя. */
typedef struct GrpObserverOps {
    void (*on_event)(struct GrpObserver *observer, const GrpEvent *event);
    void (*destroy)(struct GrpObserver *observer);
} GrpObserverOps;

/** Базовый тип наблюдателя. */
typedef struct GrpObserver {
    const GrpObserverOps *ops; /**< Операции наблюдателя. */
    void *impl;                /**< Состояние наблюдателя. */
} GrpObserver;

/** Шина событий (Subject в паттерне Observer). */
typedef struct GrpEventBus {
    GrpObserver **observers; /**< Массив подписчиков. */
    size_t count;            /**< Число подписчиков. */
    size_t capacity;         /**< Ёмкость массива. */
} GrpEventBus;

/** Создать шину событий. */
GrpEventBus *grp_event_bus_create(void);
/** Уничтожить шину и всех её подписчиков. */
void grp_event_bus_destroy(GrpEventBus *bus);

/**
 * Подписать наблюдателя. Шина забирает владение объектом observer.
 * @return false при нехватке памяти (observer не освобождается).
 */
bool grp_event_bus_subscribe(GrpEventBus *bus, GrpObserver *observer);

/** Опубликовать событие всем подписчикам. */
void grp_event_bus_publish(GrpEventBus *bus, const GrpEvent *event);

/** Текущее число подписчиков. */
size_t grp_event_bus_subscriber_count(const GrpEventBus *bus);

/** Машинный код типа события. */
const char *grp_event_type_code(GrpEventType type);
/** Русское наименование типа события. */
const char *grp_event_type_name(GrpEventType type);

#ifdef __cplusplus
}
#endif

#endif /* GRP_EVENT_H */
`````

## include/grp/observer.h

`````c
/**
 * @file observer.h
 * @brief Готовые наблюдатели: консоль и текстовый журнал.
 */
#ifndef GRP_OBSERVER_H
#define GRP_OBSERVER_H

#include "grp/event.h"

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Создать наблюдателя, выводящего события в поток.
 * @param stream поток вывода (не освобождается наблюдателем).
 * @param print_readings выводить ли каждое измерение (false — только события).
 */
GrpObserver *grp_console_observer_create(FILE *stream, bool print_readings);

/**
 * Создать наблюдателя, записывающего события в текстовый файл.
 * Файл открывается на перезапись в кодировке UTF-8.
 */
GrpObserver *grp_file_observer_create(const char *path, char *err, size_t errsz);

#ifdef __cplusplus
}
#endif

#endif /* GRP_OBSERVER_H */
`````

## include/grp/report.h

`````c
/**
 * @file report.h
 * @brief Формирование текстового отчёта о работе ГРП.
 */
#ifndef GRP_REPORT_H
#define GRP_REPORT_H

#include "grp/engine.h"

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Записать отчёт в открытый текстовый поток. */
bool grp_report_write(const GrpEngine *engine, FILE *output, char *err, size_t errsz);

/** Сформировать отчёт и сохранить его в файл (UTF-8). */
bool grp_report_save(const GrpEngine *engine, const char *path, char *err, size_t errsz);

#ifdef __cplusplus
}
#endif

#endif /* GRP_REPORT_H */
`````

## include/grp/source.h

`````c
/**
 * @file source.h
 * @brief Интерфейс источников измерений, фабрика и реализации.
 *
 * Интерфейс GrpReadingSource играет роль Target в паттерне Adapter:
 * CSV-журнал и генератор псевдослучайных измерений приводятся к единому
 * представлению. Генератор использует паттерны Strategy (профили имитации)
 * и Factory Method (создание источника и выбор стратегии).
 */
#ifndef GRP_SOURCE_H
#define GRP_SOURCE_H

#include "grp/config.h"
#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Вид источника измерений. */
typedef enum GrpSourceKind {
    GRP_SOURCE_SIMULATION = 0,
    GRP_SOURCE_FILE = 1
} GrpSourceKind;

/** Результат получения очередного измерения. */
typedef enum GrpSourceResult {
    GRP_SOURCE_OK = 0,     /**< Измерение получено. */
    GRP_SOURCE_EOF = 1,    /**< Данные закончились (для файла). */
    GRP_SOURCE_ERROR = 2   /**< Ошибка чтения/разбора. */
} GrpSourceResult;

struct GrpReadingSource;
typedef struct GrpReadingSource GrpReadingSource;

/** Указатели операций источника (интерфейс в стиле C). */
typedef struct GrpReadingSourceOps {
    const char *name;
    GrpSourceResult (*next)(GrpReadingSource *source, GrpReading *out,
                            char *err, size_t errsz);
    void (*destroy)(GrpReadingSource *source);
} GrpReadingSourceOps;

/** Экземпляр источника измерений. */
struct GrpReadingSource {
    const GrpReadingSourceOps *ops; /**< Таблица операций. */
    void *impl;                     /**< Конкретная реализация. */
};

/** Создать генератор имитации с заданным профилем. */
GrpReadingSource *grp_source_create_simulation(const GrpConfig *config,
                                               GrpSimProfile profile,
                                               char *err, size_t errsz);

/** Создать адаптер CSV-журнала. */
GrpReadingSource *grp_source_create_file(const char *path, char *err, size_t errsz);

/** Фабрика источников по виду (Factory Method). */
GrpReadingSource *grp_source_factory_create(GrpSourceKind kind,
                                            const GrpConfig *config,
                                            GrpSimProfile profile,
                                            const char *path,
                                            char *err, size_t errsz);

/** Получить следующее измерение. */
GrpSourceResult grp_source_next(GrpReadingSource *source, GrpReading *out,
                                char *err, size_t errsz);

/** Освободить источник. */
void grp_source_destroy(GrpReadingSource *source);

/** Имя конкретного источника. */
const char *grp_source_name(const GrpReadingSource *source);

/** Имя вида источника. */
const char *grp_source_kind_name(GrpSourceKind kind);

#ifdef __cplusplus
}
#endif

#endif /* GRP_SOURCE_H */
`````

## include/grp/stats.h

`````c
/**
 * @file stats.h
 * @brief Производные показатели измерений за интервал.
 */
#ifndef GRP_STATS_H
#define GRP_STATS_H

#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Статистика одного числового ряда. */
typedef struct GrpSeriesStats {
    uint64_t count; /**< Число наблюдений. */
    double minimum; /**< Минимум. */
    double maximum; /**< Максимум. */
    double sum;     /**< Сумма для расчёта среднего. */
} GrpSeriesStats;

/** Агрегированные показатели интервала. */
typedef struct GrpStatistics {
    uint64_t sample_count;          /**< Число измерений. */
    double first_timestamp_s;       /**< Время первого измерения. */
    double last_timestamp_s;        /**< Время последнего измерения. */
    double total_volume_m3;         /**< Интегральный расход газа, м3. */
    GrpSeriesStats inlet_pressure;  /**< Входное давление. */
    GrpSeriesStats outlet_pressure; /**< Выходное давление. */
    GrpSeriesStats flow;            /**< Расход. */
    GrpSeriesStats temperature;     /**< Температура. */
    GrpSeriesStats contamination;   /**< Загазованность. */
    GrpSeriesStats filter_dp;       /**< Перепад на фильтре. */
} GrpStatistics;

/** Обнулить статистику. */
void grp_stats_reset(GrpStatistics *stats);

/**
 * Добавить измерение.
 * @param stats накопленная статистика интервала.
 * @param reading очередное измерение.
 * @param previous предыдущее измерение или NULL.
 * @param has_previous признак наличия предыдущего измерения.
 *
 * Интегральный расход вычисляется методом трапеций:
 * deltaV = (Q_prev + Q_curr) / 2 * dt / 3600.
 * Отрицательные и нулевые интервалы времени не интегрируются.
 */
void grp_stats_add(GrpStatistics *stats, const GrpReading *reading,
                   const GrpReading *previous, bool has_previous);

/** Среднее значение ряда (0 при отсутствии данных). */
double grp_series_average(const GrpSeriesStats *series);

/** Длительность интервала, с (0 при отсутствии данных). */
double grp_stats_duration_seconds(const GrpStatistics *stats);

#ifdef __cplusplus
}
#endif

#endif /* GRP_STATS_H */
`````

## include/grp/types.h

`````c
/**
 * @file types.h
 * @brief Базовые типы предметной области газорегуляторного пункта (ГРП).
 */
#ifndef GRP_TYPES_H
#define GRP_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Размер буфера сообщения об ошибке. */
#define GRP_ERROR_SIZE 256U
/** Размер текста события. */
#define GRP_MESSAGE_SIZE 512U
/** Размер строки единицы измерения. */
#define GRP_UNIT_SIZE 24U

/** Уровень состояния: норма, предупреждение, авария. */
typedef enum GrpStatus {
    GRP_STATUS_NORMAL = 0,
    GRP_STATUS_WARNING = 1,
    GRP_STATUS_ALARM = 2
} GrpStatus;

/** Состояние регулятора давления. */
typedef enum GrpRegulatorState {
    GRP_REGULATOR_WORKING = 0,
    GRP_REGULATOR_RESERVE = 1,
    GRP_REGULATOR_FAILED = 2
} GrpRegulatorState;

/** Профиль имитации измерений (паттерн Strategy). */
typedef enum GrpSimProfile {
    GRP_PROFILE_NORMAL = 0,
    GRP_PROFILE_WARNING = 1,
    GRP_PROFILE_EMERGENCY = 2,
    GRP_PROFILE_MIXED = 3
} GrpSimProfile;

/** Одно измерение всех контролируемых параметров ГРП. */
typedef struct GrpReading {
    double timestamp_s;          /**< Момент времени, с. */
    double pressure_in_mpa;      /**< Давление на входе, МПа. */
    double pressure_out_mpa;     /**< Давление на выходе, МПа. */
    double flow_m3h;             /**< Расход газа, м3/ч. */
    double temperature_c;        /**< Температура газа, °C. */
    double contamination_pct;    /**< Загазованность, % НКПР. */
    double filter_dp_kpa;        /**< Перепад давления на фильтре, кПа. */
    GrpRegulatorState regulator;  /**< Состояние регулятора. */
    bool safety_valve_tripped;   /**< Сработал ли предохранительный клапан. */
} GrpReading;

/** Идентификаторы контролируемых датчиков и оборудования. */
typedef enum GrpSensorId {
    GRP_SENSOR_PRESSURE_IN = 0,
    GRP_SENSOR_PRESSURE_OUT,
    GRP_SENSOR_FLOW,
    GRP_SENSOR_TEMPERATURE,
    GRP_SENSOR_CONTAMINATION,
    GRP_SENSOR_FILTER_DP,
    GRP_SENSOR_REGULATOR,
    GRP_SENSOR_SAFETY_VALVE,
    GRP_SENSOR_COUNT
} GrpSensorId;

/** Русское наименование уровня состояния. */
const char *grp_status_name(GrpStatus status);
/** Машинный код уровня состояния для журнала и отчёта. */
const char *grp_status_code(GrpStatus status);

/** Русское наименование состояния регулятора. */
const char *grp_regulator_name(GrpRegulatorState state);
/** Машинный код состояния регулятора. */
const char *grp_regulator_code(GrpRegulatorState state);
/** Разбор кода/наименования регулятора. */
bool grp_regulator_parse(const char *text, GrpRegulatorState *out);

/** Наименование контролируемого параметра. */
const char *grp_sensor_name(GrpSensorId sensor);

/** Машинное имя профиля имитации. */
const char *grp_profile_name(GrpSimProfile profile);
/** Разбор машинного имени профиля имитации. */
bool grp_profile_parse(const char *text, GrpSimProfile *out);

#ifdef __cplusplus
}
#endif

#endif /* GRP_TYPES_H */
`````

## include/grp/util.h

`````c
/**
 * @file util.h
 * @brief Вспомогательные функции разбора и диагностики.
 */
#ifndef GRP_UTIL_H
#define GRP_UTIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Записать сообщение об ошибке в буфер (безопасно для NULL и errsz == 0). */
void grp_set_error(char *err, size_t errsz, const char *format, ...);

/** Удалить пробельные символы в начале и конце строки. Возвращает text. */
char *grp_trim(char *text);

/** Строгий разбор числа с плавающей точкой (вся строка должна быть числом). */
bool grp_parse_double(const char *text, double *out);

/** Строгий разбор беззнакового 32-битного целого. */
bool grp_parse_u32(const char *text, uint32_t *out);

/** Строгий разбор беззнакового размера (size_t). */
bool grp_parse_size(const char *text, size_t *out);

/** Разбор логического значения: true/false, 1/0, yes/no, on/off, да/нет. */
bool grp_parse_bool(const char *text, bool *out);

/** Регистронезависимое сравнение ASCII-строк. */
bool grp_str_ieq(const char *left, const char *right);

#ifdef __cplusplus
}
#endif

#endif /* GRP_UTIL_H */
`````

## src/app.c

`````c
/**
 * @file app.c
 * @brief Реализация контекста приложения.
 */
#include "grp/app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/report.h"
#include "grp/util.h"

GrpApplication *grp_app_create(const GrpConfig *config,
                               GrpSourceKind kind,
                               const char *source_path,
                               GrpSimProfile profile,
                               GrpEventBus *bus,
                               char *err, size_t errsz)
{
    GrpApplication *app;
    GrpReadingSource *source;
    GrpEngine *engine;

    if (config == NULL) {
        grp_set_error(err, errsz, "Не задана конфигурация приложения");
        return NULL;
    }
    if (!grp_config_validate(config, err, errsz)) {
        return NULL;
    }

    source = grp_source_factory_create(kind, config, profile, source_path, err, errsz);
    if (source == NULL) {
        return NULL;
    }

    engine = grp_engine_create(config, bus, err, errsz);
    if (engine == NULL) {
        grp_source_destroy(source);
        return NULL;
    }

    app = (GrpApplication *)calloc(1U, sizeof(*app));
    if (app == NULL) {
        grp_engine_destroy(engine);
        grp_source_destroy(source);
        grp_set_error(err, errsz, "Недостаточно памяти для приложения");
        return NULL;
    }

    app->engine = engine;
    app->source = source;
    app->out = stdout;
    app->running = true;
    app->source_exhausted = false;
    return app;
}

void grp_app_destroy(GrpApplication *app)
{
    if (app == NULL) {
        return;
    }
    grp_engine_destroy(app->engine);
    grp_source_destroy(app->source);
    free(app);
}

bool grp_app_read(GrpApplication *app, uint32_t requested,
                  uint32_t *processed, bool *reached_eof,
                  char *err, size_t errsz)
{
    uint32_t done = 0U;
    uint32_t index;

    if (processed != NULL) {
        *processed = 0U;
    }
    if (reached_eof != NULL) {
        *reached_eof = false;
    }
    if (app == NULL || app->engine == NULL || app->source == NULL) {
        grp_set_error(err, errsz, "Приложение не инициализировано");
        return false;
    }
    if (requested == 0U) {
        return true;
    }

    for (index = 0U; index < requested; ++index) {
        GrpReading reading;
        GrpSourceResult result;
        char source_error[GRP_ERROR_SIZE];

        source_error[0] = '\0';
        result = grp_source_next(app->source, &reading, source_error, sizeof(source_error));
        if (result == GRP_SOURCE_EOF) {
            app->source_exhausted = true;
            if (reached_eof != NULL) {
                *reached_eof = true;
            }
            break;
        }
        if (result != GRP_SOURCE_OK) {
            grp_set_error(err, errsz, "Ошибка источника: %s",
                          source_error[0] != '\0' ? source_error : "неизвестная ошибка");
            if (processed != NULL) {
                *processed = done;
            }
            return false;
        }
        if (!grp_engine_process(app->engine, &reading, err, errsz)) {
            if (processed != NULL) {
                *processed = done;
            }
            return false;
        }
        ++done;
    }

    if (processed != NULL) {
        *processed = done;
    }
    return true;
}

void grp_app_print_status(const GrpApplication *app, FILE *output)
{
    const GrpReading *reading;
    const GrpEvaluation *evaluation;
    const GrpStatistics *statistics;
    int sensor;

    if (app == NULL || app->engine == NULL || output == NULL) {
        return;
    }

    statistics = grp_engine_statistics(app->engine);
    (void)fprintf(output, "Состояние ГРП: %s\n", grp_status_name(grp_engine_state(app->engine)));
    if (!grp_engine_has_reading(app->engine)) {
        (void)fprintf(output, "Измерений пока нет (прочитано: 0).\n");
        return;
    }

    reading = grp_engine_last_reading(app->engine);
    evaluation = grp_engine_last_evaluation(app->engine);
    (void)fprintf(output, "Последнее измерение: t=%.3f с; Pвх=%.3f %s; Pвых=%.3f %s "
                          "(отклонение %+.1f %%); расход=%.1f %s; T=%.1f %s; "
                          "загазованность=%.2f %s; dPфильтра=%.3f %s\n",
                  reading->timestamp_s, reading->pressure_in_mpa,
                  grp_engine_config(app->engine)->unit_pressure,
                  reading->pressure_out_mpa, grp_engine_config(app->engine)->unit_pressure,
                  evaluation->outlet_deviation_pct, reading->flow_m3h,
                  grp_engine_config(app->engine)->unit_flow,
                  reading->temperature_c, grp_engine_config(app->engine)->unit_temperature,
                  reading->contamination_pct,
                  grp_engine_config(app->engine)->unit_contamination,
                  reading->filter_dp_kpa, grp_engine_config(app->engine)->unit_filter_dp);
    (void)fprintf(output, "Регулятор: %s; предохранительный клапан: %s; газоснабжение: %s\n",
                  grp_regulator_name(reading->regulator),
                  reading->safety_valve_tripped ? "сработал" : "норма",
                  evaluation->gas_supply_available ? "подаётся" : "прервано");
    (void)fprintf(output, "Измерений: %llu; переключений линий: %llu; прерываний газоснабжения: %llu\n",
                  (unsigned long long)statistics->sample_count,
                  (unsigned long long)grp_engine_line_switch_count(app->engine),
                  (unsigned long long)grp_engine_gas_supply_interruptions(app->engine));

    for (sensor = 0; sensor < (int)GRP_SENSOR_COUNT; ++sensor) {
        GrpStatus status = evaluation->sensor[sensor];
        char value[128];

        if (status == GRP_STATUS_NORMAL) {
            continue;
        }
        grp_format_sensor_value(grp_engine_config(app->engine), reading,
                                (GrpSensorId)sensor, value, sizeof(value));
        (void)fprintf(output, "  ! %s: %s (%s)\n",
                      grp_sensor_name((GrpSensorId)sensor),
                      grp_status_name(status), value);
    }
}

static void print_stats_row(FILE *output, const GrpConfig *config,
                            const char *name, const GrpSeriesStats *series,
                            int precision, const char *unit)
{
    if (series->count == 0U) {
        (void)fprintf(output, "%-30s %12s %12s %12s  %s\n", name, "-", "-", "-", unit);
    } else {
        (void)fprintf(output, "%-30s %12.*f %12.*f %12.*f  %s\n",
                      name, precision, grp_series_average(series),
                      precision, series->minimum, precision, series->maximum, unit);
    }
    (void)config;
}

void grp_app_print_statistics(const GrpApplication *app, FILE *output)
{
    const GrpStatistics *stats;
    const GrpConfig *config;

    if (app == NULL || app->engine == NULL || output == NULL) {
        return;
    }

    stats = grp_engine_statistics(app->engine);
    config = grp_engine_config(app->engine);

    (void)fprintf(output, "Интервал: измерений=%llu, длительность=%.3f с\n",
                  (unsigned long long)stats->sample_count, grp_stats_duration_seconds(stats));
    (void)fprintf(output, "Суммарный расход газа: %.3f м3\n", stats->total_volume_m3);
    (void)fprintf(output, "Переключений линий: %llu; прерываний газоснабжения: %llu\n",
                  (unsigned long long)grp_engine_line_switch_count(app->engine),
                  (unsigned long long)grp_engine_gas_supply_interruptions(app->engine));
    (void)fprintf(output, "Состояния: НОРМА=%llu, ПРЕДУПРЕЖДЕНИЕ=%llu, АВАРИЯ=%llu\n",
                  (unsigned long long)grp_engine_state_sample_count(app->engine, GRP_STATUS_NORMAL),
                  (unsigned long long)grp_engine_state_sample_count(app->engine, GRP_STATUS_WARNING),
                  (unsigned long long)grp_engine_state_sample_count(app->engine, GRP_STATUS_ALARM));
    (void)fprintf(output, "%-30s %12s %12s %12s  %s\n",
                  "Параметр", "Среднее", "Минимум", "Максимум", "Ед. изм.");
    print_stats_row(output, config, "Давление на входе", &stats->inlet_pressure,
                    3, config->unit_pressure);
    print_stats_row(output, config, "Давление на выходе", &stats->outlet_pressure,
                    3, config->unit_pressure);
    print_stats_row(output, config, "Расход газа", &stats->flow, 1, config->unit_flow);
    print_stats_row(output, config, "Температура газа", &stats->temperature,
                    1, config->unit_temperature);
    print_stats_row(output, config, "Загазованность", &stats->contamination,
                    2, config->unit_contamination);
    print_stats_row(output, config, "Перепад на фильтре", &stats->filter_dp,
                    3, config->unit_filter_dp);
}

void grp_app_print_events(const GrpApplication *app, size_t max_events, FILE *output)
{
    const GrpEvent *events;
    size_t event_count = 0U;
    size_t start;
    size_t index;

    if (app == NULL || app->engine == NULL || output == NULL) {
        return;
    }

    events = grp_engine_events(app->engine, &event_count);
    if (event_count == 0U) {
        (void)fprintf(output, "Событий нет.\n");
        return;
    }

    start = 0U;
    if (max_events > 0U && max_events < event_count) {
        start = event_count - max_events;
        (void)fprintf(output, "Показаны последние %lu событий из %lu.\n",
                      (unsigned long)max_events, (unsigned long)event_count);
    }
    for (index = start; index < event_count; ++index) {
        (void)fprintf(output, "[%06llu] t=%.3f  %-18s  %-14s  %s\n",
                      (unsigned long long)events[index].id, events[index].timestamp_s,
                      grp_event_type_code(events[index].type),
                      grp_status_code(events[index].severity),
                      events[index].message);
    }
}
`````

## src/classifier.c

`````c
/**
 * @file classifier.c
 * @brief Реализация контроля порогов.
 */
#include "grp/classifier.h"

#include <math.h>
#include <stdio.h>

static GrpStatus max_status(GrpStatus left, GrpStatus right)
{
    return left >= right ? left : right;
}

GrpStatus grp_classify_reading(const GrpConfig *config, const GrpReading *reading,
                               GrpEvaluation *evaluation)
{
    GrpStatus overall = GRP_STATUS_NORMAL;
    GrpSensorId sensor;
    double deviation;

    if (evaluation != NULL) {
        evaluation->overall = GRP_STATUS_NORMAL;
        for (sensor = (GrpSensorId)0; sensor < GRP_SENSOR_COUNT; ++sensor) {
            evaluation->sensor[sensor] = GRP_STATUS_NORMAL;
        }
        evaluation->outlet_deviation_pct = 0.0;
        evaluation->gas_supply_available = true;
    }

    if (config == NULL || reading == NULL || evaluation == NULL) {
        return GRP_STATUS_ALARM;
    }

    deviation = fabs(reading->pressure_out_mpa - config->setpoint_out_mpa) /
                config->setpoint_out_mpa * 100.0;
    evaluation->outlet_deviation_pct = deviation;

    if (reading->pressure_in_mpa < config->inlet_warn_low_mpa ||
        reading->pressure_in_mpa > config->inlet_warn_high_mpa) {
        evaluation->sensor[GRP_SENSOR_PRESSURE_IN] = GRP_STATUS_WARNING;
    }

    if (deviation >= config->outlet_alarm_pct) {
        evaluation->sensor[GRP_SENSOR_PRESSURE_OUT] = GRP_STATUS_ALARM;
    } else if (deviation >= config->outlet_warn_pct) {
        evaluation->sensor[GRP_SENSOR_PRESSURE_OUT] = GRP_STATUS_WARNING;
    }

    if (config->flow_warn_enabled) {
        if (reading->flow_m3h < config->flow_warn_low_m3h ||
            reading->flow_m3h > config->flow_warn_high_m3h) {
            evaluation->sensor[GRP_SENSOR_FLOW] = GRP_STATUS_WARNING;
        }
    }

    if (config->temperature_warn_enabled) {
        if (reading->temperature_c < config->temperature_warn_low_c ||
            reading->temperature_c > config->temperature_warn_high_c) {
            evaluation->sensor[GRP_SENSOR_TEMPERATURE] = GRP_STATUS_WARNING;
        }
    }

    if (reading->contamination_pct > config->contamination_alarm_pct) {
        evaluation->sensor[GRP_SENSOR_CONTAMINATION] = GRP_STATUS_ALARM;
    } else if (reading->contamination_pct > config->contamination_warn_pct) {
        evaluation->sensor[GRP_SENSOR_CONTAMINATION] = GRP_STATUS_WARNING;
    }

    if (reading->filter_dp_kpa >= config->filter_warn_kpa) {
        evaluation->sensor[GRP_SENSOR_FILTER_DP] = GRP_STATUS_WARNING;
    }

    if (reading->regulator == GRP_REGULATOR_FAILED) {
        evaluation->sensor[GRP_SENSOR_REGULATOR] = GRP_STATUS_ALARM;
    }

    if (reading->safety_valve_tripped) {
        evaluation->sensor[GRP_SENSOR_SAFETY_VALVE] = GRP_STATUS_ALARM;
    }

    evaluation->gas_supply_available =
        !reading->safety_valve_tripped && reading->regulator != GRP_REGULATOR_FAILED;

    for (sensor = (GrpSensorId)0; sensor < GRP_SENSOR_COUNT; ++sensor) {
        overall = max_status(overall, evaluation->sensor[sensor]);
    }
    evaluation->overall = overall;
    return overall;
}

void grp_format_sensor_value(const GrpConfig *config, const GrpReading *reading,
                             GrpSensorId sensor, char *buffer, size_t size)
{
    if (buffer == NULL || size == 0U || config == NULL || reading == NULL) {
        return;
    }

    switch (sensor) {
    case GRP_SENSOR_PRESSURE_IN:
        (void)snprintf(buffer, size, "%.3f %s", reading->pressure_in_mpa, config->unit_pressure);
        break;
    case GRP_SENSOR_PRESSURE_OUT:
        (void)snprintf(buffer, size, "%.3f %s", reading->pressure_out_mpa, config->unit_pressure);
        break;
    case GRP_SENSOR_FLOW:
        (void)snprintf(buffer, size, "%.1f %s", reading->flow_m3h, config->unit_flow);
        break;
    case GRP_SENSOR_TEMPERATURE:
        (void)snprintf(buffer, size, "%.1f %s", reading->temperature_c, config->unit_temperature);
        break;
    case GRP_SENSOR_CONTAMINATION:
        (void)snprintf(buffer, size, "%.2f %s", reading->contamination_pct,
                       config->unit_contamination);
        break;
    case GRP_SENSOR_FILTER_DP:
        (void)snprintf(buffer, size, "%.3f %s", reading->filter_dp_kpa, config->unit_filter_dp);
        break;
    case GRP_SENSOR_REGULATOR:
        (void)snprintf(buffer, size, "%s", grp_regulator_name(reading->regulator));
        break;
    case GRP_SENSOR_SAFETY_VALVE:
        (void)snprintf(buffer, size, "%s", reading->safety_valve_tripped ? "сработал" : "норма");
        break;
    case GRP_SENSOR_COUNT:
    default:
        (void)snprintf(buffer, size, "н/д");
        break;
    }
}
`````

## src/commands.c

`````c
/**
 * @file commands.c
 * @brief Реализация команд и разбор строки ввода.
 */
#include "grp/commands.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/report.h"
#include "grp/util.h"

#define GRP_COMMAND_LINE_MAX 2048U
#define GRP_COMMAND_ARGS_MAX 16

typedef struct GrpCommand GrpCommand;

/** Операции команды (паттерн Command). */
typedef struct GrpCommandOps {
    const char *name;
    const char *usage;
    const char *description;
    GrpCommandStatus (*execute)(GrpApplication *app, int argc, char **argv,
                                char *err, size_t errsz);
} GrpCommandOps;

/** Объект команды. */
struct GrpCommand {
    const GrpCommandOps *ops;
};

/** Реестр команд. */
struct GrpCommandRegistry {
    GrpCommand **items;
    size_t count;
};

static void print_all_commands(FILE *output);

static GrpCommandStatus command_help(GrpApplication *app, int argc, char **argv,
                                     char *err, size_t errsz)
{
    (void)argv;
    if (argc != 1) {
        grp_set_error(err, errsz, "Использование: help");
        return GRP_COMMAND_ERROR;
    }
    if (app == NULL || app->out == NULL) {
        grp_set_error(err, errsz, "Поток вывода недоступен");
        return GRP_COMMAND_ERROR;
    }
    print_all_commands(app->out);
    return GRP_COMMAND_OK;
}

static GrpCommandStatus command_read(GrpApplication *app, int argc, char **argv,
                                     char *err, size_t errsz)
{
    uint32_t count;
    uint32_t processed = 0U;
    bool reached_eof = false;
    char local_error[GRP_ERROR_SIZE];

    if (app == NULL || app->engine == NULL || app->source == NULL) {
        grp_set_error(err, errsz, "Приложение не инициализировано");
        return GRP_COMMAND_ERROR;
    }
    if (argc > 2) {
        grp_set_error(err, errsz, "Использование: read [N]");
        return GRP_COMMAND_ERROR;
    }

    count = grp_engine_config(app->engine)->default_cycles;
    if (argc == 2) {
        if (!grp_parse_u32(argv[1], &count) || count == 0U || count > 100000000U) {
            grp_set_error(err, errsz, "Некорректное число измерений: '%s'", argv[1]);
            return GRP_COMMAND_ERROR;
        }
    }

    local_error[0] = '\0';
    if (!grp_app_read(app, count, &processed, &reached_eof,
                      local_error, sizeof(local_error))) {
        grp_set_error(err, errsz, "%s", local_error[0] != '\0' ? local_error : "Ошибка чтения");
        return GRP_COMMAND_ERROR;
    }

    (void)fprintf(app->out, "Прочитано измерений: %lu; состояние: %s\n",
                  (unsigned long)processed, grp_status_name(grp_engine_state(app->engine)));
    if (reached_eof) {
        (void)fprintf(app->out, "Источник данных исчерпан.\n");
    }
    return GRP_COMMAND_OK;
}

static GrpCommandStatus command_status(GrpApplication *app, int argc, char **argv,
                                       char *err, size_t errsz)
{
    (void)argv;
    if (argc != 1) {
        grp_set_error(err, errsz, "Использование: status");
        return GRP_COMMAND_ERROR;
    }
    grp_app_print_status(app, app->out);
    return GRP_COMMAND_OK;
}

static GrpCommandStatus command_stats(GrpApplication *app, int argc, char **argv,
                                      char *err, size_t errsz)
{
    (void)argv;
    if (argc != 1) {
        grp_set_error(err, errsz, "Использование: stats");
        return GRP_COMMAND_ERROR;
    }
    grp_app_print_statistics(app, app->out);
    return GRP_COMMAND_OK;
}

static GrpCommandStatus command_events(GrpApplication *app, int argc, char **argv,
                                       char *err, size_t errsz)
{
    size_t limit = 20U;

    if (argc > 2) {
        grp_set_error(err, errsz, "Использование: events [N]");
        return GRP_COMMAND_ERROR;
    }
    if (argc == 2) {
        if (!grp_parse_size(argv[1], &limit)) {
            grp_set_error(err, errsz, "Некорректное число событий: '%s'", argv[1]);
            return GRP_COMMAND_ERROR;
        }
    }
    grp_app_print_events(app, limit, app->out);
    return GRP_COMMAND_OK;
}

static GrpCommandStatus command_report(GrpApplication *app, int argc, char **argv,
                                       char *err, size_t errsz)
{
    if (argc > 2) {
        grp_set_error(err, errsz, "Использование: report [файл]");
        return GRP_COMMAND_ERROR;
    }
    if (argc == 2) {
        if (!grp_report_save(app->engine, argv[1], err, errsz)) {
            return GRP_COMMAND_ERROR;
        }
        (void)fprintf(app->out, "Отчёт сохранён: %s\n", argv[1]);
        return GRP_COMMAND_OK;
    }
    if (!grp_report_write(app->engine, app->out, err, errsz)) {
        return GRP_COMMAND_ERROR;
    }
    return GRP_COMMAND_OK;
}

static GrpCommandStatus command_reset(GrpApplication *app, int argc, char **argv,
                                      char *err, size_t errsz)
{
    (void)argv;
    if (argc != 1) {
        grp_set_error(err, errsz, "Использование: reset");
        return GRP_COMMAND_ERROR;
    }
    grp_engine_reset_interval(app->engine);
    (void)fprintf(app->out, "Интервал учёта сброшен: статистика, счётчики и история событий очищены.\n");
    return GRP_COMMAND_OK;
}

static GrpCommandStatus command_quit(GrpApplication *app, int argc, char **argv,
                                     char *err, size_t errsz)
{
    (void)argv;
    if (argc != 1) {
        grp_set_error(err, errsz, "Использование: quit");
        return GRP_COMMAND_ERROR;
    }
    if (app != NULL) {
        app->running = false;
    }
    return GRP_COMMAND_QUIT;
}

static const GrpCommandOps g_help_command = {
    "help", "help", "показать список команд", command_help
};
static const GrpCommandOps g_read_command = {
    "read", "read [N]", "прочитать N измерений (по умолчанию default_cycles)", command_read
};
static const GrpCommandOps g_status_command = {
    "status", "status", "показать текущее состояние и активные отклонения", command_status
};
static const GrpCommandOps g_stats_command = {
    "stats", "stats", "показать статистику и производственные показатели", command_stats
};
static const GrpCommandOps g_events_command = {
    "events", "events [N]", "показать последние N событий (по умолчанию 20)", command_events
};
static const GrpCommandOps g_report_command = {
    "report", "report [файл]", "сформировать отчёт в консоль или файл", command_report
};
static const GrpCommandOps g_reset_command = {
    "reset", "reset", "начать новый интервал учёта", command_reset
};
static const GrpCommandOps g_quit_command = {
    "quit", "quit", "выйти из программы", command_quit
};

static const GrpCommandOps *const g_command_table[] = {
    &g_help_command,
    &g_read_command,
    &g_status_command,
    &g_stats_command,
    &g_events_command,
    &g_report_command,
    &g_reset_command,
    &g_quit_command
};

static size_t command_table_size(void)
{
    return sizeof(g_command_table) / sizeof(g_command_table[0]);
}

static void print_all_commands(FILE *output)
{
    size_t index;

    if (output == NULL) {
        return;
    }
    (void)fprintf(output, "Доступные команды:\n");
    for (index = 0U; index < command_table_size(); ++index) {
        (void)fprintf(output, "  %-16s %s\n",
                      g_command_table[index]->usage, g_command_table[index]->description);
    }
    (void)fprintf(output, "Аргументы с пробелами заключайте в кавычки.\n");
}

GrpCommandRegistry *grp_command_registry_create(void)
{
    GrpCommandRegistry *registry;
    size_t index;
    size_t count = command_table_size();

    registry = (GrpCommandRegistry *)calloc(1U, sizeof(*registry));
    if (registry == NULL) {
        return NULL;
    }
    registry->items = (GrpCommand **)calloc(count, sizeof(*registry->items));
    if (registry->items == NULL) {
        free(registry);
        return NULL;
    }
    registry->count = count;

    for (index = 0U; index < count; ++index) {
        registry->items[index] = (GrpCommand *)calloc(1U, sizeof(GrpCommand));
        if (registry->items[index] == NULL) {
            grp_command_registry_destroy(registry);
            return NULL;
        }
        registry->items[index]->ops = g_command_table[index];
    }
    return registry;
}

void grp_command_registry_destroy(GrpCommandRegistry *registry)
{
    size_t index;

    if (registry == NULL) {
        return;
    }
    if (registry->items != NULL) {
        for (index = 0U; index < registry->count; ++index) {
            free(registry->items[index]);
        }
    }
    free(registry->items);
    free(registry);
}

size_t grp_command_registry_count(const GrpCommandRegistry *registry)
{
    return registry == NULL ? 0U : registry->count;
}

void grp_command_registry_print_help(const GrpCommandRegistry *registry, FILE *output)
{
    (void)registry;
    print_all_commands(output);
}

/**
 * Разбить строку на аргументы с поддержкой кавычек.
 * Изменяет буфер, заполняет argv указателями внутри него.
 */
static bool split_command_line(char *line, char **argv, int max_args, int *argc,
                               char *err, size_t errsz)
{
    char *cursor = line;
    char *out = line;
    char *token = NULL;
    bool in_quote = false;
    char quote = '\0';
    int count = 0;

    while (*cursor != '\0') {
        char symbol = *cursor++;

        if (in_quote) {
            if (symbol == quote) {
                in_quote = false;
            } else {
                *out++ = symbol;
            }
        } else if (symbol == '"' || symbol == '\'') {
            in_quote = true;
            quote = symbol;
            if (token == NULL) {
                token = out;
            }
        } else if (isspace((unsigned char)symbol)) {
            if (token != NULL) {
                if (count >= max_args) {
                    grp_set_error(err, errsz, "Слишком много аргументов команды");
                    return false;
                }
                *out++ = '\0';
                argv[count++] = token;
                token = NULL;
            }
        } else {
            if (token == NULL) {
                token = out;
            }
            *out++ = symbol;
        }
    }

    if (in_quote) {
        grp_set_error(err, errsz, "Незакрытая кавычка в команде");
        return false;
    }
    if (token != NULL) {
        if (count >= max_args) {
            grp_set_error(err, errsz, "Слишком много аргументов команды");
            return false;
        }
        *out++ = '\0';
        argv[count++] = token;
    }
    *argc = count;
    return true;
}

GrpCommandStatus grp_command_registry_execute(GrpCommandRegistry *registry,
                                              GrpApplication *app,
                                              const char *line,
                                              char *err, size_t errsz)
{
    char buffer[GRP_COMMAND_LINE_MAX];
    char *argv[GRP_COMMAND_ARGS_MAX];
    int argc = 0;
    size_t length;
    size_t index;
    GrpCommandStatus status;

    if (registry == NULL || app == NULL || line == NULL) {
        grp_set_error(err, errsz, "Некорректный вызов реестра команд");
        return GRP_COMMAND_ERROR;
    }
    if (err != NULL && errsz > 0U) {
        err[0] = '\0';
    }

    length = strlen(line);
    if (length >= sizeof(buffer)) {
        grp_set_error(err, errsz, "Слишком длинная команда");
        return GRP_COMMAND_ERROR;
    }
    memcpy(buffer, line, length + 1U);

    if (!split_command_line(buffer, argv, GRP_COMMAND_ARGS_MAX, &argc, err, errsz)) {
        return GRP_COMMAND_ERROR;
    }
    if (argc == 0) {
        return GRP_COMMAND_OK;
    }

    for (index = 0U; index < registry->count; ++index) {
        const GrpCommandOps *ops = registry->items[index]->ops;
        if (grp_str_ieq(argv[0], ops->name)) {
            status = ops->execute(app, argc, argv, err, errsz);
            if (status == GRP_COMMAND_ERROR && (err == NULL || errsz == 0U || err[0] == '\0')) {
                grp_set_error(err, errsz, "Команда '%s' завершилась с ошибкой", ops->name);
            }
            return status;
        }
    }

    grp_set_error(err, errsz, "Неизвестная команда '%s'. Введите help.", argv[0]);
    return GRP_COMMAND_ERROR;
}
`````

## src/config.c

`````c
/**
 * @file config.c
 * @brief Загрузка, разбор и проверка конфигурации.
 */
#include "grp/config.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/util.h"

#define GRP_CONFIG_LINE_MAX 1024U

static bool set_unit(char *destination, const char *value)
{
    size_t length;

    if (value == NULL) {
        return false;
    }
    length = strlen(value);
    if (length == 0U || length >= GRP_UNIT_SIZE) {
        return false;
    }
    memcpy(destination, value, length + 1U);
    return true;
}

static bool apply_double(const char *value, double *destination, const char *key,
                         char *err, size_t errsz)
{
    if (!grp_parse_double(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое числовое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

static bool apply_bool(const char *value, bool *destination, const char *key,
                       char *err, size_t errsz)
{
    if (!grp_parse_bool(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое логическое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

static bool apply_u32(const char *value, uint32_t *destination, const char *key,
                      char *err, size_t errsz)
{
    if (!grp_parse_u32(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое целое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

static bool apply_size(const char *value, size_t *destination, const char *key,
                       char *err, size_t errsz)
{
    if (!grp_parse_size(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое целое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

void grp_config_init_defaults(GrpConfig *config)
{
    if (config == NULL) {
        return;
    }

    memset(config, 0, sizeof(*config));

    config->setpoint_out_mpa = 0.300;

    config->inlet_warn_low_mpa = 0.300;
    config->inlet_warn_high_mpa = 0.600;
    config->outlet_warn_pct = 10.0;
    config->outlet_alarm_pct = 20.0;
    config->contamination_warn_pct = 10.0;
    config->contamination_alarm_pct = 20.0;
    config->filter_warn_kpa = 6.0;

    config->flow_warn_enabled = false;
    config->flow_warn_low_m3h = 100.0;
    config->flow_warn_high_m3h = 2000.0;

    config->temperature_warn_enabled = false;
    config->temperature_warn_low_c = -10.0;
    config->temperature_warn_high_c = 50.0;

    config->seed = 20260808U;
    config->interval_s = 1.0;
    config->default_cycles = 24U;
    config->default_profile = GRP_PROFILE_MIXED;
    config->history_limit = 4096U;

    (void)set_unit(config->unit_pressure, "МПа");
    (void)set_unit(config->unit_flow, "м³/ч");
    (void)set_unit(config->unit_temperature, "°C");
    (void)set_unit(config->unit_contamination, "% НКПР");
    (void)set_unit(config->unit_filter_dp, "кПа");
}

bool grp_config_apply_value(GrpConfig *config, const char *key, const char *value,
                            char *err, size_t errsz)
{
    char key_buffer[64];
    char value_buffer[512];
    size_t key_length;
    size_t value_length;

    if (config == NULL || key == NULL || value == NULL) {
        grp_set_error(err, errsz, "Внутренняя ошибка: пустой ключ или значение конфигурации");
        return false;
    }

    key_length = strlen(key);
    value_length = strlen(value);
    if (key_length == 0U || key_length >= sizeof(key_buffer)) {
        grp_set_error(err, errsz, "Недопустимая длина имени параметра");
        return false;
    }
    if (value_length >= sizeof(value_buffer)) {
        grp_set_error(err, errsz, "Слишком длинное значение параметра '%s'", key);
        return false;
    }

    memcpy(key_buffer, key, key_length + 1U);
    memcpy(value_buffer, value, value_length + 1U);
    (void)grp_trim(key_buffer);
    (void)grp_trim(value_buffer);

    if (grp_str_ieq(key_buffer, "setpoint_out_mpa")) {
        return apply_double(value_buffer, &config->setpoint_out_mpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "inlet_warn_low_mpa")) {
        return apply_double(value_buffer, &config->inlet_warn_low_mpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "inlet_warn_high_mpa")) {
        return apply_double(value_buffer, &config->inlet_warn_high_mpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "outlet_warn_pct")) {
        return apply_double(value_buffer, &config->outlet_warn_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "outlet_alarm_pct")) {
        return apply_double(value_buffer, &config->outlet_alarm_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "contamination_warn_pct")) {
        return apply_double(value_buffer, &config->contamination_warn_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "contamination_alarm_pct")) {
        return apply_double(value_buffer, &config->contamination_alarm_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "filter_warn_kpa")) {
        return apply_double(value_buffer, &config->filter_warn_kpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "flow_warn_enabled")) {
        return apply_bool(value_buffer, &config->flow_warn_enabled, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "flow_warn_low_m3h")) {
        return apply_double(value_buffer, &config->flow_warn_low_m3h, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "flow_warn_high_m3h")) {
        return apply_double(value_buffer, &config->flow_warn_high_m3h, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "temperature_warn_enabled")) {
        return apply_bool(value_buffer, &config->temperature_warn_enabled, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "temperature_warn_low_c")) {
        return apply_double(value_buffer, &config->temperature_warn_low_c, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "temperature_warn_high_c")) {
        return apply_double(value_buffer, &config->temperature_warn_high_c, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "seed")) {
        return apply_u32(value_buffer, &config->seed, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "interval_s")) {
        return apply_double(value_buffer, &config->interval_s, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "default_cycles")) {
        return apply_u32(value_buffer, &config->default_cycles, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "history_limit")) {
        return apply_size(value_buffer, &config->history_limit, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "profile")) {
        if (!grp_profile_parse(value_buffer, &config->default_profile)) {
            grp_set_error(err, errsz,
                          "Неизвестный профиль имитации '%s' (допустимо: normal, warning, emergency, mixed)",
                          value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_pressure")) {
        if (!set_unit(config->unit_pressure, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица давления '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_flow")) {
        if (!set_unit(config->unit_flow, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица расхода '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_temperature")) {
        if (!set_unit(config->unit_temperature, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица температуры '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_contamination")) {
        if (!set_unit(config->unit_contamination, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица загазованности '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_filter_dp")) {
        if (!set_unit(config->unit_filter_dp, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица перепада давления '%s'", value_buffer);
            return false;
        }
        return true;
    }

    grp_set_error(err, errsz, "Неизвестный параметр конфигурации: '%s'", key_buffer);
    return false;
}

bool grp_config_validate(const GrpConfig *config, char *err, size_t errsz)
{
    if (config == NULL) {
        grp_set_error(err, errsz, "Конфигурация не задана");
        return false;
    }

    if (!isfinite(config->setpoint_out_mpa) || config->setpoint_out_mpa <= 0.0) {
        grp_set_error(err, errsz, "Уставка давления на выходе должна быть больше нуля");
        return false;
    }
    if (!isfinite(config->inlet_warn_low_mpa) || !isfinite(config->inlet_warn_high_mpa) ||
        config->inlet_warn_low_mpa < 0.0 || config->inlet_warn_low_mpa >= config->inlet_warn_high_mpa) {
        grp_set_error(err, errsz, "Границы предупреждения по входному давлению заданы неверно");
        return false;
    }
    if (!isfinite(config->outlet_warn_pct) || !isfinite(config->outlet_alarm_pct) ||
        config->outlet_warn_pct <= 0.0 || config->outlet_warn_pct >= config->outlet_alarm_pct) {
        grp_set_error(err, errsz, "Пороги отклонения выходного давления заданы неверно");
        return false;
    }
    if (!isfinite(config->contamination_warn_pct) || !isfinite(config->contamination_alarm_pct) ||
        config->contamination_warn_pct < 0.0 ||
        config->contamination_warn_pct >= config->contamination_alarm_pct ||
        config->contamination_alarm_pct > 100.0) {
        grp_set_error(err, errsz, "Пороги загазованности заданы неверно");
        return false;
    }
    if (!isfinite(config->filter_warn_kpa) || config->filter_warn_kpa <= 0.0) {
        grp_set_error(err, errsz, "Порог засорения фильтра должен быть больше нуля");
        return false;
    }
    if (config->flow_warn_enabled) {
        if (!isfinite(config->flow_warn_low_m3h) || !isfinite(config->flow_warn_high_m3h) ||
            config->flow_warn_low_m3h < 0.0 || config->flow_warn_low_m3h >= config->flow_warn_high_m3h) {
            grp_set_error(err, errsz, "Границы предупреждения по расходу заданы неверно");
            return false;
        }
    }
    if (config->temperature_warn_enabled) {
        if (!isfinite(config->temperature_warn_low_c) || !isfinite(config->temperature_warn_high_c) ||
            config->temperature_warn_low_c >= config->temperature_warn_high_c) {
            grp_set_error(err, errsz, "Границы предупреждения по температуре заданы неверно");
            return false;
        }
    }
    if (!isfinite(config->interval_s) || config->interval_s <= 0.0 || config->interval_s > 86400.0) {
        grp_set_error(err, errsz, "Шаг времени имитации должен быть в диапазоне (0; 86400] с");
        return false;
    }
    if (config->default_cycles == 0U || config->default_cycles > 10000000U) {
        grp_set_error(err, errsz, "Число циклов по умолчанию должно быть в диапазоне 1..10000000");
        return false;
    }
    if (config->history_limit == 0U || config->history_limit > 10000000U) {
        grp_set_error(err, errsz, "Размер истории событий должен быть в диапазоне 1..10000000");
        return false;
    }
    if (config->default_profile < GRP_PROFILE_NORMAL || config->default_profile > GRP_PROFILE_MIXED) {
        grp_set_error(err, errsz, "Неизвестный профиль имитации");
        return false;
    }
    if (config->unit_pressure[0] == '\0' || config->unit_flow[0] == '\0' ||
        config->unit_temperature[0] == '\0' || config->unit_contamination[0] == '\0' ||
        config->unit_filter_dp[0] == '\0') {
        grp_set_error(err, errsz, "Единицы измерения должны быть непустыми");
        return false;
    }
    return true;
}

static bool known_section(const char *section)
{
    return grp_str_ieq(section, "grp") || grp_str_ieq(section, "thresholds") ||
           grp_str_ieq(section, "simulation") || grp_str_ieq(section, "units");
}

static void strip_comment(char *line)
{
    char *hash = strchr(line, '#');
    if (hash != NULL) {
        *hash = '\0';
    }
}

bool grp_config_load(const char *path, GrpConfig *config, char *err, size_t errsz)
{
    FILE *file;
    char line[GRP_CONFIG_LINE_MAX];
    char error_buffer[GRP_ERROR_SIZE];
    unsigned long line_number = 0UL;

    if (path == NULL || config == NULL) {
        grp_set_error(err, errsz, "Не задан путь к файлу конфигурации");
        return false;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        grp_set_error(err, errsz, "Не удалось открыть файл конфигурации '%s': %s", path, strerror(errno));
        return false;
    }

    while (fgets(line, (int)sizeof(line), file) != NULL) {
        char *equals;
        char *key;
        char *value;

        ++line_number;

        if (!strchr(line, '\n') && !feof(file)) {
            grp_set_error(err, errsz, "%s:%lu: строка конфигурации слишком длинная", path, line_number);
            fclose(file);
            return false;
        }

        if (line_number == 1UL && strncmp(line, "\xEF\xBB\xBF", 3U) == 0) {
            memmove(line, line + 3, strlen(line + 3) + 1U);
        }

        strip_comment(line);
        (void)grp_trim(line);

        if (line[0] == '\0' || line[0] == ';') {
            continue;
        }

        if (line[0] == '[') {
            char *closing = strchr(line, ']');
            if (closing == NULL || closing[1] != '\0') {
                grp_set_error(err, errsz, "%s:%lu: некорректная запись секции", path, line_number);
                fclose(file);
                return false;
            }
            *closing = '\0';
            (void)grp_trim(line + 1);
            if (!known_section(line + 1)) {
                grp_set_error(err, errsz, "%s:%lu: неизвестная секция '[%s]'", path, line_number, line + 1);
                fclose(file);
                return false;
            }
            continue;
        }

        equals = strchr(line, '=');
        if (equals == NULL) {
            grp_set_error(err, errsz, "%s:%lu: ожидается запись вида key=value", path, line_number);
            fclose(file);
            return false;
        }

        *equals = '\0';
        key = grp_trim(line);
        value = grp_trim(equals + 1);
        if (key[0] == '\0') {
            grp_set_error(err, errsz, "%s:%lu: пустое имя параметра", path, line_number);
            fclose(file);
            return false;
        }

        error_buffer[0] = '\0';
        if (!grp_config_apply_value(config, key, value, error_buffer, sizeof(error_buffer))) {
            grp_set_error(err, errsz, "%s:%lu: %s", path, line_number,
                          error_buffer[0] != '\0' ? error_buffer : "ошибка разбора параметра");
            fclose(file);
            return false;
        }
    }

    if (ferror(file)) {
        grp_set_error(err, errsz, "Ошибка чтения файла конфигурации '%s'", path);
        fclose(file);
        return false;
    }
    fclose(file);

    if (!grp_config_validate(config, error_buffer, sizeof(error_buffer))) {
        grp_set_error(err, errsz, "%s: %s", path,
                      error_buffer[0] != '\0' ? error_buffer : "некорректная конфигурация");
        return false;
    }
    return true;
}
`````

## src/engine.c

`````c
/**
 * @file engine.c
 * @brief Реализация ядра мониторинга ГРП.
 */
#include "grp/engine.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/util.h"

struct GrpEngine {
    GrpConfig config;
    GrpEventBus *bus;

    GrpReading last_reading;
    GrpEvaluation last_evaluation;
    bool has_previous;

    GrpReading statistic_previous;
    bool statistic_has_previous;

    GrpStatistics statistics;
    GrpEvent *events;
    size_t event_count;
    size_t event_capacity;
    size_t events_dropped;
    uint64_t event_sequence;

    uint64_t line_switch_count;
    uint64_t gas_supply_interruptions;
    uint64_t state_sample_count[3];
};

static bool reading_is_finite(const GrpReading *reading)
{
    return isfinite(reading->timestamp_s) && isfinite(reading->pressure_in_mpa) &&
           isfinite(reading->pressure_out_mpa) && isfinite(reading->flow_m3h) &&
           isfinite(reading->temperature_c) && isfinite(reading->contamination_pct) &&
           isfinite(reading->filter_dp_kpa);
}

static void format_reading_message(const GrpConfig *config, const GrpReading *reading,
                                   const GrpEvaluation *evaluation,
                                   char *buffer, size_t size)
{
    char pressure_in[64];
    char pressure_out[64];
    char flow[64];
    char temperature[64];
    char contamination[64];
    char filter_dp[64];

    grp_format_sensor_value(config, reading, GRP_SENSOR_PRESSURE_IN, pressure_in, sizeof(pressure_in));
    grp_format_sensor_value(config, reading, GRP_SENSOR_PRESSURE_OUT, pressure_out, sizeof(pressure_out));
    grp_format_sensor_value(config, reading, GRP_SENSOR_FLOW, flow, sizeof(flow));
    grp_format_sensor_value(config, reading, GRP_SENSOR_TEMPERATURE, temperature, sizeof(temperature));
    grp_format_sensor_value(config, reading, GRP_SENSOR_CONTAMINATION, contamination, sizeof(contamination));
    grp_format_sensor_value(config, reading, GRP_SENSOR_FILTER_DP, filter_dp, sizeof(filter_dp));

    (void)snprintf(buffer, size,
                   "Pвх=%s, Pвых=%s (откл. %+.1f %%), Q=%s, T=%s, C=%s, dPфильтра=%s, "
                   "регулятор=%s, ПК=%s; состояние=%s",
                   pressure_in, pressure_out, evaluation->outlet_deviation_pct,
                   flow, temperature, contamination, filter_dp,
                   grp_regulator_name(reading->regulator),
                   reading->safety_valve_tripped ? "сработал" : "норма",
                   grp_status_name(evaluation->overall));
}

static bool store_event(GrpEngine *engine, const GrpEvent *event)
{
    GrpEvent *resized;
    size_t new_capacity;

    if (engine->event_capacity == 0U) {
        new_capacity = engine->config.history_limit < 8U ? engine->config.history_limit : 8U;
        resized = (GrpEvent *)calloc(new_capacity, sizeof(*resized));
        if (resized == NULL) {
            return false;
        }
        engine->events = resized;
        engine->event_capacity = new_capacity;
    }

    if (engine->event_count >= engine->config.history_limit) {
        if (engine->event_count > 1U) {
            memmove(engine->events, engine->events + 1U,
                    (engine->event_count - 1U) * sizeof(*engine->events));
        }
        engine->event_count -= 1U;
        engine->events_dropped += 1U;
    }

    if (engine->event_count == engine->event_capacity) {
        new_capacity = engine->event_capacity * 2U;
        if (new_capacity > engine->config.history_limit) {
            new_capacity = engine->config.history_limit;
        }
        if (new_capacity <= engine->event_capacity) {
            return false;
        }
        resized = (GrpEvent *)realloc(engine->events, new_capacity * sizeof(*resized));
        if (resized == NULL) {
            return false;
        }
        engine->events = resized;
        engine->event_capacity = new_capacity;
    }

    engine->events[engine->event_count++] = *event;
    return true;
}

static bool engine_emit(GrpEngine *engine, double timestamp_s, GrpEventType type,
                        GrpStatus severity, const char *format, ...)
{
    GrpEvent event;
    va_list args;
    bool stored;

    memset(&event, 0, sizeof(event));
    event.id = engine->event_sequence + 1U;
    event.timestamp_s = timestamp_s;
    event.type = type;
    event.severity = severity;

    va_start(args, format);
    (void)vsnprintf(event.message, sizeof(event.message), format, args);
    va_end(args);

    engine->event_sequence = event.id;
    stored = store_event(engine, &event);
    grp_event_bus_publish(engine->bus, &event);
    return stored;
}

GrpEngine *grp_engine_create(const GrpConfig *config, GrpEventBus *bus,
                             char *err, size_t errsz)
{
    GrpEngine *engine;

    if (config == NULL) {
        grp_set_error(err, errsz, "Для ядра мониторинга не задана конфигурация");
        return NULL;
    }
    if (!grp_config_validate(config, err, errsz)) {
        return NULL;
    }

    engine = (GrpEngine *)calloc(1U, sizeof(*engine));
    if (engine == NULL) {
        grp_set_error(err, errsz, "Недостаточно памяти для ядра мониторинга");
        return NULL;
    }

    engine->config = *config;
    engine->bus = bus;
    engine->last_evaluation.overall = GRP_STATUS_NORMAL;
    engine->last_evaluation.gas_supply_available = true;
    return engine;
}

void grp_engine_destroy(GrpEngine *engine)
{
    if (engine == NULL) {
        return;
    }
    free(engine->events);
    free(engine);
}

void grp_engine_reset_interval(GrpEngine *engine)
{
    if (engine == NULL) {
        return;
    }
    grp_stats_reset(&engine->statistics);
    engine->statistic_has_previous = false;

    engine->event_count = 0U;
    engine->events_dropped = 0U;
    engine->line_switch_count = 0U;
    engine->gas_supply_interruptions = 0U;
    memset(engine->state_sample_count, 0, sizeof(engine->state_sample_count));
}

bool grp_engine_process(GrpEngine *engine, const GrpReading *reading,
                        char *err, size_t errsz)
{
    GrpEvaluation evaluation;
    GrpStatus old_overall;
    GrpStatus old_status;
    GrpSensorId sensor;
    char message[GRP_MESSAGE_SIZE];
    char sensor_value[128];
    bool previous_available;
    bool failed = false;

    if (engine == NULL || reading == NULL) {
        grp_set_error(err, errsz, "Некорректный вызов обработки измерения");
        return false;
    }
    if (!reading_is_finite(reading)) {
        grp_set_error(err, errsz, "Измерение содержит нечисловые значения (NaN/Inf)");
        return false;
    }

    (void)grp_classify_reading(&engine->config, reading, &evaluation);

    format_reading_message(&engine->config, reading, &evaluation, message, sizeof(message));
    if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_READING,
                     evaluation.overall, "%s", message)) {
        failed = true;
    }

    old_overall = engine->has_previous ? engine->last_evaluation.overall : GRP_STATUS_NORMAL;
    for (sensor = (GrpSensorId)0; sensor < GRP_SENSOR_COUNT; ++sensor) {
        old_status = engine->has_previous ? engine->last_evaluation.sensor[sensor] : GRP_STATUS_NORMAL;
        if (old_status == evaluation.sensor[sensor]) {
            continue;
        }
        grp_format_sensor_value(&engine->config, reading, sensor, sensor_value, sizeof(sensor_value));
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_PARAM_CHANGE,
                         evaluation.sensor[sensor],
                         "%s: %s -> %s; значение %s",
                         grp_sensor_name(sensor), grp_status_name(old_status),
                         grp_status_name(evaluation.sensor[sensor]), sensor_value)) {
            failed = true;
        }
    }

    if (old_overall != evaluation.overall) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_STATE_CHANGE,
                         evaluation.overall, "Состояние ГРП: %s -> %s",
                         grp_status_name(old_overall), grp_status_name(evaluation.overall))) {
            failed = true;
        }
    }

    if (reading->regulator == GRP_REGULATOR_FAILED &&
        (!engine->has_previous || engine->last_reading.regulator != GRP_REGULATOR_FAILED)) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_REGULATOR_FAILURE,
                         GRP_STATUS_ALARM, "Отказ регулятора давления")) {
            failed = true;
        }
    }

    if (reading->safety_valve_tripped &&
        (!engine->has_previous || !engine->last_reading.safety_valve_tripped)) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_SAFETY_VALVE,
                         GRP_STATUS_ALARM, "Сработал предохранительный клапан")) {
            failed = true;
        }
    }

    if (engine->has_previous &&
        (engine->last_reading.regulator == GRP_REGULATOR_WORKING ||
         engine->last_reading.regulator == GRP_REGULATOR_RESERVE) &&
        (reading->regulator == GRP_REGULATOR_WORKING ||
         reading->regulator == GRP_REGULATOR_RESERVE) &&
        engine->last_reading.regulator != reading->regulator) {
        engine->line_switch_count += 1U;
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_LINE_SWITCH,
                         GRP_STATUS_NORMAL, "Переключение линий: %s -> %s",
                         grp_regulator_name(engine->last_reading.regulator),
                         grp_regulator_name(reading->regulator))) {
            failed = true;
        }
    }

    previous_available = engine->has_previous ? engine->last_evaluation.gas_supply_available : true;
    if (previous_available && !evaluation.gas_supply_available) {
        engine->gas_supply_interruptions += 1U;
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_GAS_SUPPLY_LOST,
                         GRP_STATUS_ALARM, "Газоснабжение прервано%s%s",
                         reading->safety_valve_tripped ? ": сработал предохранительный клапан" : "",
                         reading->regulator == GRP_REGULATOR_FAILED ?
                             (reading->safety_valve_tripped ? ", отказ регулятора" : ": отказ регулятора") : "")) {
            failed = true;
        }
    } else if (!previous_available && evaluation.gas_supply_available) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_GAS_SUPPLY_RESTORED,
                         GRP_STATUS_NORMAL, "Газоснабжение восстановлено")) {
            failed = true;
        }
    }

    grp_stats_add(&engine->statistics, reading, &engine->statistic_previous,
                  engine->statistic_has_previous);
    engine->statistic_previous = *reading;
    engine->statistic_has_previous = true;
    engine->state_sample_count[(int)evaluation.overall] += 1U;

    engine->last_reading = *reading;
    engine->last_evaluation = evaluation;
    engine->has_previous = true;

    if (failed) {
        grp_set_error(err, errsz, "Не удалось сохранить часть событий журнала");
        return false;
    }
    return true;
}

const GrpConfig *grp_engine_config(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->config;
}

GrpStatus grp_engine_state(const GrpEngine *engine)
{
    return engine == NULL ? GRP_STATUS_NORMAL : engine->last_evaluation.overall;
}

bool grp_engine_has_reading(const GrpEngine *engine)
{
    return engine != NULL && engine->has_previous;
}

const GrpReading *grp_engine_last_reading(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->last_reading;
}

const GrpEvaluation *grp_engine_last_evaluation(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->last_evaluation;
}

const GrpStatistics *grp_engine_statistics(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->statistics;
}

uint64_t grp_engine_line_switch_count(const GrpEngine *engine)
{
    return engine == NULL ? 0U : engine->line_switch_count;
}

uint64_t grp_engine_gas_supply_interruptions(const GrpEngine *engine)
{
    return engine == NULL ? 0U : engine->gas_supply_interruptions;
}

uint64_t grp_engine_state_sample_count(const GrpEngine *engine, GrpStatus status)
{
    if (engine == NULL || (int)status < 0 || (int)status > 2) {
        return 0U;
    }
    return engine->state_sample_count[(int)status];
}

const GrpEvent *grp_engine_events(const GrpEngine *engine, size_t *count)
{
    if (count != NULL) {
        *count = engine == NULL ? 0U : engine->event_count;
    }
    return engine == NULL ? NULL : engine->events;
}

uint64_t grp_engine_events_dropped(const GrpEngine *engine)
{
    return engine == NULL ? 0U : engine->events_dropped;
}
`````

## src/event.c

`````c
/**
 * @file event.c
 * @brief Реализация шины событий.
 */
#include "grp/event.h"

#include <stdlib.h>

#include "grp/util.h"

GrpEventBus *grp_event_bus_create(void)
{
    return (GrpEventBus *)calloc(1U, sizeof(GrpEventBus));
}

void grp_event_bus_destroy(GrpEventBus *bus)
{
    size_t index;

    if (bus == NULL) {
        return;
    }
    for (index = 0U; index < bus->count; ++index) {
        GrpObserver *observer = bus->observers[index];
        if (observer != NULL && observer->ops != NULL && observer->ops->destroy != NULL) {
            observer->ops->destroy(observer);
        }
    }
    free(bus->observers);
    free(bus);
}

bool grp_event_bus_subscribe(GrpEventBus *bus, GrpObserver *observer)
{
    GrpObserver **resized;
    size_t new_capacity;

    if (bus == NULL || observer == NULL) {
        return false;
    }

    if (bus->count == bus->capacity) {
        new_capacity = bus->capacity == 0U ? 4U : bus->capacity * 2U;
        resized = (GrpObserver **)realloc(bus->observers, new_capacity * sizeof(*resized));
        if (resized == NULL) {
            return false;
        }
        bus->observers = resized;
        bus->capacity = new_capacity;
    }

    bus->observers[bus->count++] = observer;
    return true;
}

void grp_event_bus_publish(GrpEventBus *bus, const GrpEvent *event)
{
    size_t index;

    if (bus == NULL || event == NULL) {
        return;
    }
    for (index = 0U; index < bus->count; ++index) {
        GrpObserver *observer = bus->observers[index];
        if (observer != NULL && observer->ops != NULL && observer->ops->on_event != NULL) {
            observer->ops->on_event(observer, event);
        }
    }
}

size_t grp_event_bus_subscriber_count(const GrpEventBus *bus)
{
    return bus == NULL ? 0U : bus->count;
}

const char *grp_event_type_code(GrpEventType type)
{
    switch (type) {
    case GRP_EVENT_READING:
        return "READING";
    case GRP_EVENT_PARAM_CHANGE:
        return "PARAM_CHANGE";
    case GRP_EVENT_STATE_CHANGE:
        return "STATE_CHANGE";
    case GRP_EVENT_LINE_SWITCH:
        return "LINE_SWITCH";
    case GRP_EVENT_REGULATOR_FAILURE:
        return "REGULATOR_FAILURE";
    case GRP_EVENT_SAFETY_VALVE:
        return "SAFETY_VALVE";
    case GRP_EVENT_GAS_SUPPLY_LOST:
        return "GAS_SUPPLY_LOST";
    case GRP_EVENT_GAS_SUPPLY_RESTORED:
        return "GAS_SUPPLY_RESTORED";
    case GRP_EVENT_COMMAND:
        return "COMMAND";
    case GRP_EVENT_SYSTEM:
        return "SYSTEM";
    default:
        return "UNKNOWN";
    }
}

const char *grp_event_type_name(GrpEventType type)
{
    switch (type) {
    case GRP_EVENT_READING:
        return "измерение";
    case GRP_EVENT_PARAM_CHANGE:
        return "изменение уровня параметра";
    case GRP_EVENT_STATE_CHANGE:
        return "изменение состояния";
    case GRP_EVENT_LINE_SWITCH:
        return "переключение линий";
    case GRP_EVENT_REGULATOR_FAILURE:
        return "отказ регулятора";
    case GRP_EVENT_SAFETY_VALVE:
        return "срабатывание предохранительного клапана";
    case GRP_EVENT_GAS_SUPPLY_LOST:
        return "потеря газоснабжения";
    case GRP_EVENT_GAS_SUPPLY_RESTORED:
        return "восстановление газоснабжения";
    case GRP_EVENT_COMMAND:
        return "команда";
    case GRP_EVENT_SYSTEM:
        return "системное сообщение";
    default:
        return "неизвестное событие";
    }
}
`````

## src/main.c

`````c
/**
 * @file main.c
 * @brief Точка входа консольного приложения мониторинга ГРП.
 */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "grp/app.h"
#include "grp/commands.h"
#include "grp/config.h"
#include "grp/event.h"
#include "grp/observer.h"
#include "grp/report.h"
#include "grp/source.h"
#include "grp/util.h"

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#define GRP_APP_VERSION "1.0.0"
#define GRP_MAX_OVERRIDES 64
#define GRP_COMMAND_BUFFER_SIZE 2048

typedef struct CliOptions {
    const char *config_path;
    const char *readings_path;
    const char *log_path;
    const char *report_path;
    GrpSourceKind source_kind;
    bool source_explicit;
    bool profile_explicit;
    GrpSimProfile profile;
    bool seed_explicit;
    uint32_t seed;
    bool interval_explicit;
    double interval_s;
    bool cycles_explicit;
    uint32_t cycles;
    bool batch;
    bool quiet;
    bool help;
    bool version;
    const char *overrides[GRP_MAX_OVERRIDES];
    size_t override_count;
} CliOptions;

static void print_usage(FILE *stream)
{
    (void)fprintf(stream,
        "Система регистрации и мониторинга параметров ГРП (вариант 08)\n"
        "Использование: grp-monitor [параметры]\n\n"
        "  --config <файл>       загрузить конфигурацию (INI)\n"
        "  --source <вид>        источник: sim (по умолчанию) или file\n"
        "  --readings <файл>     CSV-журнал измерений; подразумевает --source file\n"
        "  --profile <имя>       профиль имитации: normal, warning, emergency, mixed\n"
        "  --seed <n>            зерно генератора псевдослучайных чисел\n"
        "  --interval <сек>      шаг времени имитации\n"
        "  --set <key=value>     переопределить параметр конфигурации (можно повторять)\n"
        "  --cycles <n>          сразу прочитать n измерений\n"
        "  --log <файл>          записывать журнал событий в текстовый файл\n"
        "  --report <файл>       сформировать отчёт после чтения и выйти\n"
        "  --batch               не запускать интерактивный режим\n"
        "  --quiet               не выводить события в консоль\n"
        "  --help                показать эту справку\n"
        "  --version             показать версию\n\n"
        "Пример:\n"
        "  grp-monitor --config config/grp.conf --profile mixed --cycles 24 \\\n"
        "              --log logs/grp.log --report reports/grp_report.txt\n");
}

static void print_version(FILE *stream)
{
    (void)fprintf(stream, "grp-monitor %s\n", GRP_APP_VERSION);
}

static bool stdin_is_interactive(void)
{
#if defined(_WIN32)
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}

static bool option_requires_value(const char *argument)
{
    return strcmp(argument, "--config") == 0 ||
           strcmp(argument, "--readings") == 0 ||
           strcmp(argument, "--log") == 0 ||
           strcmp(argument, "--report") == 0 ||
           strcmp(argument, "--source") == 0 ||
           strcmp(argument, "--profile") == 0 ||
           strcmp(argument, "--seed") == 0 ||
           strcmp(argument, "--interval") == 0 ||
           strcmp(argument, "--cycles") == 0 ||
           strcmp(argument, "--set") == 0;
}

static bool parse_source(const char *text, GrpSourceKind *kind)
{
    if (grp_str_ieq(text, "sim") || grp_str_ieq(text, "simulation")) {
        *kind = GRP_SOURCE_SIMULATION;
        return true;
    }
    if (grp_str_ieq(text, "file")) {
        *kind = GRP_SOURCE_FILE;
        return true;
    }
    return false;
}

static bool parse_arguments(int argc, char **argv, CliOptions *options,
                            char *err, size_t errsz)
{
    int index;

    memset(options, 0, sizeof(*options));
    options->source_kind = GRP_SOURCE_SIMULATION;
    options->profile = GRP_PROFILE_MIXED;

    for (index = 1; index < argc; ++index) {
        const char *argument = argv[index];
        const char *value;

        if (strcmp(argument, "--help") == 0 || strcmp(argument, "-h") == 0) {
            options->help = true;
            continue;
        }
        if (strcmp(argument, "--version") == 0) {
            options->version = true;
            continue;
        }
        if (strcmp(argument, "--batch") == 0) {
            options->batch = true;
            continue;
        }
        if (strcmp(argument, "--quiet") == 0) {
            options->quiet = true;
            continue;
        }

        if (!option_requires_value(argument)) {
            grp_set_error(err, errsz, "Неизвестный параметр командной строки '%s'", argument);
            return false;
        }
        if (index + 1 >= argc) {
            grp_set_error(err, errsz, "Параметр '%s' требует значения", argument);
            return false;
        }
        value = argv[++index];

        if (strcmp(argument, "--config") == 0) {
            options->config_path = value;
        } else if (strcmp(argument, "--readings") == 0) {
            options->readings_path = value;
        } else if (strcmp(argument, "--log") == 0) {
            options->log_path = value;
        } else if (strcmp(argument, "--report") == 0) {
            options->report_path = value;
        } else if (strcmp(argument, "--source") == 0) {
            if (!parse_source(value, &options->source_kind)) {
                grp_set_error(err, errsz, "Неизвестный источник '%s' (ожидается sim или file)", value);
                return false;
            }
            options->source_explicit = true;
        } else if (strcmp(argument, "--profile") == 0) {
            if (!grp_profile_parse(value, &options->profile)) {
                grp_set_error(err, errsz,
                              "Неизвестный профиль '%s' (ожидается normal, warning, emergency или mixed)",
                              value);
                return false;
            }
            options->profile_explicit = true;
        } else if (strcmp(argument, "--seed") == 0) {
            if (!grp_parse_u32(value, &options->seed)) {
                grp_set_error(err, errsz, "Некорректное значение --seed: '%s'", value);
                return false;
            }
            options->seed_explicit = true;
        } else if (strcmp(argument, "--interval") == 0) {
            if (!grp_parse_double(value, &options->interval_s) || options->interval_s <= 0.0) {
                grp_set_error(err, errsz, "Некорректное значение --interval: '%s'", value);
                return false;
            }
            options->interval_explicit = true;
        } else if (strcmp(argument, "--cycles") == 0) {
            if (!grp_parse_u32(value, &options->cycles) || options->cycles == 0U ||
                options->cycles > 100000000U) {
                grp_set_error(err, errsz, "Некорректное значение --cycles: '%s'", value);
                return false;
            }
            options->cycles_explicit = true;
        } else if (strcmp(argument, "--set") == 0) {
            if (options->override_count >= GRP_MAX_OVERRIDES) {
                grp_set_error(err, errsz, "Слишком много параметров --set");
                return false;
            }
            options->overrides[options->override_count++] = value;
        } else {
            grp_set_error(err, errsz, "Неизвестный параметр командной строки '%s'", argument);
            return false;
        }
    }
    return true;
}

static bool apply_cli_overrides(GrpConfig *config, const CliOptions *options,
                                char *err, size_t errsz)
{
    size_t index;

    for (index = 0U; index < options->override_count; ++index) {
        char buffer[1024];
        char *equals;
        char *key;
        char *value;

        if (strlen(options->overrides[index]) >= sizeof(buffer)) {
            grp_set_error(err, errsz, "Слишком длинное значение --set");
            return false;
        }
        memcpy(buffer, options->overrides[index], strlen(options->overrides[index]) + 1U);
        equals = strchr(buffer, '=');
        if (equals == NULL) {
            grp_set_error(err, errsz, "Параметр --set должен иметь вид key=value: '%s'",
                          options->overrides[index]);
            return false;
        }
        *equals = '\0';
        key = grp_trim(buffer);
        value = grp_trim(equals + 1);
        if (key[0] == '\0') {
            grp_set_error(err, errsz, "Пустой ключ в --set");
            return false;
        }
        if (!grp_config_apply_value(config, key, value, err, errsz)) {
            return false;
        }
    }

    if (options->profile_explicit) {
        config->default_profile = options->profile;
    }
    if (options->seed_explicit) {
        config->seed = options->seed;
    }
    if (options->interval_explicit) {
        config->interval_s = options->interval_s;
    }
    return grp_config_validate(config, err, errsz);
}

static bool source_is_consistent(const CliOptions *options, GrpSourceKind *kind,
                                 char *err, size_t errsz)
{
    if (options->readings_path != NULL) {
        if (options->source_explicit && options->source_kind == GRP_SOURCE_SIMULATION) {
            grp_set_error(err, errsz,
                          "Параметр --readings нельзя использовать вместе с --source sim");
            return false;
        }
        *kind = GRP_SOURCE_FILE;
        return true;
    }

    if (options->source_explicit && options->source_kind == GRP_SOURCE_FILE) {
        grp_set_error(err, errsz, "Для --source file необходимо указать --readings <файл>");
        return false;
    }
    *kind = GRP_SOURCE_SIMULATION;
    return true;
}

static int run_repl(GrpApplication *app, GrpCommandRegistry *registry)
{
    char line[GRP_COMMAND_BUFFER_SIZE];
    char error[GRP_ERROR_SIZE];
    bool interactive = stdin_is_interactive();

    if (interactive) {
        (void)printf("Интерактивный режим. Введите help для списка команд.\n");
    }

    while (app->running) {
        GrpCommandStatus status;

        if (interactive) {
            (void)printf("grp> ");
            (void)fflush(stdout);
        }
        if (fgets(line, (int)sizeof(line), stdin) == NULL) {
            break;
        }

        error[0] = '\0';
        status = grp_command_registry_execute(registry, app, line, error, sizeof(error));
        if (status == GRP_COMMAND_ERROR) {
            (void)fprintf(stderr, "Ошибка: %s\n",
                          error[0] != '\0' ? error : "неизвестная ошибка");
        } else if (status == GRP_COMMAND_QUIT) {
            break;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    CliOptions options;
    GrpConfig config;
    GrpSourceKind kind = GRP_SOURCE_SIMULATION;
    GrpEventBus *bus = NULL;
    GrpApplication *app = NULL;
    GrpCommandRegistry *registry = NULL;
    char error[GRP_ERROR_SIZE];
    uint32_t cycles = 0U;
    int exit_code = 0;

#if defined(_WIN32)
    (void)SetConsoleOutputCP(CP_UTF8);
    (void)SetConsoleCP(CP_UTF8);
#endif

    error[0] = '\0';
    if (!parse_arguments(argc, argv, &options, error, sizeof(error))) {
        (void)fprintf(stderr, "Ошибка: %s\n", error);
        print_usage(stderr);
        return 2;
    }
    if (options.help) {
        print_usage(stdout);
        return 0;
    }
    if (options.version) {
        print_version(stdout);
        return 0;
    }

    grp_config_init_defaults(&config);
    if (options.config_path != NULL) {
        if (!grp_config_load(options.config_path, &config, error, sizeof(error))) {
            (void)fprintf(stderr, "Ошибка конфигурации: %s\n", error);
            return 2;
        }
    }
    if (!apply_cli_overrides(&config, &options, error, sizeof(error))) {
        (void)fprintf(stderr, "Ошибка параметров: %s\n", error);
        return 2;
    }
    if (!source_is_consistent(&options, &kind, error, sizeof(error))) {
        (void)fprintf(stderr, "Ошибка параметров: %s\n", error);
        return 2;
    }

    if (options.report_path != NULL) {
        options.batch = true;
    }
    if (options.cycles_explicit) {
        cycles = options.cycles;
    } else if (options.batch) {
        cycles = config.default_cycles;
    }

    bus = grp_event_bus_create();
    if (bus == NULL) {
        (void)fprintf(stderr, "Ошибка: недостаточно памяти для шины событий\n");
        return 1;
    }

    if (!options.quiet) {
        GrpObserver *console = grp_console_observer_create(stdout, true);
        if (console == NULL || !grp_event_bus_subscribe(bus, console)) {
            if (console != NULL) {
                if (console->ops->destroy != NULL) {
                    console->ops->destroy(console);
                }
            }
            (void)fprintf(stderr, "Ошибка: не удалось подключить консольный наблюдатель\n");
            exit_code = 1;
            goto cleanup;
        }
    }

    if (options.log_path != NULL) {
        GrpObserver *file_observer =
            grp_file_observer_create(options.log_path, error, sizeof(error));
        if (file_observer == NULL || !grp_event_bus_subscribe(bus, file_observer)) {
            if (file_observer != NULL && file_observer->ops->destroy != NULL) {
                file_observer->ops->destroy(file_observer);
            }
            (void)fprintf(stderr, "Ошибка журнала: %s\n",
                          error[0] != '\0' ? error : "не удалось подключить файловый наблюдатель");
            exit_code = 2;
            goto cleanup;
        }
    }

    app = grp_app_create(&config, kind, options.readings_path,
                         config.default_profile, bus, error, sizeof(error));
    if (app == NULL) {
        (void)fprintf(stderr, "Ошибка запуска: %s\n", error);
        exit_code = 2;
        goto cleanup;
    }

    if (kind == GRP_SOURCE_SIMULATION) {
        (void)printf("Источник: %s; профиль: %s; шаг: %.3f с\n",
                     grp_source_name(app->source),
                     grp_profile_name(config.default_profile),
                     config.interval_s);
    } else {
        (void)printf("Источник: %s\n", grp_source_name(app->source));
    }

    if (cycles > 0U) {
        uint32_t processed = 0U;
        bool reached_eof = false;

        if (!grp_app_read(app, cycles, &processed, &reached_eof, error, sizeof(error))) {
            (void)fprintf(stderr, "Ошибка чтения: %s\n", error);
            exit_code = 1;
            goto cleanup;
        }
        (void)printf("Обработано измерений: %lu; состояние: %s\n",
                     (unsigned long)processed, grp_status_name(grp_engine_state(app->engine)));
        if (reached_eof) {
            (void)printf("Источник данных исчерпан.\n");
        }
    }

    if (options.report_path != NULL) {
        if (!grp_report_save(app->engine, options.report_path, error, sizeof(error))) {
            (void)fprintf(stderr, "Ошибка отчёта: %s\n", error);
            exit_code = 2;
            goto cleanup;
        }
        (void)printf("Отчёт сохранён: %s\n", options.report_path);
    }

    if (options.batch) {
        (void)printf("Режим --batch: обработка завершена.\n");
        goto cleanup;
    }

    registry = grp_command_registry_create();
    if (registry == NULL) {
        (void)fprintf(stderr, "Ошибка: недостаточно памяти для реестра команд\n");
        exit_code = 1;
        goto cleanup;
    }
    exit_code = run_repl(app, registry);

cleanup:
    grp_command_registry_destroy(registry);
    grp_app_destroy(app);
    grp_event_bus_destroy(bus);
    return exit_code;
}
`````

## src/observer.c

`````c
/**
 * @file observer.c
 * @brief Наблюдатели для консоли и текстового файла.
 */
#include "grp/observer.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/util.h"

typedef struct GrpConsoleObserverImpl {
    FILE *stream;
    bool print_readings;
} GrpConsoleObserverImpl;

typedef struct GrpFileObserverImpl {
    FILE *file;
} GrpFileObserverImpl;

static void console_on_event(GrpObserver *observer, const GrpEvent *event)
{
    GrpConsoleObserverImpl *impl;

    if (observer == NULL || observer->impl == NULL || event == NULL) {
        return;
    }
    impl = (GrpConsoleObserverImpl *)observer->impl;
    if (impl->stream == NULL) {
        return;
    }
    if (event->type == GRP_EVENT_READING && !impl->print_readings) {
        return;
    }

    if (event->type == GRP_EVENT_READING) {
        (void)fprintf(impl->stream, "[t=%10.3f с] %s\n", event->timestamp_s, event->message);
    } else {
        (void)fprintf(impl->stream, "[t=%10.3f с] [%-13s] %s\n",
                      event->timestamp_s, grp_status_code(event->severity), event->message);
    }
    (void)fflush(impl->stream);
}

static void console_destroy(GrpObserver *observer)
{
    if (observer == NULL) {
        return;
    }
    free(observer->impl);
    observer->impl = NULL;
    free(observer);
}

static const GrpObserverOps g_console_ops = {
    console_on_event,
    console_destroy
};

GrpObserver *grp_console_observer_create(FILE *stream, bool print_readings)
{
    GrpObserver *observer;
    GrpConsoleObserverImpl *impl;

    if (stream == NULL) {
        return NULL;
    }

    observer = (GrpObserver *)calloc(1U, sizeof(*observer));
    impl = (GrpConsoleObserverImpl *)calloc(1U, sizeof(*impl));
    if (observer == NULL || impl == NULL) {
        free(observer);
        free(impl);
        return NULL;
    }

    impl->stream = stream;
    impl->print_readings = print_readings;
    observer->ops = &g_console_ops;
    observer->impl = impl;
    return observer;
}

static void file_on_event(GrpObserver *observer, const GrpEvent *event)
{
    GrpFileObserverImpl *impl;

    if (observer == NULL || observer->impl == NULL || event == NULL) {
        return;
    }
    impl = (GrpFileObserverImpl *)observer->impl;
    if (impl->file == NULL) {
        return;
    }

    (void)fprintf(impl->file, "%06llu\t%.3f\t%s\t%s\t%s\n",
                  (unsigned long long)event->id, event->timestamp_s,
                  grp_event_type_code(event->type),
                  grp_status_code(event->severity),
                  event->message);
    (void)fflush(impl->file);
}

static void file_destroy(GrpObserver *observer)
{
    GrpFileObserverImpl *impl;

    if (observer == NULL) {
        return;
    }
    impl = (GrpFileObserverImpl *)observer->impl;
    if (impl != NULL) {
        if (impl->file != NULL) {
            fclose(impl->file);
        }
        free(impl);
    }
    observer->impl = NULL;
    free(observer);
}

static const GrpObserverOps g_file_ops = {
    file_on_event,
    file_destroy
};

GrpObserver *grp_file_observer_create(const char *path, char *err, size_t errsz)
{
    GrpObserver *observer;
    GrpFileObserverImpl *impl;
    FILE *file;

    if (path == NULL || path[0] == '\0') {
        grp_set_error(err, errsz, "Не задан путь к журналу");
        return NULL;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        grp_set_error(err, errsz, "Не удалось открыть журнал '%s' для записи: %s",
                      path, strerror(errno));
        return NULL;
    }

    observer = (GrpObserver *)calloc(1U, sizeof(*observer));
    impl = (GrpFileObserverImpl *)calloc(1U, sizeof(*impl));
    if (observer == NULL || impl == NULL) {
        fclose(file);
        free(observer);
        free(impl);
        grp_set_error(err, errsz, "Недостаточно памяти для журнала");
        return NULL;
    }

    impl->file = file;
    (void)fprintf(file, "# Журнал системы мониторинга ГРП (вариант 08)\n");
    (void)fprintf(file, "# Формат: id<TAB>time_s<TAB>event<TAB>severity<TAB>message\n");

    observer->ops = &g_file_ops;
    observer->impl = impl;
    return observer;
}
`````

## src/report.c

`````c
/**
 * @file report.c
 * @brief Реализация текстового отчёта.
 */
#include "grp/report.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "grp/util.h"

static void current_time_string(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm value;
    bool available = false;

#if defined(_MSC_VER)
    if (localtime_s(&value, &now) == 0) {
        available = true;
    }
#else
    {
        struct tm *pointer = localtime(&now);
        if (pointer != NULL) {
            value = *pointer;
            available = true;
        }
    }
#endif

    if (available && strftime(buffer, size, "%d.%m.%Y %H:%M:%S", &value) > 0U) {
        return;
    }
    (void)snprintf(buffer, size, "н/д");
}

static void write_series(FILE *output, const char *name, const GrpSeriesStats *series,
                         int precision, const char *unit)
{
    if (series->count == 0U) {
        (void)fprintf(output, "%-34s %14s %14s %14s  %s\n", name, "-", "-", "-", unit);
        return;
    }
    (void)fprintf(output, "%-34s %14.*f %14.*f %14.*f  %s\n",
                  name, precision, grp_series_average(series),
                  precision, series->minimum, precision, series->maximum, unit);
}

bool grp_report_write(const GrpEngine *engine, FILE *output, char *err, size_t errsz)
{
    const GrpConfig *config;
    const GrpStatistics *stats;
    const GrpEvaluation *evaluation;
    const GrpEvent *events;
    size_t event_count = 0U;
    char created[64];
    double duration;

    if (engine == NULL || output == NULL) {
        grp_set_error(err, errsz, "Отчёт: не задано ядро мониторинга или поток вывода");
        return false;
    }

    config = grp_engine_config(engine);
    stats = grp_engine_statistics(engine);
    evaluation = grp_engine_last_evaluation(engine);
    events = grp_engine_events(engine, &event_count);
    current_time_string(created, sizeof(created));
    duration = grp_stats_duration_seconds(stats);

    (void)fprintf(output, "====================================================================\n");
    (void)fprintf(output, "        ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА (ГРП)\n");
    (void)fprintf(output, "                       Вариант 08\n");
    (void)fprintf(output, "====================================================================\n");
    (void)fprintf(output, "Сформирован: %s\n", created);
    (void)fprintf(output, "Измерений: %llu; длительность: %.3f с; событий: %llu",
                  (unsigned long long)stats->sample_count, duration,
                  (unsigned long long)event_count);
    if (grp_engine_events_dropped(engine) > 0U) {
        (void)fprintf(output, " (удалено ранних событий: %llu)",
                      (unsigned long long)grp_engine_events_dropped(engine));
    }
    (void)fprintf(output, "\n");
    (void)fprintf(output, "Текущее состояние: %s\n", grp_status_name(grp_engine_state(engine)));
    if (grp_engine_has_reading(engine)) {
        (void)fprintf(output, "Регулятор: %s; предохранительный клапан: %s\n",
                      grp_regulator_name(grp_engine_last_reading(engine)->regulator),
                      grp_engine_last_reading(engine)->safety_valve_tripped ? "сработал" : "норма");
        if (evaluation != NULL) {
            (void)fprintf(output, "Газоснабжение: %s\n",
                          evaluation->gas_supply_available ? "подаётся" : "прервано");
        }
    } else {
        (void)fprintf(output, "Газоснабжение: нет данных\n");
    }

    (void)fprintf(output, "\n--- Настройки порогов ------------------------------------------------\n");
    (void)fprintf(output, "Уставка Pвых: %.3f %s; предупреждение: +/-%.1f %%; авария: +/-%.1f %%\n",
                  config->setpoint_out_mpa, config->unit_pressure,
                  config->outlet_warn_pct, config->outlet_alarm_pct);
    (void)fprintf(output, "Pвх: %.3f..%.3f %s; загазованность: %.1f/%.1f %s; фильтр: >=%.3f %s\n",
                  config->inlet_warn_low_mpa, config->inlet_warn_high_mpa, config->unit_pressure,
                  config->contamination_warn_pct, config->contamination_alarm_pct,
                  config->unit_contamination, config->filter_warn_kpa, config->unit_filter_dp);

    (void)fprintf(output, "\n--- Производственные показатели --------------------------------------\n");
    (void)fprintf(output, "Суммарный расход газа: %.3f м3\n", stats->total_volume_m3);
    (void)fprintf(output, "Переключений линий: %llu\n",
                  (unsigned long long)grp_engine_line_switch_count(engine));
    (void)fprintf(output, "Прерываний газоснабжения: %llu\n",
                  (unsigned long long)grp_engine_gas_supply_interruptions(engine));
    (void)fprintf(output, "Измерений в состояниях: НОРМА=%llu, ПРЕДУПРЕЖДЕНИЕ=%llu, АВАРИЯ=%llu\n",
                  (unsigned long long)grp_engine_state_sample_count(engine, GRP_STATUS_NORMAL),
                  (unsigned long long)grp_engine_state_sample_count(engine, GRP_STATUS_WARNING),
                  (unsigned long long)grp_engine_state_sample_count(engine, GRP_STATUS_ALARM));

    (void)fprintf(output, "\n--- Статистика параметров за интервал --------------------------------\n");
    (void)fprintf(output, "%-34s %14s %14s %14s  %s\n",
                  "Параметр", "Среднее", "Минимум", "Максимум", "Ед. изм.");
    write_series(output, "Давление на входе", &stats->inlet_pressure, 3, config->unit_pressure);
    write_series(output, "Давление на выходе", &stats->outlet_pressure, 3, config->unit_pressure);
    write_series(output, "Расход газа", &stats->flow, 1, config->unit_flow);
    write_series(output, "Температура газа", &stats->temperature, 1, config->unit_temperature);
    write_series(output, "Загазованность", &stats->contamination, 2, config->unit_contamination);
    write_series(output, "Перепад на фильтре", &stats->filter_dp, 3, config->unit_filter_dp);

    (void)fprintf(output, "\n--- События ГРП и газоснабжения -------------------------------------\n");
    if (event_count == 0U) {
        (void)fprintf(output, "Событий нет.\n");
    } else {
        size_t index;
        (void)fprintf(output, "%-8s %12s  %-18s %-14s %s\n",
                      "ID", "t, с", "Тип", "Уровень", "Сообщение");
        for (index = 0U; index < event_count; ++index) {
            (void)fprintf(output, "%-8llu %12.3f  %-18s %-14s %s\n",
                          (unsigned long long)events[index].id,
                          events[index].timestamp_s,
                          grp_event_type_code(events[index].type),
                          grp_status_code(events[index].severity),
                          events[index].message);
        }
    }

    (void)fprintf(output, "\n====================================================================\n");
    (void)fprintf(output, "Конец отчёта\n");
    (void)fflush(output);

    if (ferror(output)) {
        grp_set_error(err, errsz, "Ошибка записи отчёта");
        return false;
    }
    return true;
}

bool grp_report_save(const GrpEngine *engine, const char *path, char *err, size_t errsz)
{
    FILE *file;
    bool result;

    if (path == NULL || path[0] == '\0') {
        grp_set_error(err, errsz, "Не задан путь для сохранения отчёта");
        return false;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        grp_set_error(err, errsz, "Не удалось открыть файл отчёта '%s': %s",
                      path, strerror(errno));
        return false;
    }

    result = grp_report_write(engine, file, err, errsz);
    if (fclose(file) != 0 && result) {
        grp_set_error(err, errsz, "Не удалось закрыть файл отчёта '%s'", path);
        result = false;
    }
    return result;
}
`````

## src/source.c

`````c
/**
 * @file source.c
 * @brief Фабрика источников и общие операции интерфейса.
 */
#include "grp/source.h"

#include "grp/util.h"

const char *grp_source_kind_name(GrpSourceKind kind)
{
    switch (kind) {
    case GRP_SOURCE_SIMULATION:
        return "simulation";
    case GRP_SOURCE_FILE:
        return "file";
    default:
        return "unknown";
    }
}

const char *grp_source_name(const GrpReadingSource *source)
{
    if (source == NULL || source->ops == NULL || source->ops->name == NULL) {
        return "неизвестный источник";
    }
    return source->ops->name;
}

GrpSourceResult grp_source_next(GrpReadingSource *source, GrpReading *out,
                                char *err, size_t errsz)
{
    if (source == NULL || source->ops == NULL || source->ops->next == NULL) {
        grp_set_error(err, errsz, "Источник измерений не инициализирован");
        return GRP_SOURCE_ERROR;
    }
    return source->ops->next(source, out, err, errsz);
}

void grp_source_destroy(GrpReadingSource *source)
{
    if (source == NULL) {
        return;
    }
    if (source->ops != NULL && source->ops->destroy != NULL) {
        source->ops->destroy(source);
    }
}

GrpReadingSource *grp_source_factory_create(GrpSourceKind kind,
                                            const GrpConfig *config,
                                            GrpSimProfile profile,
                                            const char *path,
                                            char *err, size_t errsz)
{
    switch (kind) {
    case GRP_SOURCE_SIMULATION:
        return grp_source_create_simulation(config, profile, err, errsz);
    case GRP_SOURCE_FILE:
        return grp_source_create_file(path, err, errsz);
    default:
        grp_set_error(err, errsz, "Неизвестный вид источника измерений");
        return NULL;
    }
}
`````

## src/source_file.c

`````c
/**
 * @file source_file.c
 * @brief Адаптер CSV-журнала измерений к интерфейсу GrpReadingSource.
 *
 * Формат строки (девять полей, разделитель — запятая):
 * timestamp_s, pressure_in_mpa, pressure_out_mpa, flow_m3h,
 * temperature_c, contamination_pct, filter_dp_kpa, regulator, safety_valve
 */
#include "grp/source.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/util.h"

#define GRP_CSV_LINE_MAX 1024U
#define GRP_CSV_FIELDS 9U

typedef struct GrpFileImpl {
    FILE *file;
    unsigned long line_number;
    bool header_checked;
    bool bom_checked;
} GrpFileImpl;

static size_t split_fields(char *line, char **fields, size_t capacity)
{
    size_t count = 0U;
    char *cursor = line;

    fields[count++] = cursor;
    while (*cursor != '\0') {
        if (*cursor == ',') {
            *cursor = '\0';
            if (count >= capacity) {
                return count + 1U;
            }
            fields[count++] = cursor + 1;
        }
        ++cursor;
    }
    return count;
}

static bool is_header(const char *field)
{
    return grp_str_ieq(field, "timestamp") || grp_str_ieq(field, "timestamp_s") ||
           grp_str_ieq(field, "time") || grp_str_ieq(field, "time_s");
}

static GrpSourceResult file_parse_line(char *line, unsigned long line_number,
                                       GrpReading *out, char *err, size_t errsz)
{
    char *fields[GRP_CSV_FIELDS + 1U];
    size_t count;
    size_t index;
    double values[7];
    GrpRegulatorState regulator;
    bool valve;

    count = split_fields(line, fields, GRP_CSV_FIELDS + 1U);
    if (count != GRP_CSV_FIELDS) {
        grp_set_error(err, errsz,
                      "Строка %lu: ожидается %u полей, найдено %lu",
                      line_number, (unsigned)GRP_CSV_FIELDS, (unsigned long)count);
        return GRP_SOURCE_ERROR;
    }

    for (index = 0U; index < GRP_CSV_FIELDS; ++index) {
        fields[index] = grp_trim(fields[index]);
    }

    for (index = 0U; index < 7U; ++index) {
        if (!grp_parse_double(fields[index], &values[index])) {
            grp_set_error(err, errsz, "Строка %lu: поле %lu не является числом ('%s')",
                          line_number, (unsigned long)(index + 1U), fields[index]);
            return GRP_SOURCE_ERROR;
        }
    }

    if (!grp_regulator_parse(fields[7], &regulator)) {
        grp_set_error(err, errsz,
                      "Строка %lu: неизвестное состояние регулятора '%s'",
                      line_number, fields[7]);
        return GRP_SOURCE_ERROR;
    }
    if (!grp_parse_bool(fields[8], &valve)) {
        grp_set_error(err, errsz,
                      "Строка %lu: некорректный признак предохранительного клапана '%s'",
                      line_number, fields[8]);
        return GRP_SOURCE_ERROR;
    }

    if (values[0] < 0.0) {
        grp_set_error(err, errsz, "Строка %lu: время не может быть отрицательным", line_number);
        return GRP_SOURCE_ERROR;
    }
    if (values[3] < 0.0) {
        grp_set_error(err, errsz, "Строка %lu: расход не может быть отрицательным", line_number);
        return GRP_SOURCE_ERROR;
    }
    if (values[5] < 0.0 || values[5] > 100.0) {
        grp_set_error(err, errsz, "Строка %lu: загазованность должна быть в диапазоне 0..100 %% НКПР",
                      line_number);
        return GRP_SOURCE_ERROR;
    }
    if (values[6] < 0.0) {
        grp_set_error(err, errsz, "Строка %lu: перепад давления на фильтре не может быть отрицательным",
                      line_number);
        return GRP_SOURCE_ERROR;
    }

    out->timestamp_s = values[0];
    out->pressure_in_mpa = values[1];
    out->pressure_out_mpa = values[2];
    out->flow_m3h = values[3];
    out->temperature_c = values[4];
    out->contamination_pct = values[5];
    out->filter_dp_kpa = values[6];
    out->regulator = regulator;
    out->safety_valve_tripped = valve;
    return GRP_SOURCE_OK;
}

static GrpSourceResult file_next(GrpReadingSource *source, GrpReading *out,
                                 char *err, size_t errsz)
{
    GrpFileImpl *impl;
    char line[GRP_CSV_LINE_MAX];

    if (source == NULL || source->impl == NULL || out == NULL) {
        grp_set_error(err, errsz, "Некорректный вызов файлового источника");
        return GRP_SOURCE_ERROR;
    }
    impl = (GrpFileImpl *)source->impl;

    while (fgets(line, (int)sizeof(line), impl->file) != NULL) {
        char *trimmed;

        ++impl->line_number;
        if (!strchr(line, '\n') && !feof(impl->file)) {
            grp_set_error(err, errsz, "Строка %lu: слишком длинная запись CSV",
                          impl->line_number);
            return GRP_SOURCE_ERROR;
        }

        if (!impl->bom_checked) {
            if (strncmp(line, "\xEF\xBB\xBF", 3U) == 0) {
                memmove(line, line + 3, strlen(line + 3) + 1U);
            }
            impl->bom_checked = true;
        }

        (void)grp_trim(line);
        trimmed = line;
        if (trimmed[0] == '\0' || trimmed[0] == '#' || trimmed[0] == ';') {
            continue;
        }

        if (!impl->header_checked) {
            char *comma = strchr(trimmed, ',');
            bool header;

            if (comma != NULL) {
                *comma = '\0';
            }
            header = is_header(trimmed);
            if (comma != NULL) {
                *comma = ',';
            }
            impl->header_checked = true;
            if (header) {
                continue;
            }
        }

        return file_parse_line(trimmed, impl->line_number, out, err, errsz);
    }

    if (ferror(impl->file)) {
        grp_set_error(err, errsz, "Ошибка чтения CSV-файла");
        return GRP_SOURCE_ERROR;
    }
    return GRP_SOURCE_EOF;
}

static void file_destroy(GrpReadingSource *source)
{
    GrpFileImpl *impl;

    if (source == NULL) {
        return;
    }
    impl = (GrpFileImpl *)source->impl;
    if (impl != NULL) {
        if (impl->file != NULL) {
            fclose(impl->file);
        }
        free(impl);
    }
    source->impl = NULL;
    free(source);
}

static const GrpReadingSourceOps g_file_ops = {
    "CSV-журнал",
    file_next,
    file_destroy
};

GrpReadingSource *grp_source_create_file(const char *path, char *err, size_t errsz)
{
    GrpReadingSource *source;
    GrpFileImpl *impl;
    FILE *file;

    if (path == NULL || path[0] == '\0') {
        grp_set_error(err, errsz, "Не задан путь к CSV-журналу");
        return NULL;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        grp_set_error(err, errsz, "Не удалось открыть CSV-журнал '%s': %s",
                      path, strerror(errno));
        return NULL;
    }

    source = (GrpReadingSource *)calloc(1U, sizeof(*source));
    impl = (GrpFileImpl *)calloc(1U, sizeof(*impl));
    if (source == NULL || impl == NULL) {
        fclose(file);
        free(source);
        free(impl);
        grp_set_error(err, errsz, "Недостаточно памяти для файлового источника");
        return NULL;
    }

    impl->file = file;
    impl->line_number = 0UL;
    impl->header_checked = false;
    impl->bom_checked = false;

    source->ops = &g_file_ops;
    source->impl = impl;
    return source;
}
`````

## src/source_sim.c

`````c
/**
 * @file source_sim.c
 * @brief Имитационный источник измерений: Strategy и Factory Method.
 */
#include "grp/source.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "grp/util.h"

typedef struct GrpSimStrategy GrpSimStrategy;

/** Сигнатура стратегии формирования одного измерения. */
typedef void (*GrpSimGenerateFn)(GrpSimStrategy *strategy, GrpReading *out);

/** Контекст паттерна Strategy: выбранный профиль и состояние генератора. */
struct GrpSimStrategy {
    const char *name;
    GrpSimGenerateFn generate;
    uint32_t rng_state;
    double timestamp_s;
    double interval_s;
    double setpoint_out_mpa;
    uint64_t sample_index;
};

/** Реализация источника-имитатора. */
typedef struct GrpSimImpl {
    GrpSimStrategy strategy;
} GrpSimImpl;

/**
 * Генератор псевдослучайных чисел xorshift32.
 * Детерминирован для заданного seed и не зависит от платформы.
 */
static double sim_uniform(GrpSimStrategy *strategy)
{
    uint32_t x = strategy->rng_state;

    if (x == 0U) {
        x = 0x9E3779B9U;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    strategy->rng_state = x;
    return (double)(x >> 8) / 16777216.0;
}

static void sim_fill_normal(GrpSimStrategy *strategy, GrpReading *out)
{
    out->pressure_in_mpa = 0.46 + 0.06 * sim_uniform(strategy);
    out->pressure_out_mpa = strategy->setpoint_out_mpa * (0.990 + 0.020 * sim_uniform(strategy));
    out->flow_m3h = 1050.0 + 300.0 * sim_uniform(strategy);
    out->temperature_c = 10.0 + 12.0 * sim_uniform(strategy);
    out->contamination_pct = 1.5 + 3.5 * sim_uniform(strategy);
    out->filter_dp_kpa = 1.5 + 2.5 * sim_uniform(strategy);
    out->regulator = GRP_REGULATOR_WORKING;
    out->safety_valve_tripped = false;
}

static void sim_finish(GrpSimStrategy *strategy, GrpReading *out)
{
    out->timestamp_s = strategy->timestamp_s;
    strategy->sample_index += 1U;
    strategy->timestamp_s += strategy->interval_s;
}

static void sim_generate_normal(GrpSimStrategy *strategy, GrpReading *out)
{
    sim_fill_normal(strategy, out);
    sim_finish(strategy, out);
}

static void sim_generate_warning(GrpSimStrategy *strategy, GrpReading *out)
{
    uint64_t phase = strategy->sample_index % 5U;

    sim_fill_normal(strategy, out);
    switch (phase) {
    case 0U:
        out->pressure_in_mpa = 0.25 + 0.03 * sim_uniform(strategy);
        break;
    case 1U:
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.12 + 0.05 * sim_uniform(strategy));
        break;
    case 2U:
        out->filter_dp_kpa = 7.0 + 2.5 * sim_uniform(strategy);
        break;
    case 3U:
        out->contamination_pct = 12.0 + 6.0 * sim_uniform(strategy);
        break;
    default:
        out->pressure_in_mpa = 0.62 + 0.05 * sim_uniform(strategy);
        break;
    }
    sim_finish(strategy, out);
}

static void sim_generate_emergency(GrpSimStrategy *strategy, GrpReading *out)
{
    uint64_t phase = strategy->sample_index % 4U;

    sim_fill_normal(strategy, out);
    switch (phase) {
    case 0U:
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.25 + 0.10 * sim_uniform(strategy));
        break;
    case 1U:
        out->contamination_pct = 22.0 + 8.0 * sim_uniform(strategy);
        out->safety_valve_tripped = true;
        break;
    case 2U:
        out->regulator = GRP_REGULATOR_FAILED;
        break;
    default:
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.30 + 0.10 * sim_uniform(strategy));
        out->contamination_pct = 24.0 + 6.0 * sim_uniform(strategy);
        out->safety_valve_tripped = true;
        break;
    }
    sim_finish(strategy, out);
}

/**
 * Сценарий mixed: норма -> резерв -> предупреждения -> аварии -> восстановление.
 * Период сценария — 24 измерения.
 */
static void sim_generate_mixed(GrpSimStrategy *strategy, GrpReading *out)
{
    uint64_t phase = strategy->sample_index % 24U;

    sim_fill_normal(strategy, out);
    if (phase >= 4U && phase <= 6U) {
        out->regulator = GRP_REGULATOR_RESERVE;
    } else if (phase >= 7U && phase <= 9U) {
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.13 + 0.04 * sim_uniform(strategy));
    } else if (phase >= 10U && phase <= 11U) {
        out->filter_dp_kpa = 7.5 + 2.0 * sim_uniform(strategy);
    } else if (phase >= 12U && phase <= 13U) {
        out->pressure_in_mpa = 0.25 + 0.03 * sim_uniform(strategy);
    } else if (phase >= 14U && phase <= 15U) {
        out->contamination_pct = 12.0 + 6.0 * sim_uniform(strategy);
    } else if (phase >= 16U && phase <= 17U) {
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.25 + 0.08 * sim_uniform(strategy));
        out->safety_valve_tripped = true;
    } else if (phase >= 18U && phase <= 19U) {
        out->contamination_pct = 23.0 + 6.0 * sim_uniform(strategy);
        out->safety_valve_tripped = true;
    } else if (phase >= 20U && phase <= 21U) {
        out->regulator = GRP_REGULATOR_FAILED;
    }
    sim_finish(strategy, out);
}

static GrpSourceResult sim_next(GrpReadingSource *source, GrpReading *out,
                                char *err, size_t errsz)
{
    GrpSimImpl *impl;
    GrpSimStrategy *strategy;

    if (source == NULL || source->impl == NULL || out == NULL) {
        grp_set_error(err, errsz, "Некорректный вызов имитационного источника");
        return GRP_SOURCE_ERROR;
    }

    impl = (GrpSimImpl *)source->impl;
    strategy = &impl->strategy;
    if (strategy->generate == NULL) {
        grp_set_error(err, errsz, "Стратегия имитации не инициализирована");
        return GRP_SOURCE_ERROR;
    }
    strategy->generate(strategy, out);
    return GRP_SOURCE_OK;
}

static void sim_destroy(GrpReadingSource *source)
{
    if (source == NULL) {
        return;
    }
    free(source->impl);
    source->impl = NULL;
    free(source);
}

static const GrpReadingSourceOps g_sim_ops = {
    "имитатор (PRNG)",
    sim_next,
    sim_destroy
};

GrpReadingSource *grp_source_create_simulation(const GrpConfig *config,
                                               GrpSimProfile profile,
                                               char *err, size_t errsz)
{
    GrpReadingSource *source;
    GrpSimImpl *impl;
    GrpSimStrategy *strategy;

    if (config == NULL) {
        grp_set_error(err, errsz, "Для имитации не задана конфигурация");
        return NULL;
    }
    if (profile < GRP_PROFILE_NORMAL || profile > GRP_PROFILE_MIXED) {
        grp_set_error(err, errsz, "Неизвестный профиль имитации");
        return NULL;
    }

    source = (GrpReadingSource *)calloc(1U, sizeof(*source));
    impl = (GrpSimImpl *)calloc(1U, sizeof(*impl));
    if (source == NULL || impl == NULL) {
        free(source);
        free(impl);
        grp_set_error(err, errsz, "Недостаточно памяти для создания имитационного источника");
        return NULL;
    }

    strategy = &impl->strategy;
    strategy->rng_state = config->seed != 0U ? config->seed : 0x9E3779B9U;
    strategy->timestamp_s = 0.0;
    strategy->interval_s = config->interval_s;
    strategy->setpoint_out_mpa = config->setpoint_out_mpa;
    strategy->sample_index = 0U;
    strategy->name = grp_profile_name(profile);

    switch (profile) {
    case GRP_PROFILE_NORMAL:
        strategy->generate = sim_generate_normal;
        break;
    case GRP_PROFILE_WARNING:
        strategy->generate = sim_generate_warning;
        break;
    case GRP_PROFILE_EMERGENCY:
        strategy->generate = sim_generate_emergency;
        break;
    case GRP_PROFILE_MIXED:
    default:
        strategy->generate = sim_generate_mixed;
        break;
    }

    source->ops = &g_sim_ops;
    source->impl = impl;
    return source;
}
`````

## src/stats.c

`````c
/**
 * @file stats.c
 * @brief Реализация накопления статистики.
 */
#include "grp/stats.h"

#include <string.h>

static void series_add(GrpSeriesStats *series, double value)
{
    if (series->count == 0U) {
        series->minimum = value;
        series->maximum = value;
    } else {
        if (value < series->minimum) {
            series->minimum = value;
        }
        if (value > series->maximum) {
            series->maximum = value;
        }
    }
    series->sum += value;
    series->count += 1U;
}

void grp_stats_reset(GrpStatistics *stats)
{
    if (stats != NULL) {
        memset(stats, 0, sizeof(*stats));
    }
}

void grp_stats_add(GrpStatistics *stats, const GrpReading *reading,
                   const GrpReading *previous, bool has_previous)
{
    if (stats == NULL || reading == NULL) {
        return;
    }

    if (stats->sample_count == 0U) {
        stats->first_timestamp_s = reading->timestamp_s;
    }
    stats->last_timestamp_s = reading->timestamp_s;

    if (has_previous && previous != NULL) {
        double delta_s = reading->timestamp_s - previous->timestamp_s;
        if (delta_s > 0.0) {
            stats->total_volume_m3 +=
                (previous->flow_m3h + reading->flow_m3h) * 0.5 * delta_s / 3600.0;
        }
    }

    series_add(&stats->inlet_pressure, reading->pressure_in_mpa);
    series_add(&stats->outlet_pressure, reading->pressure_out_mpa);
    series_add(&stats->flow, reading->flow_m3h);
    series_add(&stats->temperature, reading->temperature_c);
    series_add(&stats->contamination, reading->contamination_pct);
    series_add(&stats->filter_dp, reading->filter_dp_kpa);
    stats->sample_count += 1U;
}

double grp_series_average(const GrpSeriesStats *series)
{
    if (series == NULL || series->count == 0U) {
        return 0.0;
    }
    return series->sum / (double)series->count;
}

double grp_stats_duration_seconds(const GrpStatistics *stats)
{
    double duration;

    if (stats == NULL || stats->sample_count == 0U) {
        return 0.0;
    }
    duration = stats->last_timestamp_s - stats->first_timestamp_s;
    return duration > 0.0 ? duration : 0.0;
}
`````

## src/types.c

`````c
/**
 * @file types.c
 * @brief Строковые представления и разбор перечислений предметной области.
 */
#include "grp/types.h"
#include "grp/util.h"

#include <string.h>

const char *grp_status_name(GrpStatus status)
{
    switch (status) {
    case GRP_STATUS_NORMAL:
        return "НОРМА";
    case GRP_STATUS_WARNING:
        return "ПРЕДУПРЕЖДЕНИЕ";
    case GRP_STATUS_ALARM:
        return "АВАРИЯ";
    default:
        return "НЕИЗВЕСТНО";
    }
}

const char *grp_status_code(GrpStatus status)
{
    switch (status) {
    case GRP_STATUS_NORMAL:
        return "NORMAL";
    case GRP_STATUS_WARNING:
        return "WARNING";
    case GRP_STATUS_ALARM:
        return "ALARM";
    default:
        return "UNKNOWN";
    }
}

const char *grp_regulator_name(GrpRegulatorState state)
{
    switch (state) {
    case GRP_REGULATOR_WORKING:
        return "рабочая";
    case GRP_REGULATOR_RESERVE:
        return "резервная";
    case GRP_REGULATOR_FAILED:
        return "отказ";
    default:
        return "неизвестно";
    }
}

const char *grp_regulator_code(GrpRegulatorState state)
{
    switch (state) {
    case GRP_REGULATOR_WORKING:
        return "working";
    case GRP_REGULATOR_RESERVE:
        return "reserve";
    case GRP_REGULATOR_FAILED:
        return "failed";
    default:
        return "unknown";
    }
}

bool grp_regulator_parse(const char *text, GrpRegulatorState *out)
{
    if (text == NULL || out == NULL) {
        return false;
    }

    if (grp_str_ieq(text, "working") || strcmp(text, "рабочая") == 0 || strcmp(text, "0") == 0) {
        *out = GRP_REGULATOR_WORKING;
        return true;
    }
    if (grp_str_ieq(text, "reserve") || strcmp(text, "резервная") == 0 || strcmp(text, "1") == 0) {
        *out = GRP_REGULATOR_RESERVE;
        return true;
    }
    if (grp_str_ieq(text, "failed") || strcmp(text, "отказ") == 0 || strcmp(text, "2") == 0) {
        *out = GRP_REGULATOR_FAILED;
        return true;
    }
    return false;
}

const char *grp_sensor_name(GrpSensorId sensor)
{
    switch (sensor) {
    case GRP_SENSOR_PRESSURE_IN:
        return "Давление на входе";
    case GRP_SENSOR_PRESSURE_OUT:
        return "Давление на выходе";
    case GRP_SENSOR_FLOW:
        return "Расход газа";
    case GRP_SENSOR_TEMPERATURE:
        return "Температура газа";
    case GRP_SENSOR_CONTAMINATION:
        return "Загазованность";
    case GRP_SENSOR_FILTER_DP:
        return "Перепад давления на фильтре";
    case GRP_SENSOR_REGULATOR:
        return "Регулятор давления";
    case GRP_SENSOR_SAFETY_VALVE:
        return "Предохранительный клапан";
    case GRP_SENSOR_COUNT:
    default:
        return "Неизвестный параметр";
    }
}

const char *grp_profile_name(GrpSimProfile profile)
{
    switch (profile) {
    case GRP_PROFILE_NORMAL:
        return "normal";
    case GRP_PROFILE_WARNING:
        return "warning";
    case GRP_PROFILE_EMERGENCY:
        return "emergency";
    case GRP_PROFILE_MIXED:
        return "mixed";
    default:
        return "unknown";
    }
}

bool grp_profile_parse(const char *text, GrpSimProfile *out)
{
    if (text == NULL || out == NULL) {
        return false;
    }

    if (grp_str_ieq(text, "normal")) {
        *out = GRP_PROFILE_NORMAL;
        return true;
    }
    if (grp_str_ieq(text, "warning")) {
        *out = GRP_PROFILE_WARNING;
        return true;
    }
    if (grp_str_ieq(text, "emergency")) {
        *out = GRP_PROFILE_EMERGENCY;
        return true;
    }
    if (grp_str_ieq(text, "mixed")) {
        *out = GRP_PROFILE_MIXED;
        return true;
    }
    return false;
}
`````

## src/util.c

`````c
/**
 * @file util.c
 * @brief Реализация вспомогательных функций разбора.
 */
#include "grp/util.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void grp_set_error(char *err, size_t errsz, const char *format, ...)
{
    va_list args;

    if (err == NULL || errsz == 0) {
        return;
    }

    va_start(args, format);
    (void)vsnprintf(err, errsz, format, args);
    va_end(args);
}

char *grp_trim(char *text)
{
    char *start;
    char *end;

    if (text == NULL) {
        return NULL;
    }

    start = text;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }

    if (*start == '\0') {
        if (start != text) {
            memmove(text, start, 1);
        }
        return text;
    }

    end = start + strlen(start);
    while (end > start && isspace((unsigned char)end[-1])) {
        --end;
    }
    *end = '\0';

    if (start != text) {
        memmove(text, start, (size_t)(end - start) + 1U);
    }
    return text;
}

bool grp_str_ieq(const char *left, const char *right)
{
    unsigned char a;
    unsigned char b;

    if (left == NULL || right == NULL) {
        return false;
    }

    while (*left != '\0' && *right != '\0') {
        a = (unsigned char)tolower((unsigned char)*left);
        b = (unsigned char)tolower((unsigned char)*right);
        if (a != b) {
            return false;
        }
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

bool grp_parse_double(const char *text, double *out)
{
    char *end = NULL;
    double value;

    if (text == NULL || out == NULL || *text == '\0') {
        return false;
    }

    errno = 0;
    value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(value)) {
        return false;
    }
    *out = value;
    return true;
}

bool grp_parse_u32(const char *text, uint32_t *out)
{
    char *end = NULL;
    unsigned long long value;

    if (text == NULL || out == NULL || *text == '\0' || *text == '-') {
        return false;
    }

    errno = 0;
    value = strtoull(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || value > UINT32_MAX) {
        return false;
    }
    *out = (uint32_t)value;
    return true;
}

bool grp_parse_size(const char *text, size_t *out)
{
    char *end = NULL;
    unsigned long long value;

    if (text == NULL || out == NULL || *text == '\0' || *text == '-') {
        return false;
    }

    errno = 0;
    value = strtoull(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || value > (unsigned long long)SIZE_MAX) {
        return false;
    }
    *out = (size_t)value;
    return true;
}

bool grp_parse_bool(const char *text, bool *out)
{
    if (text == NULL || out == NULL) {
        return false;
    }

    if (grp_str_ieq(text, "true") || grp_str_ieq(text, "1") ||
        grp_str_ieq(text, "yes") || grp_str_ieq(text, "on") ||
        strcmp(text, "да") == 0) {
        *out = true;
        return true;
    }
    if (grp_str_ieq(text, "false") || grp_str_ieq(text, "0") ||
        grp_str_ieq(text, "no") || grp_str_ieq(text, "off") ||
        strcmp(text, "нет") == 0) {
        *out = false;
        return true;
    }
    return false;
}
`````

## tests/test_classifier.cpp

`````cpp
#include "grp/classifier.h"
#include "test_support.h"

#include <cmath>
#include <string>

namespace {

GrpEvaluation evaluate(const GrpConfig &config, const GrpReading &reading)
{
    GrpEvaluation evaluation{};
    grp_classify_reading(&config, &reading, &evaluation);
    return evaluation;
}

} // namespace

TEST(ClassifierTest, NormalReadingIsNormalAndSupplied)
{
    const GrpConfig config = grp_test::default_config();
    const GrpReading reading = grp_test::normal_reading();
    const GrpEvaluation evaluation = evaluate(config, reading);

    EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.overall);
    EXPECT_TRUE(evaluation.gas_supply_available);
    EXPECT_NEAR(0.0, evaluation.outlet_deviation_pct, 1e-9);
    for (int index = 0; index < static_cast<int>(GRP_SENSOR_COUNT); ++index) {
        EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.sensor[index]) << index;
    }
}

TEST(ClassifierTest, InletPressureBoundaries)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.pressure_in_mpa = 0.299;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.pressure_in_mpa = 0.300;
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);
    reading.pressure_in_mpa = 0.600;
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);
    reading.pressure_in_mpa = 0.601;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
}

TEST(ClassifierTest, OutletDeviationLevels)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.pressure_out_mpa = 0.300 * 1.099; // +9.9 %
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);

    reading.pressure_out_mpa = 0.300 * 0.88; // -12 %
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);

    reading.pressure_out_mpa = 0.300 * 1.15; // +15 %
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);

    reading.pressure_out_mpa = 0.300 * 1.21; // +21 %
    const GrpEvaluation alarm = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_ALARM, alarm.overall);
    EXPECT_EQ(GRP_STATUS_ALARM, alarm.sensor[GRP_SENSOR_PRESSURE_OUT]);
    EXPECT_NEAR(21.0, alarm.outlet_deviation_pct, 1e-6);
}

TEST(ClassifierTest, ContaminationThresholdsAreStrict)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.contamination_pct = 10.0;
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);
    reading.contamination_pct = 10.01;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.contamination_pct = 20.0;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.contamination_pct = 20.01;
    EXPECT_EQ(GRP_STATUS_ALARM, evaluate(config, reading).overall);
}

TEST(ClassifierTest, FilterAndRegulatorRules)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.filter_dp_kpa = 6.0;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.filter_dp_kpa = 2.4;

    reading.regulator = GRP_REGULATOR_RESERVE;
    GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.overall);
    EXPECT_TRUE(evaluation.gas_supply_available);
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.sensor[GRP_SENSOR_REGULATOR]);

    reading.regulator = GRP_REGULATOR_FAILED;
    evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.overall);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.sensor[GRP_SENSOR_REGULATOR]);
    EXPECT_FALSE(evaluation.gas_supply_available);
}

TEST(ClassifierTest, SafetyValveTriggersAlarmAndCutsSupply)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();
    reading.safety_valve_tripped = true;

    const GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.overall);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.sensor[GRP_SENSOR_SAFETY_VALVE]);
    EXPECT_FALSE(evaluation.gas_supply_available);
}

TEST(ClassifierTest, OptionalFlowAndTemperatureBounds)
{
    GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();
    reading.flow_m3h = 4000.0;
    reading.temperature_c = 80.0;

    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);

    config.flow_warn_enabled = true;
    config.flow_warn_low_m3h = 100.0;
    config.flow_warn_high_m3h = 2000.0;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);

    config.temperature_warn_enabled = true;
    config.temperature_warn_low_c = 0.0;
    config.temperature_warn_high_c = 60.0;
    const GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_FLOW]);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_TEMPERATURE]);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.overall);
}

TEST(ClassifierTest, OverallSeverityIsMaximumOverSensors)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();
    reading.pressure_in_mpa = 0.2;       // warning
    reading.contamination_pct = 25.0;    // alarm
    reading.filter_dp_kpa = 8.0;         // warning

    const GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_PRESSURE_IN]);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_FILTER_DP]);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.sensor[GRP_SENSOR_CONTAMINATION]);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.overall);
}

TEST(ClassifierTest, FormatsValuesWithConfiguredUnits)
{
    const GrpConfig config = grp_test::default_config();
    const GrpReading reading = grp_test::normal_reading();
    char buffer[128] = {};

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_PRESSURE_OUT, buffer, sizeof(buffer));
    EXPECT_STREQ("0.300 МПа", buffer);

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_FLOW, buffer, sizeof(buffer));
    EXPECT_STREQ("1200.0 м³/ч", buffer);

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_REGULATOR, buffer, sizeof(buffer));
    EXPECT_STREQ("рабочая", buffer);

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_SAFETY_VALVE, buffer, sizeof(buffer));
    EXPECT_STREQ("норма", buffer);
}
`````

## tests/test_commands.cpp

`````cpp
#include "grp/commands.h"
#include "test_support.h"

#include <cstdio>
#include <filesystem>
#include <string>

class CommandsTest : public ::testing::Test {
protected:
    GrpConfig config;
    GrpApplication *app = nullptr;
    GrpCommandRegistry *registry = nullptr;
    FILE *output = nullptr;

    void SetUp() override
    {
        char error[GRP_ERROR_SIZE] = {};
        config = grp_test::default_config();
        app = grp_app_create(&config, GRP_SOURCE_SIMULATION, nullptr,
                             GRP_PROFILE_MIXED, nullptr, error, sizeof(error));
        ASSERT_NE(nullptr, app) << error;
        output = std::tmpfile();
        ASSERT_NE(nullptr, output);
        app->out = output;
        registry = grp_command_registry_create();
        ASSERT_NE(nullptr, registry);
    }

    void TearDown() override
    {
        grp_command_registry_destroy(registry);
        grp_app_destroy(app);
        if (output != nullptr) {
            std::fclose(output);
        }
    }

    GrpCommandStatus run(const std::string &line, std::string *error = nullptr)
    {
        char buffer[GRP_ERROR_SIZE] = {};
        const GrpCommandStatus status =
            grp_command_registry_execute(registry, app, line.c_str(), buffer, sizeof(buffer));
        if (error != nullptr) {
            *error = buffer;
        }
        return status;
    }
};

TEST_F(CommandsTest, RegistersExpectedCommandCount)
{
    EXPECT_EQ(8U, grp_command_registry_count(registry));
}

TEST_F(CommandsTest, ReadAndReportOperateOnApplication)
{
    EXPECT_EQ(GRP_COMMAND_OK, run("read 3"));
    EXPECT_EQ(3U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("read \"4\""));
    EXPECT_EQ(7U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("read"));
    EXPECT_EQ(31U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("status"));
    EXPECT_EQ(GRP_COMMAND_OK, run("stats"));
    EXPECT_EQ(GRP_COMMAND_OK, run("events 3"));
    EXPECT_EQ(GRP_COMMAND_OK, run("help"));
    EXPECT_EQ(GRP_COMMAND_OK, run("report"));

    const std::string text = grp_test::read_stream(output);
    EXPECT_NE(text.find("Прочитано измерений: 3"), std::string::npos);
    EXPECT_NE(text.find("Состояние ГРП:"), std::string::npos);
    EXPECT_NE(text.find("Суммарный расход газа:"), std::string::npos);
    EXPECT_NE(text.find("Доступные команды:"), std::string::npos);
    EXPECT_NE(text.find("ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА"), std::string::npos);
}

TEST_F(CommandsTest, ReportSavesFileAndHandlesQuotedPath)
{
    ASSERT_EQ(GRP_COMMAND_OK, run("read 5"));
    grp_test::TempFile file("report with spaces");
    const std::string line = "report \"" + file.path.string() + "\"";
    std::string error;

    EXPECT_EQ(GRP_COMMAND_OK, run(line, &error)) << error;
    EXPECT_TRUE(std::filesystem::exists(file.path));
    const std::string report = grp_test::read_text_file(file.path);
    EXPECT_NE(report.find("ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА"), std::string::npos);
    const std::string output_text = grp_test::read_stream(output);
    EXPECT_NE(output_text.find("Отчёт сохранён:"), std::string::npos);
}

TEST_F(CommandsTest, ResetClearsIntervalAndQuitStopsApplication)
{
    ASSERT_EQ(GRP_COMMAND_OK, run("read 8"));
    ASSERT_NE(0U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("reset"));
    EXPECT_EQ(0U, grp_engine_statistics(app->engine)->sample_count);
    EXPECT_EQ(0U, grp_engine_line_switch_count(app->engine));
    size_t event_count = 1U;
    (void)grp_engine_events(app->engine, &event_count);
    EXPECT_EQ(0U, event_count);
    EXPECT_TRUE(grp_engine_has_reading(app->engine));

    EXPECT_EQ(GRP_COMMAND_QUIT, run("quit"));
    EXPECT_FALSE(app->running);
}

TEST_F(CommandsTest, RejectsUnknownAndMalformedCommands)
{
    std::string error;

    EXPECT_EQ(GRP_COMMAND_ERROR, run("unknown", &error));
    EXPECT_NE(error.find("Неизвестная команда"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("read nope", &error));
    EXPECT_NE(error.find("Некорректное число"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("read 0", &error));
    EXPECT_NE(error.find("Некорректное число"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("events wrong", &error));
    EXPECT_NE(error.find("Некорректное число"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("\"unterminated", &error));
    EXPECT_NE(error.find("кавычка"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("read 1 2", &error));
    EXPECT_NE(error.find("Использование"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("help extra", &error));
    EXPECT_NE(error.find("Использование"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("quit extra", &error));
    EXPECT_NE(error.find("Использование"), std::string::npos);
    EXPECT_TRUE(app->running);
}

TEST_F(CommandsTest, IgnoresBlankInput)
{
    EXPECT_EQ(GRP_COMMAND_OK, run("   "));
    EXPECT_EQ(GRP_COMMAND_OK, run(""));
    EXPECT_EQ(0U, grp_engine_statistics(app->engine)->sample_count);
    EXPECT_TRUE(app->running);
}
`````

## tests/test_config.cpp

`````cpp
#include "grp/config.h"
#include "grp/util.h"
#include "test_support.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

TEST(ConfigTest, DefaultsAreValidAndMatchVariant)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_TRUE(grp_config_validate(&config, error, sizeof(error)));
    EXPECT_DOUBLE_EQ(0.300, config.setpoint_out_mpa);
    EXPECT_DOUBLE_EQ(0.300, config.inlet_warn_low_mpa);
    EXPECT_DOUBLE_EQ(0.600, config.inlet_warn_high_mpa);
    EXPECT_DOUBLE_EQ(10.0, config.outlet_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.outlet_alarm_pct);
    EXPECT_DOUBLE_EQ(10.0, config.contamination_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.contamination_alarm_pct);
    EXPECT_DOUBLE_EQ(6.0, config.filter_warn_kpa);
    EXPECT_STREQ("МПа", config.unit_pressure);
    EXPECT_STREQ("м³/ч", config.unit_flow);
    EXPECT_STREQ("°C", config.unit_temperature);
    EXPECT_STREQ("% НКПР", config.unit_contamination);
    EXPECT_STREQ("кПа", config.unit_filter_dp);
    EXPECT_EQ(GRP_PROFILE_MIXED, config.default_profile);
}

TEST(ConfigTest, ApplyKnownValues)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    ASSERT_TRUE(grp_config_apply_value(&config, "setpoint_out_mpa", "0.42", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "outlet_warn_pct", "8.5", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "flow_warn_enabled", "true", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "flow_warn_high_m3h", "2500", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "temperature_warn_enabled", "1", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "seed", "777", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "interval_s", "2.5", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "profile", "emergency", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "unit_pressure", "бар", error, sizeof(error)));
    ASSERT_TRUE(grp_config_validate(&config, error, sizeof(error)));

    EXPECT_DOUBLE_EQ(0.42, config.setpoint_out_mpa);
    EXPECT_DOUBLE_EQ(8.5, config.outlet_warn_pct);
    EXPECT_TRUE(config.flow_warn_enabled);
    EXPECT_DOUBLE_EQ(2500.0, config.flow_warn_high_m3h);
    EXPECT_TRUE(config.temperature_warn_enabled);
    EXPECT_EQ(777U, config.seed);
    EXPECT_DOUBLE_EQ(2.5, config.interval_s);
    EXPECT_EQ(GRP_PROFILE_EMERGENCY, config.default_profile);
    EXPECT_STREQ("бар", config.unit_pressure);
}

TEST(ConfigTest, RejectsUnknownKeysAndMalformedValues)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_config_apply_value(&config, "unknown_key", "1", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("Неизвестный параметр"), std::string::npos);

    error[0] = '\0';
    EXPECT_FALSE(grp_config_apply_value(&config, "outlet_warn_pct", "ten", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("Недопустимое"), std::string::npos);

    error[0] = '\0';
    EXPECT_FALSE(grp_config_apply_value(&config, "flow_warn_enabled", "maybe", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("логическое"), std::string::npos);

    error[0] = '\0';
    EXPECT_FALSE(grp_config_apply_value(&config, "profile", "random", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("профиль"), std::string::npos);
}

TEST(ConfigTest, RejectsInvalidThresholdRanges)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    config.outlet_warn_pct = 25.0;
    config.outlet_alarm_pct = 20.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("выходного давления"), std::string::npos);

    config = grp_test::default_config();
    config.contamination_alarm_pct = 150.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));

    config = grp_test::default_config();
    config.flow_warn_enabled = true;
    config.flow_warn_low_m3h = 200.0;
    config.flow_warn_high_m3h = 100.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));

    config = grp_test::default_config();
    config.interval_s = 0.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));
}

TEST(ConfigTest, LoadsRepositoryConfiguration)
{
    const std::filesystem::path path =
        std::filesystem::path(GRP_TEST_SOURCE_DIR) / "config" / "grp.conf";
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    ASSERT_TRUE(grp_config_load(path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_DOUBLE_EQ(0.300, config.setpoint_out_mpa);
    EXPECT_DOUBLE_EQ(0.300, config.inlet_warn_low_mpa);
    EXPECT_DOUBLE_EQ(0.600, config.inlet_warn_high_mpa);
    EXPECT_DOUBLE_EQ(10.0, config.outlet_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.outlet_alarm_pct);
    EXPECT_DOUBLE_EQ(10.0, config.contamination_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.contamination_alarm_pct);
    EXPECT_DOUBLE_EQ(6.0, config.filter_warn_kpa);
    EXPECT_FALSE(config.flow_warn_enabled);
    EXPECT_FALSE(config.temperature_warn_enabled);
    EXPECT_EQ(24U, config.default_cycles);
    EXPECT_EQ(GRP_PROFILE_MIXED, config.default_profile);
    EXPECT_STREQ("% НКПР", config.unit_contamination);
}

TEST(ConfigTest, ReportsFileAndLineForInvalidConfiguration)
{
    grp_test::TempFile file("bad_config.conf");
    grp_test::write_text_file(file.path,
                              "[thresholds]\n"
                              "outlet_warn_pct = not-a-number\n");
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    const std::string message(error);
    EXPECT_NE(message.find(":2:"), std::string::npos);
    EXPECT_NE(message.find("Недопустимое"), std::string::npos);
}

TEST(ConfigTest, RejectsUnknownSectionAndMissingEquals)
{
    grp_test::TempFile file("bad_section.conf");
    grp_test::write_text_file(file.path, "[unknown]\nsetpoint_out_mpa=0.3\n");
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("неизвестная секция"), std::string::npos);

    grp_test::write_text_file(file.path, "[grp]\nsetpoint_out_mpa 0.3\n");
    EXPECT_FALSE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("key=value"), std::string::npos);
}

TEST(ConfigTest, ParsesOptionalBoundsAndComments)
{
    grp_test::TempFile file("optional.conf");
    grp_test::write_text_file(file.path,
                              "# comment\n"
                              "[thresholds]\n"
                              "flow_warn_enabled=true  # inline comment\n"
                              "flow_warn_low_m3h=100\n"
                              "flow_warn_high_m3h=3000\n"
                              "temperature_warn_enabled=true\n"
                              "temperature_warn_low_c=-20\n"
                              "temperature_warn_high_c=60\n"
                              "[units]\n"
                              "unit_flow=м3/ч\n");
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    ASSERT_TRUE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_TRUE(config.flow_warn_enabled);
    EXPECT_DOUBLE_EQ(3000.0, config.flow_warn_high_m3h);
    EXPECT_TRUE(config.temperature_warn_enabled);
    EXPECT_DOUBLE_EQ(-20.0, config.temperature_warn_low_c);
    EXPECT_STREQ("м3/ч", config.unit_flow);
}
`````

## tests/test_engine.cpp

`````cpp
#include "grp/engine.h"
#include "test_support.h"

#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace {

GrpReading warning_reading(double timestamp_s)
{
    GrpReading reading = grp_test::normal_reading(timestamp_s);
    reading.pressure_out_mpa = 0.300 * 1.15;
    return reading;
}

GrpReading alarm_reading(double timestamp_s)
{
    GrpReading reading = grp_test::normal_reading(timestamp_s);
    reading.pressure_out_mpa = 0.300 * 1.25;
    return reading;
}

} // namespace

class EngineTest : public ::testing::Test {
protected:
    GrpConfig config;
    GrpEventBus *bus = nullptr;
    grp_test::CaptureObserver observer;
    GrpEngine *engine = nullptr;

    void SetUp() override
    {
        char error[GRP_ERROR_SIZE] = {};
        config = grp_test::default_config();
        bus = grp_event_bus_create();
        ASSERT_NE(nullptr, bus);
        ASSERT_TRUE(grp_event_bus_subscribe(bus, &observer.base));
        engine = grp_engine_create(&config, bus, error, sizeof(error));
        ASSERT_NE(nullptr, engine) << error;
    }

    void TearDown() override
    {
        grp_engine_destroy(engine);
        grp_event_bus_destroy(bus);
    }

    void send(const GrpReading &reading)
    {
        char error[GRP_ERROR_SIZE] = {};
        ASSERT_TRUE(grp_engine_process(engine, &reading, error, sizeof(error))) << error;
    }
};

TEST_F(EngineTest, NormalReadingPublishesReadingEvent)
{
    send(grp_test::normal_reading(0.0));

    ASSERT_EQ(1U, observer.events.size());
    EXPECT_EQ(GRP_EVENT_READING, observer.events[0].type);
    EXPECT_EQ(GRP_STATUS_NORMAL, observer.events[0].severity);
    EXPECT_EQ(1U, observer.events[0].id);
    EXPECT_NE(std::string(observer.events[0].message).find("Pвх="), std::string::npos);
    EXPECT_NE(std::string(observer.events[0].message).find("состояние=НОРМА"), std::string::npos);
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
    EXPECT_TRUE(grp_engine_has_reading(engine));
    EXPECT_EQ(1U, grp_engine_statistics(engine)->sample_count);
}

TEST_F(EngineTest, ThresholdTransitionsPublishParameterAndStateEvents)
{
    send(grp_test::normal_reading(0.0));
    send(warning_reading(1.0));
    EXPECT_EQ(GRP_STATUS_WARNING, grp_engine_state(engine));
    EXPECT_EQ(4U, observer.events.size());

    send(alarm_reading(2.0));
    EXPECT_EQ(GRP_STATUS_ALARM, grp_engine_state(engine));
    EXPECT_EQ(7U, observer.events.size());

    send(grp_test::normal_reading(3.0));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
    EXPECT_EQ(10U, observer.events.size());

    EXPECT_EQ(4U, grp_test::count_events_of_type(observer.events, GRP_EVENT_READING));
    EXPECT_EQ(3U, grp_test::count_events_of_type(observer.events, GRP_EVENT_PARAM_CHANGE));
    EXPECT_EQ(3U, grp_test::count_events_of_type(observer.events, GRP_EVENT_STATE_CHANGE));

    for (std::size_t index = 0U; index < observer.events.size(); ++index) {
        EXPECT_EQ(index + 1U, observer.events[index].id);
    }
    EXPECT_EQ(2U, grp_engine_state_sample_count(engine, GRP_STATUS_NORMAL));
    EXPECT_EQ(1U, grp_engine_state_sample_count(engine, GRP_STATUS_WARNING));
    EXPECT_EQ(1U, grp_engine_state_sample_count(engine, GRP_STATUS_ALARM));
}

TEST_F(EngineTest, LineSwitchesOnlyCountWorkingReserveTransitions)
{
    GrpReading reading = grp_test::normal_reading(0.0);
    send(reading);

    reading = grp_test::normal_reading(1.0);
    reading.regulator = GRP_REGULATOR_RESERVE;
    send(reading);
    EXPECT_EQ(1U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));

    send(grp_test::normal_reading(2.0));
    EXPECT_EQ(2U, grp_engine_line_switch_count(engine));

    reading = grp_test::normal_reading(3.0);
    reading.regulator = GRP_REGULATOR_FAILED;
    send(reading);
    EXPECT_EQ(2U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(GRP_STATUS_ALARM, grp_engine_state(engine));

    reading = grp_test::normal_reading(4.0);
    reading.regulator = GRP_REGULATOR_RESERVE;
    send(reading);
    EXPECT_EQ(2U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));

    EXPECT_EQ(2U, grp_test::count_events_of_type(observer.events, GRP_EVENT_LINE_SWITCH));
}

TEST_F(EngineTest, InitialReserveIsNotCountedAsObservedSwitch)
{
    GrpReading reading = grp_test::normal_reading(0.0);
    reading.regulator = GRP_REGULATOR_RESERVE;

    send(reading);

    EXPECT_EQ(0U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(0U, grp_test::count_events_of_type(observer.events, GRP_EVENT_LINE_SWITCH));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
}

TEST_F(EngineTest, FailureAndValveEventsCutAndRestoreGasSupply)
{
    send(grp_test::normal_reading(0.0));

    GrpReading emergency = grp_test::normal_reading(1.0);
    emergency.regulator = GRP_REGULATOR_FAILED;
    emergency.safety_valve_tripped = true;
    send(emergency);

    EXPECT_EQ(GRP_STATUS_ALARM, grp_engine_state(engine));
    EXPECT_EQ(1U, grp_engine_gas_supply_interruptions(engine));
    EXPECT_FALSE(grp_engine_last_evaluation(engine)->gas_supply_available);
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_REGULATOR_FAILURE));
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_SAFETY_VALVE));
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_GAS_SUPPLY_LOST));

    const std::size_t events_after_emergency = observer.events.size();
    send(emergency);
    EXPECT_EQ(events_after_emergency + 1U, observer.events.size());
    EXPECT_EQ(GRP_EVENT_READING, observer.events.back().type);
    EXPECT_EQ(1U, grp_engine_gas_supply_interruptions(engine));

    send(grp_test::normal_reading(2.0));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
    EXPECT_EQ(1U, grp_engine_gas_supply_interruptions(engine));
    EXPECT_TRUE(grp_engine_last_evaluation(engine)->gas_supply_available);
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_GAS_SUPPLY_RESTORED));
}

TEST_F(EngineTest, HistoryLimitDropsOldEventsAndCountsThem)
{
    grp_engine_destroy(engine);
    engine = nullptr;

    char error[GRP_ERROR_SIZE] = {};
    config.history_limit = 5U;
    engine = grp_engine_create(&config, bus, error, sizeof(error));
    ASSERT_NE(nullptr, engine) << error;

    for (int index = 0; index < 10; ++index) {
        send(grp_test::normal_reading(static_cast<double>(index)));
    }

    EXPECT_EQ(10U, observer.events.size());
    size_t stored = 0U;
    const GrpEvent *events = grp_engine_events(engine, &stored);
    EXPECT_EQ(5U, stored);
    EXPECT_EQ(5U, grp_engine_events_dropped(engine));
    ASSERT_NE(nullptr, events);
    EXPECT_EQ(6U, events[0].id);
    EXPECT_EQ(10U, events[4].id);
}

TEST_F(EngineTest, ResetIntervalPreservesCurrentStateAsBaseline)
{
    send(warning_reading(0.0));
    EXPECT_EQ(GRP_STATUS_WARNING, grp_engine_state(engine));
    const std::size_t warning_events = observer.events.size();
    EXPECT_GE(warning_events, 2U);

    grp_engine_reset_interval(engine);
    EXPECT_EQ(0U, grp_engine_statistics(engine)->sample_count);
    size_t event_count = 0U;
    (void)grp_engine_events(engine, &event_count);
    EXPECT_EQ(0U, event_count);
    EXPECT_EQ(0U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(0U, grp_engine_state_sample_count(engine, GRP_STATUS_WARNING));
    EXPECT_TRUE(grp_engine_has_reading(engine));
    EXPECT_EQ(GRP_STATUS_WARNING, grp_engine_state(engine));

    const std::size_t before = observer.events.size();
    send(warning_reading(1.0));
    EXPECT_EQ(before + 1U, observer.events.size());
    EXPECT_EQ(GRP_EVENT_READING, observer.events.back().type);
    EXPECT_EQ(1U, grp_engine_statistics(engine)->sample_count);
}

TEST_F(EngineTest, RejectsNonFiniteReading)
{
    GrpReading reading = grp_test::normal_reading(0.0);
    reading.pressure_out_mpa = std::numeric_limits<double>::quiet_NaN();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_engine_process(engine, &reading, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("NaN"), std::string::npos);
    EXPECT_FALSE(grp_engine_has_reading(engine));
    EXPECT_TRUE(observer.events.empty());
}

TEST_F(EngineTest, IntegratesGasVolumeOverTime)
{
    GrpReading first = grp_test::normal_reading(0.0);
    GrpReading second = grp_test::normal_reading(3600.0);
    first.flow_m3h = 1000.0;
    second.flow_m3h = 2000.0;

    send(first);
    send(second);

    EXPECT_EQ(2U, grp_engine_statistics(engine)->sample_count);
    EXPECT_DOUBLE_EQ(1500.0, grp_engine_statistics(engine)->total_volume_m3);
    EXPECT_DOUBLE_EQ(1500.0, grp_series_average(&grp_engine_statistics(engine)->flow));
    EXPECT_DOUBLE_EQ(3600.0, grp_stats_duration_seconds(grp_engine_statistics(engine)));
}
`````

## tests/test_report.cpp

`````cpp
#include "grp/observer.h"
#include "grp/report.h"
#include "test_support.h"

#include <cstdio>
#include <filesystem>
#include <string>

namespace {

GrpEngine *create_engine(const GrpConfig &config, GrpEventBus *bus,
                         GrpReadingSource **source_out = nullptr)
{
    char error[GRP_ERROR_SIZE] = {};
    GrpEngine *engine = grp_engine_create(&config, bus, error, sizeof(error));
    if (engine == nullptr) {
        ADD_FAILURE() << error;
        return nullptr;
    }
    if (source_out != nullptr) {
        *source_out = grp_source_create_simulation(
            &config, GRP_PROFILE_MIXED, error, sizeof(error));
        if (*source_out == nullptr) {
            ADD_FAILURE() << error;
            grp_engine_destroy(engine);
            return nullptr;
        }
    }
    return engine;
}

void run_mixed(GrpEngine *engine, GrpReadingSource *source, std::size_t count)
{
    for (std::size_t index = 0U; index < count; ++index) {
        GrpReading reading{};
        char error[GRP_ERROR_SIZE] = {};
        if (grp_source_next(source, &reading, error, sizeof(error)) != GRP_SOURCE_OK) {
            ADD_FAILURE() << error;
            return;
        }
        if (!grp_engine_process(engine, &reading, error, sizeof(error))) {
            ADD_FAILURE() << error;
            return;
        }
    }
}

} // namespace

TEST(ReportTest, WritesSummaryStatisticsAndEvents)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = nullptr;
    GrpEngine *engine = create_engine(config, nullptr, &source);
    ASSERT_NE(nullptr, engine);
    ASSERT_NE(nullptr, source);
    run_mixed(engine, source, 24U);

    FILE *output = std::tmpfile();
    ASSERT_NE(nullptr, output);
    char error[GRP_ERROR_SIZE] = {};
    ASSERT_TRUE(grp_report_write(engine, output, error, sizeof(error)));
    const std::string report = grp_test::read_stream(output);
    std::fclose(output);

    EXPECT_NE(report.find("ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА"), std::string::npos);
    EXPECT_NE(report.find("Суммарный расход газа:"), std::string::npos);
    EXPECT_NE(report.find("Переключений линий: 2"), std::string::npos);
    EXPECT_NE(report.find("Прерываний газоснабжения: 1"), std::string::npos);
    EXPECT_NE(report.find("НОРМА=9, ПРЕДУПРЕЖДЕНИЕ=9, АВАРИЯ=6"), std::string::npos);
    EXPECT_NE(report.find("Давление на входе"), std::string::npos);
    EXPECT_NE(report.find("События ГРП и газоснабжения"), std::string::npos);
    EXPECT_NE(report.find("GAS_SUPPLY_LOST"), std::string::npos);
    EXPECT_NE(report.find("Газоснабжение: подаётся"), std::string::npos);
    EXPECT_NE(report.find("Конец отчёта"), std::string::npos);

    grp_source_destroy(source);
    grp_engine_destroy(engine);
}

TEST(ReportTest, EmptyReportLooksValid)
{
    const GrpConfig config = grp_test::default_config();
    GrpEngine *engine = create_engine(config, nullptr);
    ASSERT_NE(nullptr, engine);

    FILE *output = std::tmpfile();
    ASSERT_NE(nullptr, output);
    char error[GRP_ERROR_SIZE] = {};
    ASSERT_TRUE(grp_report_write(engine, output, error, sizeof(error)));
    const std::string report = grp_test::read_stream(output);
    std::fclose(output);

    EXPECT_NE(report.find("Измерений: 0;"), std::string::npos);
    EXPECT_NE(report.find("Событий нет."), std::string::npos);
    EXPECT_NE(report.find("Газоснабжение:"), std::string::npos);
    grp_engine_destroy(engine);
}

TEST(ReportTest, SavesToFileAndReportsErrors)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = nullptr;
    GrpEngine *engine = create_engine(config, nullptr, &source);
    ASSERT_NE(nullptr, engine);
    ASSERT_NE(nullptr, source);
    run_mixed(engine, source, 5U);

    grp_test::TempFile file("saved_report.txt");
    char error[GRP_ERROR_SIZE] = {};
    ASSERT_TRUE(grp_report_save(engine, file.path.string().c_str(), error, sizeof(error)));
    const std::string report = grp_test::read_text_file(file.path);
    EXPECT_NE(report.find("Суммарный расход газа:"), std::string::npos);

    const std::filesystem::path missing =
        grp_test::unique_temp_path("no_such_directory") / "report.txt";
    EXPECT_FALSE(grp_report_save(engine, missing.string().c_str(), error, sizeof(error)));
    EXPECT_NE(std::string(error).find("Не удалось открыть"), std::string::npos);

    grp_source_destroy(source);
    grp_engine_destroy(engine);
}

TEST(ReportTest, FileObserverWritesReadingsAndEvents)
{
    const GrpConfig config = grp_test::default_config();
    grp_test::TempFile file("log.txt");
    GrpEventBus *bus = grp_event_bus_create();
    ASSERT_NE(nullptr, bus);
    char error[GRP_ERROR_SIZE] = {};
    GrpObserver *observer = grp_file_observer_create(file.path.string().c_str(),
                                                     error, sizeof(error));
    ASSERT_NE(nullptr, observer) << error;
    ASSERT_TRUE(grp_event_bus_subscribe(bus, observer));

    GrpReadingSource *source = nullptr;
    GrpEngine *engine = create_engine(config, bus, &source);
    ASSERT_NE(nullptr, engine);
    ASSERT_NE(nullptr, source);
    run_mixed(engine, source, 24U);
    grp_engine_destroy(engine);
    grp_source_destroy(source);
    grp_event_bus_destroy(bus);

    const std::string log = grp_test::read_text_file(file.path);
    EXPECT_NE(log.find("# Журнал системы мониторинга ГРП"), std::string::npos);
    EXPECT_NE(log.find("READING"), std::string::npos);
    EXPECT_NE(log.find("STATE_CHANGE"), std::string::npos);
    EXPECT_NE(log.find("LINE_SWITCH"), std::string::npos);
    EXPECT_NE(log.find("GAS_SUPPLY_LOST"), std::string::npos);
    EXPECT_NE(log.find("GAS_SUPPLY_RESTORED"), std::string::npos);
    EXPECT_NE(log.find("Pвх="), std::string::npos);
}

TEST(ReportTest, ConsoleObserverHonorsReadingFilter)
{
    const GrpConfig config = grp_test::default_config();
    FILE *stream = std::tmpfile();
    ASSERT_NE(nullptr, stream);
    GrpEventBus *bus = grp_event_bus_create();
    ASSERT_NE(nullptr, bus);
    GrpObserver *observer = grp_console_observer_create(stream, false);
    ASSERT_NE(nullptr, observer);
    ASSERT_TRUE(grp_event_bus_subscribe(bus, observer));
    char error[GRP_ERROR_SIZE] = {};
    GrpEngine *engine = grp_engine_create(&config, bus, error, sizeof(error));
    ASSERT_NE(nullptr, engine);

    GrpReading warning = grp_test::normal_reading(0.0);
    warning.pressure_out_mpa = 0.300 * 1.15;
    ASSERT_TRUE(grp_engine_process(engine, &warning, error, sizeof(error)));

    const std::string output = grp_test::read_stream(stream);
    EXPECT_NE(output.find("Давление на выходе"), std::string::npos);
    EXPECT_EQ(output.find("Pвх="), std::string::npos);

    grp_engine_destroy(engine);
    grp_event_bus_destroy(bus);
    std::fclose(stream);
}

TEST(ReportTest, ObserverCreationFailsOnBadPath)
{
    char error[GRP_ERROR_SIZE] = {};
    GrpObserver *observer = grp_file_observer_create(
        (grp_test::unique_temp_path("missing_observer_dir") / "log.txt").string().c_str(),
        error, sizeof(error));
    EXPECT_EQ(nullptr, observer);
    EXPECT_NE(std::string(error).find("Не удалось открыть"), std::string::npos);

    EXPECT_EQ(nullptr, grp_console_observer_create(nullptr, true));
}
`````

## tests/test_source.cpp

`````cpp
#include "grp/source.h"
#include "test_support.h"

#include <filesystem>
#include <string>
#include <vector>

namespace {

std::vector<GrpReading> collect(GrpReadingSource *source, std::size_t count)
{
    std::vector<GrpReading> readings;
    for (std::size_t index = 0U; index < count; ++index) {
        GrpReading reading{};
        char error[GRP_ERROR_SIZE] = {};
        const GrpSourceResult result = grp_source_next(source, &reading, error, sizeof(error));
        if (result != GRP_SOURCE_OK) {
            ADD_FAILURE() << "source error: " << error;
            break;
        }
        readings.push_back(reading);
    }
    return readings;
}

std::size_t count_states(const std::vector<GrpReading> &readings, const GrpConfig &config,
                         GrpStatus expected)
{
    std::size_t count = 0U;
    for (const GrpReading &reading : readings) {
        GrpEvaluation evaluation{};
        grp_classify_reading(&config, &reading, &evaluation);
        if (evaluation.overall == expected) {
            ++count;
        }
    }
    return count;
}

} // namespace

TEST(SourceTest, SimulationNormalProfileStaysNormal)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_NORMAL, nullptr, 0U);
    ASSERT_NE(nullptr, source);
    EXPECT_STREQ("имитатор (PRNG)", grp_source_name(source));

    const std::vector<GrpReading> readings = collect(source, 200U);
    ASSERT_EQ(200U, readings.size());
    for (const GrpReading &reading : readings) {
        GrpEvaluation evaluation{};
        grp_classify_reading(&config, &reading, &evaluation);
        EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.overall);
        EXPECT_TRUE(evaluation.gas_supply_available);
    }
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationWarningProfileProducesWarnings)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_WARNING, nullptr, 0U);
    ASSERT_NE(nullptr, source);

    const std::vector<GrpReading> readings = collect(source, 100U);
    ASSERT_EQ(100U, readings.size());
    EXPECT_EQ(100U, count_states(readings, config, GRP_STATUS_WARNING));
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationEmergencyProfileProducesAlarms)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_EMERGENCY, nullptr, 0U);
    ASSERT_NE(nullptr, source);

    const std::vector<GrpReading> readings = collect(source, 50U);
    ASSERT_EQ(50U, readings.size());
    EXPECT_EQ(50U, count_states(readings, config, GRP_STATUS_ALARM));
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationMixedProfileCoversNormalWarningAlarm)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_MIXED, nullptr, 0U);
    ASSERT_NE(nullptr, source);

    const std::vector<GrpReading> readings = collect(source, 24U);
    ASSERT_EQ(24U, readings.size());
    EXPECT_EQ(9U, count_states(readings, config, GRP_STATUS_NORMAL));
    EXPECT_EQ(9U, count_states(readings, config, GRP_STATUS_WARNING));
    EXPECT_EQ(6U, count_states(readings, config, GRP_STATUS_ALARM));
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationUsesConfiguredIntervalAndSeedDeterministically)
{
    GrpConfig config = grp_test::default_config();
    config.interval_s = 2.5;
    config.seed = 123456U;

    GrpReadingSource *first_source = grp_source_create_simulation(
        &config, GRP_PROFILE_NORMAL, nullptr, 0U);
    GrpReadingSource *second_source = grp_source_create_simulation(
        &config, GRP_PROFILE_NORMAL, nullptr, 0U);
    ASSERT_NE(nullptr, first_source);
    ASSERT_NE(nullptr, second_source);

    const std::vector<GrpReading> first = collect(first_source, 10U);
    const std::vector<GrpReading> second = collect(second_source, 10U);
    ASSERT_EQ(10U, first.size());
    ASSERT_EQ(10U, second.size());
    for (std::size_t index = 0U; index < first.size(); ++index) {
        EXPECT_DOUBLE_EQ(first[index].timestamp_s, second[index].timestamp_s);
        EXPECT_DOUBLE_EQ(first[index].pressure_in_mpa, second[index].pressure_in_mpa);
        EXPECT_DOUBLE_EQ(first[index].pressure_out_mpa, second[index].pressure_out_mpa);
        EXPECT_DOUBLE_EQ(first[index].flow_m3h, second[index].flow_m3h);
        EXPECT_DOUBLE_EQ(first[index].temperature_c, second[index].temperature_c);
        EXPECT_DOUBLE_EQ(first[index].contamination_pct, second[index].contamination_pct);
        EXPECT_DOUBLE_EQ(first[index].filter_dp_kpa, second[index].filter_dp_kpa);
        EXPECT_EQ(first[index].regulator, second[index].regulator);
        EXPECT_EQ(first[index].safety_valve_tripped, second[index].safety_valve_tripped);
    }
    EXPECT_DOUBLE_EQ(0.0, first[0].timestamp_s);
    EXPECT_DOUBLE_EQ(2.5, first[1].timestamp_s);
    EXPECT_DOUBLE_EQ(22.5, first[9].timestamp_s);
    grp_source_destroy(first_source);
    grp_source_destroy(second_source);
}

TEST(SourceTest, ReadsRepositoryCsv)
{
    const std::filesystem::path path =
        std::filesystem::path(GRP_TEST_SOURCE_DIR) / "data" / "readings.csv";
    GrpReadingSource *source = grp_source_create_file(path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    EXPECT_STREQ("CSV-журнал", grp_source_name(source));

    std::vector<GrpReading> readings;
    for (;;) {
        GrpReading reading{};
        char error[GRP_ERROR_SIZE] = {};
        const GrpSourceResult result = grp_source_next(source, &reading, error, sizeof(error));
        if (result == GRP_SOURCE_EOF) {
            break;
        }
        ASSERT_EQ(GRP_SOURCE_OK, result) << error;
        readings.push_back(reading);
    }

    ASSERT_EQ(11U, readings.size());
    EXPECT_DOUBLE_EQ(0.0, readings[0].timestamp_s);
    EXPECT_DOUBLE_EQ(0.480, readings[0].pressure_in_mpa);
    EXPECT_DOUBLE_EQ(0.300, readings[0].pressure_out_mpa);
    EXPECT_EQ(GRP_REGULATOR_WORKING, readings[0].regulator);
    EXPECT_FALSE(readings[0].safety_valve_tripped);
    EXPECT_DOUBLE_EQ(22.5, readings[5].contamination_pct);
    EXPECT_EQ(GRP_REGULATOR_RESERVE, readings[4].regulator);
    EXPECT_EQ(GRP_REGULATOR_FAILED, readings[9].regulator);
    EXPECT_TRUE(readings[7].safety_valve_tripped);
    grp_source_destroy(source);
}

TEST(SourceTest, RejectsMalformedCsvRecord)
{
    grp_test::TempFile file("malformed.csv");
    grp_test::write_text_file(file.path,
                              "timestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
                              "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\n"
                              "0,0.480,not-a-number,1200,18,3,2.4,working,0\n");
    GrpReadingSource *source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    GrpReading reading{};
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_EQ(GRP_SOURCE_ERROR, grp_source_next(source, &reading, error, sizeof(error)));
    const std::string message(error);
    EXPECT_NE(message.find("Строка 2"), std::string::npos);
    EXPECT_NE(message.find("не является числом"), std::string::npos);
    grp_source_destroy(source);
}

TEST(SourceTest, RejectsMissingAndExtraFields)
{
    grp_test::TempFile file("fields.csv");
    grp_test::write_text_file(file.path,
                              "timestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
                              "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\n"
                              "0,0.480,0.300,1200,18,3,2.4,working\n");
    GrpReadingSource *source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    GrpReading reading{};
    char error[GRP_ERROR_SIZE] = {};
    EXPECT_EQ(GRP_SOURCE_ERROR, grp_source_next(source, &reading, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("ожидается 9 полей"), std::string::npos);
    grp_source_destroy(source);

    grp_test::write_text_file(file.path,
                              "0,0.480,0.300,1200,18,3,2.4,working,0,extra\n");
    source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    EXPECT_EQ(GRP_SOURCE_ERROR, grp_source_next(source, &reading, error, sizeof(error)));
    grp_source_destroy(source);
}

TEST(SourceTest, HandlesBomCrlfAndEmptyFile)
{
    grp_test::TempFile file("bom.csv");
    grp_test::write_text_file(
        file.path,
        "\xEF\xBB\xBFtimestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
        "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\r\n"
        "0,0.480,0.300,1200,18,3,2.4,working,0\r\n"
        "1,0.490,0.310,1300,19,4,2.5,reserve,1\r\n");
    GrpReadingSource *source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    const std::vector<GrpReading> readings = collect(source, 2U);
    ASSERT_EQ(2U, readings.size());
    EXPECT_DOUBLE_EQ(0.0, readings[0].timestamp_s);
    EXPECT_EQ(GRP_REGULATOR_RESERVE, readings[1].regulator);
    EXPECT_TRUE(readings[1].safety_valve_tripped);
    grp_source_destroy(source);

    grp_test::write_text_file(file.path,
                              "timestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
                              "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\n"
                              "# no records\n");
    source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    GrpReading reading{};
    char error[GRP_ERROR_SIZE] = {};
    EXPECT_EQ(GRP_SOURCE_EOF, grp_source_next(source, &reading, error, sizeof(error)));
    grp_source_destroy(source);
}

TEST(SourceTest, FactoryCreatesBothSourceKinds)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *simulation = grp_source_factory_create(
        GRP_SOURCE_SIMULATION, &config, GRP_PROFILE_NORMAL, nullptr, nullptr, 0U);
    GrpReadingSource *file = grp_source_factory_create(
        GRP_SOURCE_FILE, &config, GRP_PROFILE_NORMAL,
        (std::filesystem::path(GRP_TEST_SOURCE_DIR) / "data" / "readings.csv").string().c_str(),
        nullptr, 0U);
    ASSERT_NE(nullptr, simulation);
    ASSERT_NE(nullptr, file);
    EXPECT_STREQ("имитатор (PRNG)", grp_source_name(simulation));
    EXPECT_STREQ("CSV-журнал", grp_source_name(file));
    EXPECT_STREQ("simulation", grp_source_kind_name(GRP_SOURCE_SIMULATION));
    EXPECT_STREQ("file", grp_source_kind_name(GRP_SOURCE_FILE));
    grp_source_destroy(simulation);
    grp_source_destroy(file);
}

TEST(SourceTest, ReportsCreationErrors)
{
    char error[GRP_ERROR_SIZE] = {};
    GrpReadingSource *missing = grp_source_create_file("no_such_file_grp.csv", error, sizeof(error));
    EXPECT_EQ(nullptr, missing);
    EXPECT_NE(std::string(error).find("Не удалось открыть"), std::string::npos);

    error[0] = '\0';
    missing = grp_source_factory_create(GRP_SOURCE_FILE, nullptr, GRP_PROFILE_NORMAL,
                                        nullptr, error, sizeof(error));
    EXPECT_EQ(nullptr, missing);
    EXPECT_NE(std::string(error).find("путь"), std::string::npos);

    error[0] = '\0';
    missing = grp_source_create_simulation(nullptr, GRP_PROFILE_NORMAL, error, sizeof(error));
    EXPECT_EQ(nullptr, missing);
    EXPECT_NE(std::string(error).find("конфигурация"), std::string::npos);
}
`````

## tests/test_stats.cpp

`````cpp
#include "grp/stats.h"
#include "test_support.h"

TEST(StatsTest, EmptyStatisticsAreZero)
{
    GrpStatistics stats;

    grp_stats_reset(&stats);
    EXPECT_EQ(0U, stats.sample_count);
    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    EXPECT_DOUBLE_EQ(0.0, grp_series_average(&stats.flow));
    EXPECT_DOUBLE_EQ(0.0, grp_stats_duration_seconds(&stats));
}

TEST(StatsTest, AccumulatesMinMaxAverageAndDuration)
{
    GrpStatistics stats;
    GrpReading first = grp_test::normal_reading(0.0);
    GrpReading second = grp_test::normal_reading(3600.0);
    GrpReading third = grp_test::normal_reading(7200.0);

    grp_stats_reset(&stats);
    first.flow_m3h = 1000.0;
    second.flow_m3h = 2000.0;
    third.flow_m3h = 1500.0;
    first.temperature_c = 10.0;
    second.temperature_c = 20.0;
    third.temperature_c = 30.0;

    grp_stats_add(&stats, &first, nullptr, false);
    grp_stats_add(&stats, &second, &first, true);
    grp_stats_add(&stats, &third, &second, true);

    EXPECT_EQ(3U, stats.sample_count);
    EXPECT_DOUBLE_EQ(0.0, stats.first_timestamp_s);
    EXPECT_DOUBLE_EQ(7200.0, stats.last_timestamp_s);
    EXPECT_DOUBLE_EQ(7200.0, grp_stats_duration_seconds(&stats));
    EXPECT_DOUBLE_EQ(1000.0, stats.flow.minimum);
    EXPECT_DOUBLE_EQ(2000.0, stats.flow.maximum);
    EXPECT_DOUBLE_EQ(1500.0, grp_series_average(&stats.flow));
    EXPECT_DOUBLE_EQ(10.0, stats.temperature.minimum);
    EXPECT_DOUBLE_EQ(30.0, stats.temperature.maximum);
    EXPECT_DOUBLE_EQ(20.0, grp_series_average(&stats.temperature));
    EXPECT_EQ(3U, stats.flow.count);
    EXPECT_EQ(3U, stats.temperature.count);
}

TEST(StatsTest, IntegratesFlowWithTrapezoidRule)
{
    GrpStatistics stats;
    GrpReading first = grp_test::normal_reading(0.0);
    GrpReading second = grp_test::normal_reading(3600.0);
    GrpReading third = grp_test::normal_reading(7200.0);

    grp_stats_reset(&stats);
    first.flow_m3h = 1000.0;
    second.flow_m3h = 2000.0;
    third.flow_m3h = 1000.0;

    grp_stats_add(&stats, &first, nullptr, false);
    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    grp_stats_add(&stats, &second, &first, true);
    EXPECT_DOUBLE_EQ(1500.0, stats.total_volume_m3);
    grp_stats_add(&stats, &third, &second, true);
    EXPECT_DOUBLE_EQ(3000.0, stats.total_volume_m3);
}

TEST(StatsTest, NonPositiveIntervalsDoNotContributeVolume)
{
    GrpStatistics stats;
    GrpReading first = grp_test::normal_reading(10.0);
    GrpReading second = grp_test::normal_reading(10.0);
    GrpReading third = grp_test::normal_reading(5.0);

    grp_stats_reset(&stats);
    grp_stats_add(&stats, &first, nullptr, false);
    grp_stats_add(&stats, &second, &first, true);
    grp_stats_add(&stats, &third, &second, true);

    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    EXPECT_EQ(3U, stats.sample_count);
    EXPECT_DOUBLE_EQ(0.0, grp_stats_duration_seconds(&stats));
}

TEST(StatsTest, ResetClearsAllSeries)
{
    GrpStatistics stats;
    GrpReading reading = grp_test::normal_reading(0.0);

    grp_stats_reset(&stats);
    grp_stats_add(&stats, &reading, nullptr, false);
    grp_stats_reset(&stats);

    EXPECT_EQ(0U, stats.sample_count);
    EXPECT_EQ(0U, stats.flow.count);
    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    EXPECT_DOUBLE_EQ(0.0, stats.first_timestamp_s);
    EXPECT_DOUBLE_EQ(0.0, stats.last_timestamp_s);
}
`````

## tests/test_support.h

`````c
#ifndef GRP_TEST_SUPPORT_H
#define GRP_TEST_SUPPORT_H

#include "grp/classifier.h"
#include "grp/config.h"
#include "grp/engine.h"
#include "grp/event.h"
#include "grp/observer.h"
#include "grp/report.h"
#include "grp/source.h"
#include "grp/stats.h"

#include <gtest/gtest.h>

#ifndef GRP_TEST_SOURCE_DIR
#define GRP_TEST_SOURCE_DIR "."
#endif

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace grp_test {

inline GrpConfig default_config()
{
    GrpConfig config;
    grp_config_init_defaults(&config);
    return config;
}

inline GrpReading normal_reading(double timestamp_s = 0.0)
{
    GrpReading reading{};
    reading.timestamp_s = timestamp_s;
    reading.pressure_in_mpa = 0.480;
    reading.pressure_out_mpa = 0.300;
    reading.flow_m3h = 1200.0;
    reading.temperature_c = 18.0;
    reading.contamination_pct = 3.0;
    reading.filter_dp_kpa = 2.4;
    reading.regulator = GRP_REGULATOR_WORKING;
    reading.safety_valve_tripped = false;
    return reading;
}

inline std::filesystem::path unique_temp_path(const std::string &stem)
{
    static std::atomic<unsigned long long> counter{0};
    const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    std::ostringstream name;
    name << "grp_test_" << stem << "_" << tick << "_" << counter++;
    return std::filesystem::temp_directory_path() / name.str();
}

struct TempFile {
    std::filesystem::path path;

    explicit TempFile(const std::string &stem)
        : path(unique_temp_path(stem))
    {
    }

    ~TempFile()
    {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};

inline void write_text_file(const std::filesystem::path &path, const std::string &content)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << content;
    output.close();
}

inline std::string read_text_file(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    std::ostringstream content;
    content << input.rdbuf();
    return content.str();
}

inline std::string read_stream(FILE *stream)
{
    std::string content;
    long size;
    char *buffer;

    std::fflush(stream);
    if (std::fseek(stream, 0L, SEEK_END) != 0) {
        return content;
    }
    size = std::ftell(stream);
    if (size <= 0L) {
        std::rewind(stream);
        return content;
    }
    std::rewind(stream);
    buffer = new char[static_cast<std::size_t>(size)];
    const std::size_t read = std::fread(buffer, 1U, static_cast<std::size_t>(size), stream);
    content.assign(buffer, read);
    delete[] buffer;
    std::rewind(stream);
    return content;
}

inline std::size_t count_events_of_type(const std::vector<GrpEvent> &events, GrpEventType type)
{
    std::size_t count = 0U;
    for (const GrpEvent &event : events) {
        if (event.type == type) {
            ++count;
        }
    }
    return count;
}

struct CaptureObserver {
    GrpObserver base;
    std::vector<GrpEvent> events;

    static void on_event(GrpObserver *observer, const GrpEvent *event)
    {
        if (observer != nullptr && observer->impl != nullptr && event != nullptr) {
            static_cast<CaptureObserver *>(observer->impl)->events.push_back(*event);
        }
    }

    CaptureObserver()
    {
        static const GrpObserverOps ops = {on_event, nullptr};
        base.ops = &ops;
        base.impl = this;
    }
};

} // namespace grp_test

#endif /* GRP_TEST_SUPPORT_H */
`````
