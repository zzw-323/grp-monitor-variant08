/**
 * @file engine.cpp
 * @brief Реализация ядра мониторинга ГРП.
 */
#include "grp/engine.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/util.h"

struct GrpEngine {
    GrpConfig config;
    GrpEventBus *bus;

    GrpReading last_reading;
    GrpEvaluation last_evaluation;
    bool has_previous;

    GrpReading statistic_previous;
    bool statistic_has_previous;

    GrpStatistics statistics;
    GrpEvent *events;
    size_t event_count;
    size_t event_capacity;
    size_t events_dropped;
    uint64_t event_sequence;

    uint64_t line_switch_count;
    uint64_t gas_supply_interruptions;
    uint64_t state_sample_count[3];
};

static bool reading_is_finite(const GrpReading *reading)
{
    return isfinite(reading->timestamp_s) && isfinite(reading->pressure_in_mpa) &&
           isfinite(reading->pressure_out_mpa) && isfinite(reading->flow_m3h) &&
           isfinite(reading->temperature_c) && isfinite(reading->contamination_pct) &&
           isfinite(reading->filter_dp_kpa);
}

static void format_reading_message(const GrpConfig *config, const GrpReading *reading,
                                   const GrpEvaluation *evaluation,
                                   char *buffer, size_t size)
{
    char pressure_in[64];
    char pressure_out[64];
    char flow[64];
    char temperature[64];
    char contamination[64];
    char filter_dp[64];

    grp_format_sensor_value(config, reading, GRP_SENSOR_PRESSURE_IN, pressure_in, sizeof(pressure_in));
    grp_format_sensor_value(config, reading, GRP_SENSOR_PRESSURE_OUT, pressure_out, sizeof(pressure_out));
    grp_format_sensor_value(config, reading, GRP_SENSOR_FLOW, flow, sizeof(flow));
    grp_format_sensor_value(config, reading, GRP_SENSOR_TEMPERATURE, temperature, sizeof(temperature));
    grp_format_sensor_value(config, reading, GRP_SENSOR_CONTAMINATION, contamination, sizeof(contamination));
    grp_format_sensor_value(config, reading, GRP_SENSOR_FILTER_DP, filter_dp, sizeof(filter_dp));

    (void)snprintf(buffer, size,
                   "Pвх=%s, Pвых=%s (откл. %+.1f %%), Q=%s, T=%s, C=%s, dPфильтра=%s, "
                   "регулятор=%s, ПК=%s; состояние=%s",
                   pressure_in, pressure_out, evaluation->outlet_deviation_pct,
                   flow, temperature, contamination, filter_dp,
                   grp_regulator_name(reading->regulator),
                   reading->safety_valve_tripped ? "сработал" : "норма",
                   grp_status_name(evaluation->overall));
}

static bool store_event(GrpEngine *engine, const GrpEvent *event)
{
    GrpEvent *resized;
    size_t new_capacity;

    if (engine->event_capacity == 0U) {
        new_capacity = engine->config.history_limit < 8U ? engine->config.history_limit : 8U;
        resized = (GrpEvent *)calloc(new_capacity, sizeof(*resized));
        if (resized == NULL) {
            return false;
        }
        engine->events = resized;
        engine->event_capacity = new_capacity;
    }

    if (engine->event_count >= engine->config.history_limit) {
        if (engine->event_count > 1U) {
            memmove(engine->events, engine->events + 1U,
                    (engine->event_count - 1U) * sizeof(*engine->events));
        }
        engine->event_count -= 1U;
        engine->events_dropped += 1U;
    }

    if (engine->event_count == engine->event_capacity) {
        new_capacity = engine->event_capacity * 2U;
        if (new_capacity > engine->config.history_limit) {
            new_capacity = engine->config.history_limit;
        }
        if (new_capacity <= engine->event_capacity) {
            return false;
        }
        resized = (GrpEvent *)realloc(engine->events, new_capacity * sizeof(*resized));
        if (resized == NULL) {
            return false;
        }
        engine->events = resized;
        engine->event_capacity = new_capacity;
    }

    engine->events[engine->event_count++] = *event;
    return true;
}

