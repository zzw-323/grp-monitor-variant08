/**
 * @file source_file.cpp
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
