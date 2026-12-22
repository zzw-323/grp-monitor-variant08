/**
 * @file config.h
 * @brief Конфигурация набора датчиков, порогов, единиц измерения и имитации.
 */
#ifndef GRP_CONFIG_H
#define GRP_CONFIG_H

#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Конфигурация приложения. */
typedef struct GrpConfig {
    double setpoint_out_mpa;          /**< Уставка давления на выходе, МПа. */

    double inlet_warn_low_mpa;        /**< Нижняя граница предупреждения по входу. */
    double inlet_warn_high_mpa;       /**< Верхняя граница предупреждения по входу. */
    double outlet_warn_pct;           /**< Предупреждение по выходу, % от уставки. */
    double outlet_alarm_pct;          /**< Авария по выходу, % от уставки. */
    double contamination_warn_pct;    /**< Предупреждение по загазованности. */
    double contamination_alarm_pct;   /**< Авария по загазованности. */
    double filter_warn_kpa;           /**< Предупреждение по засорению фильтра. */

    bool flow_warn_enabled;           /**< Включены ли границы предупреждения по расходу. */
    double flow_warn_low_m3h;         /**< Нижняя граница расхода. */
    double flow_warn_high_m3h;        /**< Верхняя граница расхода. */

    bool temperature_warn_enabled;    /**< Включены ли границы предупреждения по температуре. */
    double temperature_warn_low_c;    /**< Нижняя граница температуры. */
    double temperature_warn_high_c;   /**< Верхняя граница температуры. */

    uint32_t seed;                    /**< Зерно генератора псевдослучайных чисел. */
    double interval_s;                /**< Шаг времени имитации, с. */
    uint32_t default_cycles;          /**< Число циклов по умолчанию для команды read. */
    GrpSimProfile default_profile;    /**< Профиль имитации по умолчанию. */
    size_t history_limit;             /**< Максимальное число хранимых событий. */

    char unit_pressure[GRP_UNIT_SIZE];       /**< Единица давления. */
    char unit_flow[GRP_UNIT_SIZE];           /**< Единица расхода. */
    char unit_temperature[GRP_UNIT_SIZE];    /**< Единица температуры. */
    char unit_contamination[GRP_UNIT_SIZE];  /**< Единица загазованности. */
    char unit_filter_dp[GRP_UNIT_SIZE];      /**< Единица перепада давления. */
} GrpConfig;

/** Заполнить конфигурацию значениями по умолчанию. */
void grp_config_init_defaults(GrpConfig *config);

/**
 * Применить один параметр по ключу.
 * @return true при успехе; иначе false и текст ошибки в err.
 */
bool grp_config_apply_value(GrpConfig *config, const char *key, const char *value,
                            char *err, size_t errsz);

/** Проверить корректность конфигурации. */
bool grp_config_validate(const GrpConfig *config, char *err, size_t errsz);

/**
 * Загрузить конфигурацию из INI-подобного файла.
 * Поддерживаются секции [grp], [thresholds], [simulation], [units],
 * комментарии, начинающиеся с '#' или ';'.
 */
bool grp_config_load(const char *path, GrpConfig *config, char *err, size_t errsz);

#ifdef __cplusplus
}
#endif

#endif /* GRP_CONFIG_H */
