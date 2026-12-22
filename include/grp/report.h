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
