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
