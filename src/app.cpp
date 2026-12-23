/**
 * @file app.cpp
 * @brief Реализация контекста приложения.
 */
#include "grp/app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/report.h"
#include "grp/util.h"

GrpApplication *grp_app_create(const GrpConfig *config,
                               GrpSourceKind kind,
                               const char *source_path,
                               GrpSimProfile profile,
                               GrpEventBus *bus,
                               char *err, size_t errsz)
{
    GrpApplication *app;
    GrpReadingSource *source;
    GrpEngine *engine;

    if (config == NULL) {
        grp_set_error(err, errsz, "Не задана конфигурация приложения");
        return NULL;
    }
    if (!grp_config_validate(config, err, errsz)) {
        return NULL;
    }

    source = grp_source_factory_create(kind, config, profile, source_path, err, errsz);
    if (source == NULL) {
        return NULL;
    }

    engine = grp_engine_create(config, bus, err, errsz);
    if (engine == NULL) {
        grp_source_destroy(source);
        return NULL;
    }

    app = (GrpApplication *)calloc(1U, sizeof(*app));
    if (app == NULL) {
        grp_engine_destroy(engine);
        grp_source_destroy(source);
        grp_set_error(err, errsz, "Недостаточно памяти для приложения");
        return NULL;
    }

    app->engine = engine;
    app->source = source;
    app->out = stdout;
    app->running = true;
    app->source_exhausted = false;
    return app;
}

void grp_app_destroy(GrpApplication *app)
{
    if (app == NULL) {
        return;
    }
    grp_engine_destroy(app->engine);
    grp_source_destroy(app->source);
    free(app);
}

bool grp_app_read(GrpApplication *app, uint32_t requested,
                  uint32_t *processed, bool *reached_eof,
                  char *err, size_t errsz)
{
    uint32_t done = 0U;
    uint32_t index;

    if (processed != NULL) {
        *processed = 0U;
    }
    if (reached_eof != NULL) {
        *reached_eof = false;
    }
    if (app == NULL || app->engine == NULL || app->source == NULL) {
        grp_set_error(err, errsz, "Приложение не инициализировано");
        return false;
    }
    if (requested == 0U) {
        return true;
    }

    for (index = 0U; index < requested; ++index) {
        GrpReading reading;
        GrpSourceResult result;
        char source_error[GRP_ERROR_SIZE];

        source_error[0] = '\0';
        result = grp_source_next(app->source, &reading, source_error, sizeof(source_error));
        if (result == GRP_SOURCE_EOF) {
            app->source_exhausted = true;
            if (reached_eof != NULL) {
                *reached_eof = true;
            }
            break;
        }
        if (result != GRP_SOURCE_OK) {
            grp_set_error(err, errsz, "Ошибка источника: %s",
                          source_error[0] != '\0' ? source_error : "неизвестная ошибка");
            if (processed != NULL) {
                *processed = done;
            }
            return false;
        }
        if (!grp_engine_process(app->engine, &reading, err, errsz)) {
            if (processed != NULL) {
                *processed = done;
            }
            return false;
        }
        ++done;
    }

    if (processed != NULL) {
        *processed = done;
    }
    return true;
}

void grp_app_print_status(const GrpApplication *app, FILE *output)
{
    const GrpReading *reading;
    const GrpEvaluation *evaluation;
    const GrpStatistics *statistics;
    int sensor;

    if (app == NULL || app->engine == NULL || output == NULL) {
        return;
    }

    statistics = grp_engine_statistics(app->engine);
    (void)fprintf(output, "Состояние ГРП: %s\n", grp_status_name(grp_engine_state(app->engine)));
    if (!grp_engine_has_reading(app->engine)) {
        (void)fprintf(output, "Измерений пока нет (прочитано: 0).\n");
        return;
    }

    reading = grp_engine_last_reading(app->engine);
    evaluation = grp_engine_last_evaluation(app->engine);
    (void)fprintf(output, "Последнее измерение: t=%.3f с; Pвх=%.3f %s; Pвых=%.3f %s "
                          "(отклонение %+.1f %%); расход=%.1f %s; T=%.1f %s; "
                          "загазованность=%.2f %s; dPфильтра=%.3f %s\n",
                  reading->timestamp_s, reading->pressure_in_mpa,
                  grp_engine_config(app->engine)->unit_pressure,
                  reading->pressure_out_mpa, grp_engine_config(app->engine)->unit_pressure,
                  evaluation->outlet_deviation_pct, reading->flow_m3h,
                  grp_engine_config(app->engine)->unit_flow,
                  reading->temperature_c, grp_engine_config(app->engine)->unit_temperature,
                  reading->contamination_pct,
                  grp_engine_config(app->engine)->unit_contamination,
                  reading->filter_dp_kpa, grp_engine_config(app->engine)->unit_filter_dp);
    (void)fprintf(output, "Регулятор: %s; предохранительный клапан: %s; газоснабжение: %s\n",
                  grp_regulator_name(reading->regulator),
                  reading->safety_valve_tripped ? "сработал" : "норма",
                  evaluation->gas_supply_available ? "подаётся" : "прервано");
    (void)fprintf(output, "Измерений: %llu; переключений линий: %llu; прерываний газоснабжения: %llu\n",
                  (unsigned long long)statistics->sample_count,
                  (unsigned long long)grp_engine_line_switch_count(app->engine),
                  (unsigned long long)grp_engine_gas_supply_interruptions(app->engine));

    for (sensor = 0; sensor < (int)GRP_SENSOR_COUNT; ++sensor) {
        GrpStatus status = evaluation->sensor[sensor];
        char value[128];

        if (status == GRP_STATUS_NORMAL) {
            continue;
        }
        grp_format_sensor_value(grp_engine_config(app->engine), reading,
                                (GrpSensorId)sensor, value, sizeof(value));
        (void)fprintf(output, "  ! %s: %s (%s)\n",
                      grp_sensor_name((GrpSensorId)sensor),
                      grp_status_name(status), value);
    }
}

