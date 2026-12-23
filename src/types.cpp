/**
 * @file types.cpp
 * @brief Строковые представления и разбор перечислений предметной области.
 */
#include "grp/types.h"
#include "grp/util.h"

#include <string.h>

const char *grp_status_name(GrpStatus status)
{
    switch (status) {
    case GRP_STATUS_NORMAL:
        return "НОРМА";
    case GRP_STATUS_WARNING:
        return "ПРЕДУПРЕЖДЕНИЕ";
    case GRP_STATUS_ALARM:
        return "АВАРИЯ";
    default:
        return "НЕИЗВЕСТНО";
    }
}

const char *grp_status_code(GrpStatus status)
{
    switch (status) {
    case GRP_STATUS_NORMAL:
        return "NORMAL";
    case GRP_STATUS_WARNING:
        return "WARNING";
    case GRP_STATUS_ALARM:
        return "ALARM";
    default:
        return "UNKNOWN";
    }
}

const char *grp_regulator_name(GrpRegulatorState state)
{
    switch (state) {
    case GRP_REGULATOR_WORKING:
        return "рабочая";
    case GRP_REGULATOR_RESERVE:
        return "резервная";
    case GRP_REGULATOR_FAILED:
        return "отказ";
    default:
        return "неизвестно";
    }
}

const char *grp_regulator_code(GrpRegulatorState state)
{
    switch (state) {
    case GRP_REGULATOR_WORKING:
        return "working";
    case GRP_REGULATOR_RESERVE:
        return "reserve";
    case GRP_REGULATOR_FAILED:
        return "failed";
    default:
        return "unknown";
    }
}

bool grp_regulator_parse(const char *text, GrpRegulatorState *out)
{
    if (text == NULL || out == NULL) {
        return false;
    }

    if (grp_str_ieq(text, "working") || strcmp(text, "рабочая") == 0 || strcmp(text, "0") == 0) {
        *out = GRP_REGULATOR_WORKING;
        return true;
    }
    if (grp_str_ieq(text, "reserve") || strcmp(text, "резервная") == 0 || strcmp(text, "1") == 0) {
        *out = GRP_REGULATOR_RESERVE;
        return true;
    }
    if (grp_str_ieq(text, "failed") || strcmp(text, "отказ") == 0 || strcmp(text, "2") == 0) {
        *out = GRP_REGULATOR_FAILED;
        return true;
    }
    return false;
}

const char *grp_sensor_name(GrpSensorId sensor)
{
    switch (sensor) {
    case GRP_SENSOR_PRESSURE_IN:
        return "Давление на входе";
    case GRP_SENSOR_PRESSURE_OUT:
        return "Давление на выходе";
    case GRP_SENSOR_FLOW:
        return "Расход газа";
    case GRP_SENSOR_TEMPERATURE:
        return "Температура газа";
    case GRP_SENSOR_CONTAMINATION:
        return "Загазованность";
    case GRP_SENSOR_FILTER_DP:
        return "Перепад давления на фильтре";
    case GRP_SENSOR_REGULATOR:
        return "Регулятор давления";
    case GRP_SENSOR_SAFETY_VALVE:
        return "Предохранительный клапан";
    case GRP_SENSOR_COUNT:
    default:
        return "Неизвестный параметр";
    }
}

const char *grp_profile_name(GrpSimProfile profile)
{
    switch (profile) {
    case GRP_PROFILE_NORMAL:
        return "normal";
    case GRP_PROFILE_WARNING:
        return "warning";
    case GRP_PROFILE_EMERGENCY:
        return "emergency";
    case GRP_PROFILE_MIXED:
        return "mixed";
    default:
        return "unknown";
    }
}

bool grp_profile_parse(const char *text, GrpSimProfile *out)
{
    if (text == NULL || out == NULL) {
        return false;
    }

    if (grp_str_ieq(text, "normal")) {
        *out = GRP_PROFILE_NORMAL;
        return true;
    }
    if (grp_str_ieq(text, "warning")) {
        *out = GRP_PROFILE_WARNING;
        return true;
    }
    if (grp_str_ieq(text, "emergency")) {
        *out = GRP_PROFILE_EMERGENCY;
        return true;
    }
    if (grp_str_ieq(text, "mixed")) {
        *out = GRP_PROFILE_MIXED;
        return true;
    }
    return false;
}