static bool engine_emit(GrpEngine *engine, double timestamp_s, GrpEventType type,
                        GrpStatus severity, const char *format, ...)
{
    GrpEvent event;
    va_list args;
    bool stored;

    memset(&event, 0, sizeof(event));
    event.id = engine->event_sequence + 1U;
    event.timestamp_s = timestamp_s;
    event.type = type;
    event.severity = severity;

    va_start(args, format);
    (void)vsnprintf(event.message, sizeof(event.message), format, args);
    va_end(args);

    engine->event_sequence = event.id;
    stored = store_event(engine, &event);
    grp_event_bus_publish(engine->bus, &event);
    return stored;
}

GrpEngine *grp_engine_create(const GrpConfig *config, GrpEventBus *bus,
                             char *err, size_t errsz)
{
    GrpEngine *engine;

    if (config == NULL) {
        grp_set_error(err, errsz, "Для ядра мониторинга не задана конфигурация");
        return NULL;
    }
    if (!grp_config_validate(config, err, errsz)) {
        return NULL;
    }

    engine = (GrpEngine *)calloc(1U, sizeof(*engine));
    if (engine == NULL) {
        grp_set_error(err, errsz, "Недостаточно памяти для ядра мониторинга");
        return NULL;
    }

    engine->config = *config;
    engine->bus = bus;
    engine->last_evaluation.overall = GRP_STATUS_NORMAL;
    engine->last_evaluation.gas_supply_available = true;
    return engine;
}

void grp_engine_destroy(GrpEngine *engine)
{
    if (engine == NULL) {
        return;
    }
    free(engine->events);
    free(engine);
}

void grp_engine_reset_interval(GrpEngine *engine)
{
    if (engine == NULL) {
        return;
    }
    grp_stats_reset(&engine->statistics);
    engine->statistic_has_previous = false;

    engine->event_count = 0U;
    engine->events_dropped = 0U;
    engine->line_switch_count = 0U;
    engine->gas_supply_interruptions = 0U;
    memset(engine->state_sample_count, 0, sizeof(engine->state_sample_count));
}

