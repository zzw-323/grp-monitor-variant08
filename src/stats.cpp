/**
 * @file stats.cpp
 * @brief Реализация накопления статистики.
 */
#include "grp/stats.h"

#include <string.h>

static void series_add(GrpSeriesStats *series, double value)
{
    if (series->count == 0U) {
        series->minimum = value;
        series->maximum = value;
    } else {
        if (value < series->minimum) {
            series->minimum = value;
        }
        if (value > series->maximum) {
            series->maximum = value;
        }
    }
    series->sum += value;
    series->count += 1U;
}

void grp_stats_reset(GrpStatistics *stats)
{
    if (stats != NULL) {
        memset(stats, 0, sizeof(*stats));
    }
}

void grp_stats_add(GrpStatistics *stats, const GrpReading *reading,
                   const GrpReading *previous, bool has_previous)
{
    if (stats == NULL || reading == NULL) {
        return;
    }

    if (stats->sample_count == 0U) {
        stats->first_timestamp_s = reading->timestamp_s;
    }
    stats->last_timestamp_s = reading->timestamp_s;

    if (has_previous && previous != NULL) {
        double delta_s = reading->timestamp_s - previous->timestamp_s;
        if (delta_s > 0.0) {
            stats->total_volume_m3 +=
                (previous->flow_m3h + reading->flow_m3h) * 0.5 * delta_s / 3600.0;
        }
    }

    series_add(&stats->inlet_pressure, reading->pressure_in_mpa);
    series_add(&stats->outlet_pressure, reading->pressure_out_mpa);
    series_add(&stats->flow, reading->flow_m3h);
    series_add(&stats->temperature, reading->temperature_c);
    series_add(&stats->contamination, reading->contamination_pct);
    series_add(&stats->filter_dp, reading->filter_dp_kpa);
    stats->sample_count += 1U;
}

double grp_series_average(const GrpSeriesStats *series)
{
    if (series == NULL || series->count == 0U) {
        return 0.0;
    }
    return series->sum / (double)series->count;
}

double grp_stats_duration_seconds(const GrpStatistics *stats)
{
    double duration;

    if (stats == NULL || stats->sample_count == 0U) {
        return 0.0;
    }
    duration = stats->last_timestamp_s - stats->first_timestamp_s;
    return duration > 0.0 ? duration : 0.0;
}
