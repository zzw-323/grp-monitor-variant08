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
