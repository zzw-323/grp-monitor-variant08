/**
 * @file classifier.c
 * @brief Реализация контроля порогов.
 */
#include "grp/classifier.h"

#include <math.h>
#include <stdio.h>

static GrpStatus max_status(GrpStatus left, GrpStatus right)
{
    return left >= right ? left : right;
}

GrpStatus grp_classify_reading(const GrpConfig *config, const GrpReading *reading,
                               GrpEvaluation *evaluation)
{
    GrpStatus overall = GRP_STATUS_NORMAL;
    GrpSensorId sensor;
    double deviation;

    if (evaluation != NULL) {
        evaluation->overall = GRP_STATUS_NORMAL;
        for (sensor = (GrpSensorId)0; sensor < GRP_SENSOR_COUNT; ++sensor) {
            evaluation->sensor[sensor] = GRP_STATUS_NORMAL;
        }
        evaluation->outlet_deviation_pct = 0.0;
        evaluation->gas_supply_available = true;
    }

    if (config == NULL || reading == NULL || evaluation == NULL) {
        return GRP_STATUS_ALARM;
    }

    deviation = fabs(reading->pressure_out_mpa - config->setpoint_out_mpa) /
                config->setpoint_out_mpa * 100.0;
    evaluation->outlet_deviation_pct = deviation;

    if (reading->pressure_in_mpa < config->inlet_warn_low_mpa ||
        reading->pressure_in_mpa > config->inlet_warn_high_mpa) {
        evaluation->sensor[GRP_SENSOR_PRESSURE_IN] = GRP_STATUS_WARNING;
    }

    if (deviation >= config->outlet_alarm_pct) {
        evaluation->sensor[GRP_SENSOR_PRESSURE_OUT] = GRP_STATUS_ALARM;
    } else if (deviation >= config->outlet_warn_pct) {
        evaluation->sensor[GRP_SENSOR_PRESSURE_OUT] = GRP_STATUS_WARNING;
    }

    if (config->flow_warn_enabled) {
        if (reading->flow_m3h < config->flow_warn_low_m3h ||
            reading->flow_m3h > config->flow_warn_high_m3h) {
            evaluation->sensor[GRP_SENSOR_FLOW] = GRP_STATUS_WARNING;
        }
    }

    if (config->temperature_warn_enabled) {
        if (reading->temperature_c < config->temperature_warn_low_c ||
            reading->temperature_c > config->temperature_warn_high_c) {
            evaluation->sensor[GRP_SENSOR_TEMPERATURE] = GRP_STATUS_WARNING;
        }
    }

    if (reading->contamination_pct > config->contamination_alarm_pct) {
        evaluation->sensor[GRP_SENSOR_CONTAMINATION] = GRP_STATUS_ALARM;
    } else if (reading->contamination_pct > config->contamination_warn_pct) {
        evaluation->sensor[GRP_SENSOR_CONTAMINATION] = GRP_STATUS_WARNING;
    }

    if (reading->filter_dp_kpa >= config->filter_warn_kpa) {
        evaluation->sensor[GRP_SENSOR_FILTER_DP] = GRP_STATUS_WARNING;
    }

    if (reading->regulator == GRP_REGULATOR_FAILED) {
        evaluation->sensor[GRP_SENSOR_REGULATOR] = GRP_STATUS_ALARM;
    }

    if (reading->safety_valve_tripped) {
        evaluation->sensor[GRP_SENSOR_SAFETY_VALVE] = GRP_STATUS_ALARM;
    }

    evaluation->gas_supply_available =
        !reading->safety_valve_tripped && reading->regulator != GRP_REGULATOR_FAILED;

    for (sensor = (GrpSensorId)0; sensor < GRP_SENSOR_COUNT; ++sensor) {
        overall = max_status(overall, evaluation->sensor[sensor]);
    }
    evaluation->overall = overall;
    return overall;
}

void grp_format_sensor_value(const GrpConfig *config, const GrpReading *reading,
                             GrpSensorId sensor, char *buffer, size_t size)
{
    if (buffer == NULL || size == 0U || config == NULL || reading == NULL) {
        return;
    }

    switch (sensor) {
    case GRP_SENSOR_PRESSURE_IN:
        (void)snprintf(buffer, size, "%.3f %s", reading->pressure_in_mpa, config->unit_pressure);
        break;
    case GRP_SENSOR_PRESSURE_OUT:
        (void)snprintf(buffer, size, "%.3f %s", reading->pressure_out_mpa, config->unit_pressure);
        break;
    case GRP_SENSOR_FLOW:
        (void)snprintf(buffer, size, "%.1f %s", reading->flow_m3h, config->unit_flow);
        break;
    case GRP_SENSOR_TEMPERATURE:
        (void)snprintf(buffer, size, "%.1f %s", reading->temperature_c, config->unit_temperature);
        break;
    case GRP_SENSOR_CONTAMINATION:
        (void)snprintf(buffer, size, "%.2f %s", reading->contamination_pct,
                       config->unit_contamination);
        break;
    case GRP_SENSOR_FILTER_DP:
        (void)snprintf(buffer, size, "%.3f %s", reading->filter_dp_kpa, config->unit_filter_dp);
        break;
    case GRP_SENSOR_REGULATOR:
        (void)snprintf(buffer, size, "%s", grp_regulator_name(reading->regulator));
        break;
    case GRP_SENSOR_SAFETY_VALVE:
        (void)snprintf(buffer, size, "%s", reading->safety_valve_tripped ? "сработал" : "норма");
        break;
    case GRP_SENSOR_COUNT:
    default:
        (void)snprintf(buffer, size, "н/д");
        break;
    }
}
