/**
 * @file config.cpp
 * @brief Загрузка, разбор и проверка конфигурации.
 */
#include "grp/config.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/util.h"

#define GRP_CONFIG_LINE_MAX 1024U

static bool set_unit(char *destination, const char *value)
{
    size_t length;

    if (value == NULL) {
        return false;
    }
    length = strlen(value);
    if (length == 0U || length >= GRP_UNIT_SIZE) {
        return false;
    }
    memcpy(destination, value, length + 1U);
    return true;
}

static bool apply_double(const char *value, double *destination, const char *key,
                         char *err, size_t errsz)
{
    if (!grp_parse_double(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое числовое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

static bool apply_bool(const char *value, bool *destination, const char *key,
                       char *err, size_t errsz)
{
    if (!grp_parse_bool(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое логическое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

static bool apply_u32(const char *value, uint32_t *destination, const char *key,
                      char *err, size_t errsz)
{
    if (!grp_parse_u32(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое целое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

static bool apply_size(const char *value, size_t *destination, const char *key,
                       char *err, size_t errsz)
{
    if (!grp_parse_size(value, destination)) {
        grp_set_error(err, errsz, "Недопустимое целое значение '%s' для параметра '%s'", value, key);
        return false;
    }
    return true;
}

void grp_config_init_defaults(GrpConfig *config)
{
    if (config == NULL) {
        return;
    }

    memset(config, 0, sizeof(*config));

    config->setpoint_out_mpa = 0.300;

    config->inlet_warn_low_mpa = 0.300;
    config->inlet_warn_high_mpa = 0.600;
    config->outlet_warn_pct = 10.0;
    config->outlet_alarm_pct = 20.0;
    config->contamination_warn_pct = 10.0;
    config->contamination_alarm_pct = 20.0;
    config->filter_warn_kpa = 6.0;

    config->flow_warn_enabled = false;
    config->flow_warn_low_m3h = 100.0;
    config->flow_warn_high_m3h = 2000.0;

    config->temperature_warn_enabled = false;
    config->temperature_warn_low_c = -10.0;
    config->temperature_warn_high_c = 50.0;

    config->seed = 20260808U;
    config->interval_s = 1.0;
    config->default_cycles = 24U;
    config->default_profile = GRP_PROFILE_MIXED;
    config->history_limit = 4096U;

    (void)set_unit(config->unit_pressure, "МПа");
    (void)set_unit(config->unit_flow, "м³/ч");
    (void)set_unit(config->unit_temperature, "°C");
    (void)set_unit(config->unit_contamination, "% НКПР");
    (void)set_unit(config->unit_filter_dp, "кПа");
}

bool grp_config_apply_value(GrpConfig *config, const char *key, const char *value,
                            char *err, size_t errsz)
{
    char key_buffer[64];
    char value_buffer[512];
    size_t key_length;
    size_t value_length;

    if (config == NULL || key == NULL || value == NULL) {
        grp_set_error(err, errsz, "Внутренняя ошибка: пустой ключ или значение конфигурации");
        return false;
    }

    key_length = strlen(key);
    value_length = strlen(value);
    if (key_length == 0U || key_length >= sizeof(key_buffer)) {
        grp_set_error(err, errsz, "Недопустимая длина имени параметра");
        return false;
    }
    if (value_length >= sizeof(value_buffer)) {
        grp_set_error(err, errsz, "Слишком длинное значение параметра '%s'", key);
        return false;
    }

    memcpy(key_buffer, key, key_length + 1U);
    memcpy(value_buffer, value, value_length + 1U);
    (void)grp_trim(key_buffer);
    (void)grp_trim(value_buffer);

    if (grp_str_ieq(key_buffer, "setpoint_out_mpa")) {
        return apply_double(value_buffer, &config->setpoint_out_mpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "inlet_warn_low_mpa")) {
        return apply_double(value_buffer, &config->inlet_warn_low_mpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "inlet_warn_high_mpa")) {
        return apply_double(value_buffer, &config->inlet_warn_high_mpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "outlet_warn_pct")) {
        return apply_double(value_buffer, &config->outlet_warn_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "outlet_alarm_pct")) {
        return apply_double(value_buffer, &config->outlet_alarm_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "contamination_warn_pct")) {
        return apply_double(value_buffer, &config->contamination_warn_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "contamination_alarm_pct")) {
        return apply_double(value_buffer, &config->contamination_alarm_pct, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "filter_warn_kpa")) {
        return apply_double(value_buffer, &config->filter_warn_kpa, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "flow_warn_enabled")) {
        return apply_bool(value_buffer, &config->flow_warn_enabled, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "flow_warn_low_m3h")) {
        return apply_double(value_buffer, &config->flow_warn_low_m3h, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "flow_warn_high_m3h")) {
        return apply_double(value_buffer, &config->flow_warn_high_m3h, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "temperature_warn_enabled")) {
        return apply_bool(value_buffer, &config->temperature_warn_enabled, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "temperature_warn_low_c")) {
        return apply_double(value_buffer, &config->temperature_warn_low_c, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "temperature_warn_high_c")) {
        return apply_double(value_buffer, &config->temperature_warn_high_c, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "seed")) {
        return apply_u32(value_buffer, &config->seed, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "interval_s")) {
        return apply_double(value_buffer, &config->interval_s, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "default_cycles")) {
        return apply_u32(value_buffer, &config->default_cycles, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "history_limit")) {
        return apply_size(value_buffer, &config->history_limit, key_buffer, err, errsz);
    }
    if (grp_str_ieq(key_buffer, "profile")) {
        if (!grp_profile_parse(value_buffer, &config->default_profile)) {
            grp_set_error(err, errsz,
                          "Неизвестный профиль имитации '%s' (допустимо: normal, warning, emergency, mixed)",
                          value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_pressure")) {
        if (!set_unit(config->unit_pressure, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица давления '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_flow")) {
        if (!set_unit(config->unit_flow, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица расхода '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_temperature")) {
        if (!set_unit(config->unit_temperature, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица температуры '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_contamination")) {
        if (!set_unit(config->unit_contamination, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица загазованности '%s'", value_buffer);
            return false;
        }
        return true;
    }
    if (grp_str_ieq(key_buffer, "unit_filter_dp")) {
        if (!set_unit(config->unit_filter_dp, value_buffer)) {
            grp_set_error(err, errsz, "Недопустимая единица перепада давления '%s'", value_buffer);
            return false;
        }
        return true;
    }

    grp_set_error(err, errsz, "Неизвестный параметр конфигурации: '%s'", key_buffer);
    return false;
}

bool grp_config_validate(const GrpConfig *config, char *err, size_t errsz)
{
    if (config == NULL) {
        grp_set_error(err, errsz, "Конфигурация не задана");
        return false;
    }

    if (!isfinite(config->setpoint_out_mpa) || config->setpoint_out_mpa <= 0.0) {
        grp_set_error(err, errsz, "Уставка давления на выходе должна быть больше нуля");
        return false;
    }
    if (!isfinite(config->inlet_warn_low_mpa) || !isfinite(config->inlet_warn_high_mpa) ||
        config->inlet_warn_low_mpa < 0.0 || config->inlet_warn_low_mpa >= config->inlet_warn_high_mpa) {
        grp_set_error(err, errsz, "Границы предупреждения по входному давлению заданы неверно");
        return false;
    }
    if (!isfinite(config->outlet_warn_pct) || !isfinite(config->outlet_alarm_pct) ||
        config->outlet_warn_pct <= 0.0 || config->outlet_warn_pct >= config->outlet_alarm_pct) {
        grp_set_error(err, errsz, "Пороги отклонения выходного давления заданы неверно");
        return false;
    }
    if (!isfinite(config->contamination_warn_pct) || !isfinite(config->contamination_alarm_pct) ||
        config->contamination_warn_pct < 0.0 ||
        config->contamination_warn_pct >= config->contamination_alarm_pct ||
        config->contamination_alarm_pct > 100.0) {
        grp_set_error(err, errsz, "Пороги загазованности заданы неверно");
        return false;
    }
    if (!isfinite(config->filter_warn_kpa) || config->filter_warn_kpa <= 0.0) {
        grp_set_error(err, errsz, "Порог засорения фильтра должен быть больше нуля");
        return false;
    }
    if (config->flow_warn_enabled) {
        if (!isfinite(config->flow_warn_low_m3h) || !isfinite(config->flow_warn_high_m3h) ||
            config->flow_warn_low_m3h < 0.0 || config->flow_warn_low_m3h >= config->flow_warn_high_m3h) {
            grp_set_error(err, errsz, "Границы предупреждения по расходу заданы неверно");
            return false;
        }
    }
    if (config->temperature_warn_enabled) {
        if (!isfinite(config->temperature_warn_low_c) || !isfinite(config->temperature_warn_high_c) ||
            config->temperature_warn_low_c >= config->temperature_warn_high_c) {
            grp_set_error(err, errsz, "Границы предупреждения по температуре заданы неверно");
            return false;
        }
    }
    if (!isfinite(config->interval_s) || config->interval_s <= 0.0 || config->interval_s > 86400.0) {
        grp_set_error(err, errsz, "Шаг времени имитации должен быть в диапазоне (0; 86400] с");
        return false;
    }
    if (config->default_cycles == 0U || config->default_cycles > 10000000U) {
        grp_set_error(err, errsz, "Число циклов по умолчанию должно быть в диапазоне 1..10000000");
        return false;
    }
    if (config->history_limit == 0U || config->history_limit > 10000000U) {
        grp_set_error(err, errsz, "Размер истории событий должен быть в диапазоне 1..10000000");
        return false;
    }
    if (config->default_profile < GRP_PROFILE_NORMAL || config->default_profile > GRP_PROFILE_MIXED) {
        grp_set_error(err, errsz, "Неизвестный профиль имитации");
        return false;
    }
    if (config->unit_pressure[0] == '\0' || config->unit_flow[0] == '\0' ||
        config->unit_temperature[0] == '\0' || config->unit_contamination[0] == '\0' ||
        config->unit_filter_dp[0] == '\0') {
        grp_set_error(err, errsz, "Единицы измерения должны быть непустыми");
        return false;
    }
    return true;
}

static bool known_section(const char *section)
{
    return grp_str_ieq(section, "grp") || grp_str_ieq(section, "thresholds") ||
           grp_str_ieq(section, "simulation") || grp_str_ieq(section, "units");
}

static void strip_comment(char *line)
{
    char *hash = strchr(line, '#');
    if (hash != NULL) {
        *hash = '\0';
    }
}

bool grp_config_load(const char *path, GrpConfig *config, char *err, size_t errsz)
{
    FILE *file;
    char line[GRP_CONFIG_LINE_MAX];
    char error_buffer[GRP_ERROR_SIZE];
    unsigned long line_number = 0UL;

    if (path == NULL || config == NULL) {
        grp_set_error(err, errsz, "Не задан путь к файлу конфигурации");
        return false;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        grp_set_error(err, errsz, "Не удалось открыть файл конфигурации '%s': %s", path, strerror(errno));
        return false;
    }

    while (fgets(line, (int)sizeof(line), file) != NULL) {
        char *equals;
        char *key;
        char *value;

        ++line_number;

        if (!strchr(line, '\n') && !feof(file)) {
            grp_set_error(err, errsz, "%s:%lu: строка конфигурации слишком длинная", path, line_number);
            fclose(file);
            return false;
        }

        if (line_number == 1UL && strncmp(line, "\xEF\xBB\xBF", 3U) == 0) {
            memmove(line, line + 3, strlen(line + 3) + 1U);
        }

        strip_comment(line);
        (void)grp_trim(line);

        if (line[0] == '\0' || line[0] == ';') {
            continue;
        }

        if (line[0] == '[') {
            char *closing = strchr(line, ']');
            if (closing == NULL || closing[1] != '\0') {
                grp_set_error(err, errsz, "%s:%lu: некорректная запись секции", path, line_number);
                fclose(file);
                return false;
            }
            *closing = '\0';
            (void)grp_trim(line + 1);
            if (!known_section(line + 1)) {
                grp_set_error(err, errsz, "%s:%lu: неизвестная секция '[%s]'", path, line_number, line + 1);
                fclose(file);
                return false;
            }
            continue;
        }

        equals = strchr(line, '=');
        if (equals == NULL) {
            grp_set_error(err, errsz, "%s:%lu: ожидается запись вида key=value", path, line_number);
            fclose(file);
            return false;
        }

        *equals = '\0';
        key = grp_trim(line);
        value = grp_trim(equals + 1);
        if (key[0] == '\0') {
            grp_set_error(err, errsz, "%s:%lu: пустое имя параметра", path, line_number);
            fclose(file);
            return false;
        }

        error_buffer[0] = '\0';
        if (!grp_config_apply_value(config, key, value, error_buffer, sizeof(error_buffer))) {
            grp_set_error(err, errsz, "%s:%lu: %s", path, line_number,
                          error_buffer[0] != '\0' ? error_buffer : "ошибка разбора параметра");
            fclose(file);
            return false;
        }
    }

    if (ferror(file)) {
        grp_set_error(err, errsz, "Ошибка чтения файла конфигурации '%s'", path);
        fclose(file);
        return false;
    }
    fclose(file);

    if (!grp_config_validate(config, error_buffer, sizeof(error_buffer))) {
        grp_set_error(err, errsz, "%s: %s", path,
                      error_buffer[0] != '\0' ? error_buffer : "некорректная конфигурация");
        return false;
    }
    return true;
}