static void print_stats_row(FILE *output, const GrpConfig *config,
                            const char *name, const GrpSeriesStats *series,
                            int precision, const char *unit)
{
    if (series->count == 0U) {
        (void)fprintf(output, "%-30s %12s %12s %12s  %s\n", name, "-", "-", "-", unit);
    } else {
        (void)fprintf(output, "%-30s %12.*f %12.*f %12.*f  %s\n",
                      name, precision, grp_series_average(series),
                      precision, series->minimum, precision, series->maximum, unit);
    }
    (void)config;
}

void grp_app_print_statistics(const GrpApplication *app, FILE *output)
{
    const GrpStatistics *stats;
    const GrpConfig *config;

    if (app == NULL || app->engine == NULL || output == NULL) {
        return;
    }

    stats = grp_engine_statistics(app->engine);
    config = grp_engine_config(app->engine);

    (void)fprintf(output, "Интервал: измерений=%llu, длительность=%.3f с\n",
                  (unsigned long long)stats->sample_count, grp_stats_duration_seconds(stats));
    (void)fprintf(output, "Суммарный расход газа: %.3f м3\n", stats->total_volume_m3);
    (void)fprintf(output, "Переключений линий: %llu; прерываний газоснабжения: %llu\n",
                  (unsigned long long)grp_engine_line_switch_count(app->engine),
                  (unsigned long long)grp_engine_gas_supply_interruptions(app->engine));
    (void)fprintf(output, "Состояния: НОРМА=%llu, ПРЕДУПРЕЖДЕНИЕ=%llu, АВАРИЯ=%llu\n",
                  (unsigned long long)grp_engine_state_sample_count(app->engine, GRP_STATUS_NORMAL),
                  (unsigned long long)grp_engine_state_sample_count(app->engine, GRP_STATUS_WARNING),
                  (unsigned long long)grp_engine_state_sample_count(app->engine, GRP_STATUS_ALARM));
    (void)fprintf(output, "%-30s %12s %12s %12s  %s\n",
                  "Параметр", "Среднее", "Минимум", "Максимум", "Ед. изм.");
    print_stats_row(output, config, "Давление на входе", &stats->inlet_pressure,
                    3, config->unit_pressure);
    print_stats_row(output, config, "Давление на выходе", &stats->outlet_pressure,
                    3, config->unit_pressure);
    print_stats_row(output, config, "Расход газа", &stats->flow, 1, config->unit_flow);
    print_stats_row(output, config, "Температура газа", &stats->temperature,
                    1, config->unit_temperature);
    print_stats_row(output, config, "Загазованность", &stats->contamination,
                    2, config->unit_contamination);
    print_stats_row(output, config, "Перепад на фильтре", &stats->filter_dp,
                    3, config->unit_filter_dp);
}

void grp_app_print_events(const GrpApplication *app, size_t max_events, FILE *output)
{
    const GrpEvent *events;
    size_t event_count = 0U;
    size_t start;
    size_t index;

    if (app == NULL || app->engine == NULL || output == NULL) {
        return;
    }

    events = grp_engine_events(app->engine, &event_count);
    if (event_count == 0U) {
        (void)fprintf(output, "Событий нет.\n");
        return;
    }

    start = 0U;
    if (max_events > 0U && max_events < event_count) {
        start = event_count - max_events;
        (void)fprintf(output, "Показаны последние %lu событий из %lu.\n",
                      (unsigned long)max_events, (unsigned long)event_count);
    }
    for (index = start; index < event_count; ++index) {
        (void)fprintf(output, "[%06llu] t=%.3f  %-18s  %-14s  %s\n",
                      (unsigned long long)events[index].id, events[index].timestamp_s,
                      grp_event_type_code(events[index].type),
                      grp_status_code(events[index].severity),
                      events[index].message);
    }
}
