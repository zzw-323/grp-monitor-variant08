/**
 * @file commands.cpp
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
