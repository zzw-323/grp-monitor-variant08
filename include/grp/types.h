/**
 * @file types.h
 * @brief Базовые типы предметной области газорегуляторного пункта (ГРП).
 */
#ifndef GRP_TYPES_H
#define GRP_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Размер буфера сообщения об ошибке. */
#define GRP_ERROR_SIZE 256U
/** Размер текста события. */
#define GRP_MESSAGE_SIZE 512U
/** Размер строки единицы измерения. */
#define GRP_UNIT_SIZE 24U

/** Уровень состояния: норма, предупреждение, авария. */
typedef enum GrpStatus {
    GRP_STATUS_NORMAL = 0,
    GRP_STATUS_WARNING = 1,
    GRP_STATUS_ALARM = 2
} GrpStatus;

/** Состояние регулятора давления. */
typedef enum GrpRegulatorState {
    GRP_REGULATOR_WORKING = 0,
    GRP_REGULATOR_RESERVE = 1,
    GRP_REGULATOR_FAILED = 2
} GrpRegulatorState;

/** Профиль имитации измерений (паттерн Strategy). */
typedef enum GrpSimProfile {
    GRP_PROFILE_NORMAL = 0,
    GRP_PROFILE_WARNING = 1,
    GRP_PROFILE_EMERGENCY = 2,
    GRP_PROFILE_MIXED = 3
} GrpSimProfile;

/** Одно измерение всех контролируемых параметров ГРП. */
typedef struct GrpReading {
    double timestamp_s;          /**< Момент времени, с. */
    double pressure_in_mpa;      /**< Давление на входе, МПа. */
    double pressure_out_mpa;     /**< Давление на выходе, МПа. */
    double flow_m3h;             /**< Расход газа, м3/ч. */
    double temperature_c;        /**< Температура газа, °C. */
    double contamination_pct;    /**< Загазованность, % НКПР. */
    double filter_dp_kpa;        /**< Перепад давления на фильтре, кПа. */
    GrpRegulatorState regulator;  /**< Состояние регулятора. */
    bool safety_valve_tripped;   /**< Сработал ли предохранительный клапан. */
} GrpReading;

/** Идентификаторы контролируемых датчиков и оборудования. */
typedef enum GrpSensorId {
    GRP_SENSOR_PRESSURE_IN = 0,
    GRP_SENSOR_PRESSURE_OUT,
    GRP_SENSOR_FLOW,
    GRP_SENSOR_TEMPERATURE,
    GRP_SENSOR_CONTAMINATION,
    GRP_SENSOR_FILTER_DP,
    GRP_SENSOR_REGULATOR,
    GRP_SENSOR_SAFETY_VALVE,
    GRP_SENSOR_COUNT
} GrpSensorId;

/** Русское наименование уровня состояния. */
const char *grp_status_name(GrpStatus status);
/** Машинный код уровня состояния для журнала и отчёта. */
const char *grp_status_code(GrpStatus status);

/** Русское наименование состояния регулятора. */
const char *grp_regulator_name(GrpRegulatorState state);
/** Машинный код состояния регулятора. */
const char *grp_regulator_code(GrpRegulatorState state);
/** Разбор кода/наименования регулятора. */
bool grp_regulator_parse(const char *text, GrpRegulatorState *out);

/** Наименование контролируемого параметра. */
const char *grp_sensor_name(GrpSensorId sensor);

/** Машинное имя профиля имитации. */
const char *grp_profile_name(GrpSimProfile profile);
/** Разбор машинного имени профиля имитации. */
bool grp_profile_parse(const char *text, GrpSimProfile *out);

#ifdef __cplusplus
}
#endif

#endif /* GRP_TYPES_H */
