/**
 * @file stats.h
 * @brief Производные показатели измерений за интервал.
 */
#ifndef GRP_STATS_H
#define GRP_STATS_H

#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Статистика одного числового ряда. */
typedef struct GrpSeriesStats {
    uint64_t count; /**< Число наблюдений. */
    double minimum; /**< Минимум. */
    double maximum; /**< Максимум. */
    double sum;     /**< Сумма для расчёта среднего. */
} GrpSeriesStats;

/** Агрегированные показатели интервала. */
typedef struct GrpStatistics {
    uint64_t sample_count;          /**< Число измерений. */
    double first_timestamp_s;       /**< Время первого измерения. */
    double last_timestamp_s;        /**< Время последнего измерения. */
    double total_volume_m3;         /**< Интегральный расход газа, м3. */
    GrpSeriesStats inlet_pressure;  /**< Входное давление. */
    GrpSeriesStats outlet_pressure; /**< Выходное давление. */
    GrpSeriesStats flow;            /**< Расход. */
    GrpSeriesStats temperature;     /**< Температура. */
    GrpSeriesStats contamination;   /**< Загазованность. */
    GrpSeriesStats filter_dp;       /**< Перепад на фильтре. */
} GrpStatistics;

/** Обнулить статистику. */
void grp_stats_reset(GrpStatistics *stats);

/**
 * Добавить измерение.
 * @param stats накопленная статистика интервала.
 * @param reading очередное измерение.
 * @param previous предыдущее измерение или NULL.
 * @param has_previous признак наличия предыдущего измерения.
 *
 * Интегральный расход вычисляется методом трапеций:
 * deltaV = (Q_prev + Q_curr) / 2 * dt / 3600.
 * Отрицательные и нулевые интервалы времени не интегрируются.
 */
void grp_stats_add(GrpStatistics *stats, const GrpReading *reading,
                   const GrpReading *previous, bool has_previous);

/** Среднее значение ряда (0 при отсутствии данных). */
double grp_series_average(const GrpSeriesStats *series);

/** Длительность интервала, с (0 при отсутствии данных). */
double grp_stats_duration_seconds(const GrpStatistics *stats);

#ifdef __cplusplus
}
#endif

#endif /* GRP_STATS_H */
