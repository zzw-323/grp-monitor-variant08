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
