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
