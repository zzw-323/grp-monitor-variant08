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
