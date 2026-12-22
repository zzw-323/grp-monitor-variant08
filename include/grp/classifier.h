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
