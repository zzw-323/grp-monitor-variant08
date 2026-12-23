/**
 * @file report.cpp
 * @brief Реализация текстового отчёта.
 */
#include "grp/report.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "grp/util.h"

static void current_time_string(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm value;
    bool available = false;

#if defined(_MSC_VER)
    if (localtime_s(&value, &now) == 0) {
        available = true;
    }
#else
    {
        struct tm *pointer = localtime(&now);
        if (pointer != NULL) {
            value = *pointer;
            available = true;
        }
    }
#endif

    if (available && strftime(buffer, size, "%d.%m.%Y %H:%M:%S", &value) > 0U) {
        return;
    }
    (void)snprintf(buffer, size, "н/д");
}

static void write_series(FILE *output, const char *name, const GrpSeriesStats *series,
                         int precision, const char *unit)
{
    if (series->count == 0U) {
        (void)fprintf(output, "%-34s %14s %14s %14s  %s\n", name, "-", "-", "-", unit);
        return;
    }
    (void)fprintf(output, "%-34s %14.*f %14.*f %14.*f  %s\n",
                  name, precision, grp_series_average(series),
                  precision, series->minimum, precision, series->maximum, unit);
}

bool grp_report_write(const GrpEngine *engine, FILE *output, char *err, size_t errsz)
{
    const GrpConfig *config;
    const GrpStatistics *stats;
    const GrpEvaluation *evaluation;
    const GrpEvent *events;
    size_t event_count = 0U;
    char created[64];
    double duration;

    if (engine == NULL || output == NULL) {
        grp_set_error(err, errsz, "Отчёт: не задано ядро мониторинга или поток вывода");
        return false;
    }

    config = grp_engine_config(engine);
    stats = grp_engine_statistics(engine);
    evaluation = grp_engine_last_evaluation(engine);
    events = grp_engine_events(engine, &event_count);
    current_time_string(created, sizeof(created));
    duration = grp_stats_duration_seconds(stats);

    (void)fprintf(output, "====================================================================\n");
    (void)fprintf(output, "        ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА (ГРП)\n");
    (void)fprintf(output, "                       Вариант 08\n");
    (void)fprintf(output, "====================================================================\n");
    (void)fprintf(output, "Сформирован: %s\n", created);
    (void)fprintf(output, "Измерений: %llu; длительность: %.3f с; событий: %llu",
                  (unsigned long long)stats->sample_count, duration,
                  (unsigned long long)event_count);
    if (grp_engine_events_dropped(engine) > 0U) {
        (void)fprintf(output, " (удалено ранних событий: %llu)",
                      (unsigned long long)grp_engine_events_dropped(engine));
    }
    (void)fprintf(output, "\n");
    (void)fprintf(output, "Текущее состояние: %s\n", grp_status_name(grp_engine_state(engine)));
    if (grp_engine_has_reading(engine)) {
        (void)fprintf(output, "Регулятор: %s; предохранительный клапан: %s\n",
                      grp_regulator_name(grp_engine_last_reading(engine)->regulator),
                      grp_engine_last_reading(engine)->safety_valve_tripped ? "сработал" : "норма");
        if (evaluation != NULL) {
            (void)fprintf(output, "Газоснабжение: %s\n",
                          evaluation->gas_supply_available ? "подаётся" : "прервано");
        }
    } else {
        (void)fprintf(output, "Газоснабжение: нет данных\n");
    }

    (void)fprintf(output, "\n--- Настройки порогов ------------------------------------------------\n");
    (void)fprintf(output, "Уставка Pвых: %.3f %s; предупреждение: +/-%.1f %%; авария: +/-%.1f %%\n",
                  config->setpoint_out_mpa, config->unit_pressure,
                  config->outlet_warn_pct, config->outlet_alarm_pct);
    (void)fprintf(output, "Pвх: %.3f..%.3f %s; загазованность: %.1f/%.1f %s; фильтр: >=%.3f %s\n",
                  config->inlet_warn_low_mpa, config->inlet_warn_high_mpa, config->unit_pressure,
                  config->contamination_warn_pct, config->contamination_alarm_pct,
                  config->unit_contamination, config->filter_warn_kpa, config->unit_filter_dp);

    (void)fprintf(output, "\n--- Производственные показатели --------------------------------------\n");
    (void)fprintf(output, "Суммарный расход газа: %.3f м3\n", stats->total_volume_m3);
    (void)fprintf(output, "Переключений линий: %llu\n",
                  (unsigned long long)grp_engine_line_switch_count(engine));
    (void)fprintf(output, "Прерываний газоснабжения: %llu\n",
                  (unsigned long long)grp_engine_gas_supply_interruptions(engine));
    (void)fprintf(output, "Измерений в состояниях: НОРМА=%llu, ПРЕДУПРЕЖДЕНИЕ=%llu, АВАРИЯ=%llu\n",
                  (unsigned long long)grp_engine_state_sample_count(engine, GRP_STATUS_NORMAL),
                  (unsigned long long)grp_engine_state_sample_count(engine, GRP_STATUS_WARNING),
                  (unsigned long long)grp_engine_state_sample_count(engine, GRP_STATUS_ALARM));

    (void)fprintf(output, "\n--- Статистика параметров за интервал --------------------------------\n");
    (void)fprintf(output, "%-34s %14s %14s %14s  %s\n",
                  "Параметр", "Среднее", "Минимум", "Максимум", "Ед. изм.");
    write_series(output, "Давление на входе", &stats->inlet_pressure, 3, config->unit_pressure);
    write_series(output, "Давление на выходе", &stats->outlet_pressure, 3, config->unit_pressure);
    write_series(output, "Расход газа", &stats->flow, 1, config->unit_flow);
    write_series(output, "Температура газа", &stats->temperature, 1, config->unit_temperature);
    write_series(output, "Загазованность", &stats->contamination, 2, config->unit_contamination);
    write_series(output, "Перепад на фильтре", &stats->filter_dp, 3, config->unit_filter_dp);

    (void)fprintf(output, "\n--- События ГРП и газоснабжения -------------------------------------\n");
    if (event_count == 0U) {
        (void)fprintf(output, "Событий нет.\n");
    } else {
        size_t index;
        (void)fprintf(output, "%-8s %12s  %-18s %-14s %s\n",
                      "ID", "t, с", "Тип", "Уровень", "Сообщение");
        for (index = 0U; index < event_count; ++index) {
            (void)fprintf(output, "%-8llu %12.3f  %-18s %-14s %s\n",
                          (unsigned long long)events[index].id,
                          events[index].timestamp_s,
                          grp_event_type_code(events[index].type),
                          grp_status_code(events[index].severity),
                          events[index].message);
        }
    }

    (void)fprintf(output, "\n====================================================================\n");
    (void)fprintf(output, "Конец отчёта\n");
    (void)fflush(output);

    if (ferror(output)) {
        grp_set_error(err, errsz, "Ошибка записи отчёта");
        return false;
    }
    return true;
}

bool grp_report_save(const GrpEngine *engine, const char *path, char *err, size_t errsz)
{
    FILE *file;
    bool result;

    if (path == NULL || path[0] == '\0') {
        grp_set_error(err, errsz, "Не задан путь для сохранения отчёта");
        return false;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        grp_set_error(err, errsz, "Не удалось открыть файл отчёта '%s': %s",
                      path, strerror(errno));
        return false;
    }

    result = grp_report_write(engine, file, err, errsz);
    if (fclose(file) != 0 && result) {
        grp_set_error(err, errsz, "Не удалось закрыть файл отчёта '%s'", path);
        result = false;
    }
    return result;
}