bool grp_engine_process(GrpEngine *engine, const GrpReading *reading,
                        char *err, size_t errsz)
{
    GrpEvaluation evaluation;
    GrpStatus old_overall;
    GrpStatus old_status;
    int sensor;
    char message[GRP_MESSAGE_SIZE];
    char sensor_value[128];
    bool previous_available;
    bool failed = false;

    if (engine == NULL || reading == NULL) {
        grp_set_error(err, errsz, "Некорректный вызов обработки измерения");
        return false;
    }
    if (!reading_is_finite(reading)) {
        grp_set_error(err, errsz, "Измерение содержит нечисловые значения (NaN/Inf)");
        return false;
    }

    (void)grp_classify_reading(&engine->config, reading, &evaluation);

    format_reading_message(&engine->config, reading, &evaluation, message, sizeof(message));
    if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_READING,
                     evaluation.overall, "%s", message)) {
        failed = true;
    }

    old_overall = engine->has_previous ? engine->last_evaluation.overall : GRP_STATUS_NORMAL;
    for (sensor = 0; sensor < (int)GRP_SENSOR_COUNT; ++sensor) {
        old_status = engine->has_previous ? engine->last_evaluation.sensor[sensor] : GRP_STATUS_NORMAL;
        if (old_status == evaluation.sensor[sensor]) {
            continue;
        }
        grp_format_sensor_value(&engine->config, reading, (GrpSensorId)sensor,
                                sensor_value, sizeof(sensor_value));
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_PARAM_CHANGE,
                         evaluation.sensor[sensor],
                         "%s: %s -> %s; значение %s",
                         grp_sensor_name((GrpSensorId)sensor), grp_status_name(old_status),
                         grp_status_name(evaluation.sensor[sensor]), sensor_value)) {
            failed = true;
        }
    }

    if (old_overall != evaluation.overall) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_STATE_CHANGE,
                         evaluation.overall, "Состояние ГРП: %s -> %s",
                         grp_status_name(old_overall), grp_status_name(evaluation.overall))) {
            failed = true;
        }
    }

    if (reading->regulator == GRP_REGULATOR_FAILED &&
        (!engine->has_previous || engine->last_reading.regulator != GRP_REGULATOR_FAILED)) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_REGULATOR_FAILURE,
                         GRP_STATUS_ALARM, "Отказ регулятора давления")) {
            failed = true;
        }
    }

    if (reading->safety_valve_tripped &&
        (!engine->has_previous || !engine->last_reading.safety_valve_tripped)) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_SAFETY_VALVE,
                         GRP_STATUS_ALARM, "Сработал предохранительный клапан")) {
            failed = true;
        }
    }

    if (engine->has_previous &&
        (engine->last_reading.regulator == GRP_REGULATOR_WORKING ||
         engine->last_reading.regulator == GRP_REGULATOR_RESERVE) &&
        (reading->regulator == GRP_REGULATOR_WORKING ||
         reading->regulator == GRP_REGULATOR_RESERVE) &&
        engine->last_reading.regulator != reading->regulator) {
        engine->line_switch_count += 1U;
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_LINE_SWITCH,
                         GRP_STATUS_NORMAL, "Переключение линий: %s -> %s",
                         grp_regulator_name(engine->last_reading.regulator),
                         grp_regulator_name(reading->regulator))) {
            failed = true;
        }
    }

    previous_available = engine->has_previous ? engine->last_evaluation.gas_supply_available : true;
    if (previous_available && !evaluation.gas_supply_available) {
        engine->gas_supply_interruptions += 1U;
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_GAS_SUPPLY_LOST,
                         GRP_STATUS_ALARM, "Газоснабжение прервано%s%s",
                         reading->safety_valve_tripped ? ": сработал предохранительный клапан" : "",
                         reading->regulator == GRP_REGULATOR_FAILED ?
                             (reading->safety_valve_tripped ? ", отказ регулятора" : ": отказ регулятора") : "")) {
            failed = true;
        }
    } else if (!previous_available && evaluation.gas_supply_available) {
        if (!engine_emit(engine, reading->timestamp_s, GRP_EVENT_GAS_SUPPLY_RESTORED,
                         GRP_STATUS_NORMAL, "Газоснабжение восстановлено")) {
            failed = true;
        }
    }

    grp_stats_add(&engine->statistics, reading, &engine->statistic_previous,
                  engine->statistic_has_previous);
    engine->statistic_previous = *reading;
    engine->statistic_has_previous = true;
    engine->state_sample_count[(int)evaluation.overall] += 1U;

    engine->last_reading = *reading;
    engine->last_evaluation = evaluation;
    engine->has_previous = true;

    if (failed) {
        grp_set_error(err, errsz, "Не удалось сохранить часть событий журнала");
        return false;
    }
    return true;
}

const GrpConfig *grp_engine_config(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->config;
}

GrpStatus grp_engine_state(const GrpEngine *engine)
{
    return engine == NULL ? GRP_STATUS_NORMAL : engine->last_evaluation.overall;
}

bool grp_engine_has_reading(const GrpEngine *engine)
{
    return engine != NULL && engine->has_previous;
}

const GrpReading *grp_engine_last_reading(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->last_reading;
}

const GrpEvaluation *grp_engine_last_evaluation(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->last_evaluation;
}

const GrpStatistics *grp_engine_statistics(const GrpEngine *engine)
{
    return engine == NULL ? NULL : &engine->statistics;
}

uint64_t grp_engine_line_switch_count(const GrpEngine *engine)
{
    return engine == NULL ? 0U : engine->line_switch_count;
}

uint64_t grp_engine_gas_supply_interruptions(const GrpEngine *engine)
{
    return engine == NULL ? 0U : engine->gas_supply_interruptions;
}

uint64_t grp_engine_state_sample_count(const GrpEngine *engine, GrpStatus status)
{
    if (engine == NULL || (int)status < 0 || (int)status > 2) {
        return 0U;
    }
    return engine->state_sample_count[(int)status];
}

const GrpEvent *grp_engine_events(const GrpEngine *engine, size_t *count)
{
    if (count != NULL) {
        *count = engine == NULL ? 0U : engine->event_count;
    }
    return engine == NULL ? NULL : engine->events;
}

uint64_t grp_engine_events_dropped(const GrpEngine *engine)
{
    return engine == NULL ? 0U : engine->events_dropped;
}
