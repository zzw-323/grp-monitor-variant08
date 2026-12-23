/**
 * @file main.cpp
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

#define GRP_APP_VERSION "1.1.0"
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
