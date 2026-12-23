/**
 * @file source_sim.cpp
 * @brief Имитационный источник измерений: Strategy и Factory Method.
 */
#include "grp/source.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "grp/util.h"

typedef struct GrpSimStrategy GrpSimStrategy;

/** Сигнатура стратегии формирования одного измерения. */
typedef void (*GrpSimGenerateFn)(GrpSimStrategy *strategy, GrpReading *out);

/** Контекст паттерна Strategy: выбранный профиль и состояние генератора. */
struct GrpSimStrategy {
    const char *name;
    GrpSimGenerateFn generate;
    uint32_t rng_state;
    double timestamp_s;
    double interval_s;
    double setpoint_out_mpa;
    uint64_t sample_index;
};

/** Реализация источника-имитатора. */
typedef struct GrpSimImpl {
    GrpSimStrategy strategy;
} GrpSimImpl;

/**
 * Генератор псевдослучайных чисел xorshift32.
 * Детерминирован для заданного seed и не зависит от платформы.
 */
static double sim_uniform(GrpSimStrategy *strategy)
{
    uint32_t x = strategy->rng_state;

    if (x == 0U) {
        x = 0x9E3779B9U;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    strategy->rng_state = x;
    return (double)(x >> 8) / 16777216.0;
}

static void sim_fill_normal(GrpSimStrategy *strategy, GrpReading *out)
{
    out->pressure_in_mpa = 0.46 + 0.06 * sim_uniform(strategy);
    out->pressure_out_mpa = strategy->setpoint_out_mpa * (0.990 + 0.020 * sim_uniform(strategy));
    out->flow_m3h = 1050.0 + 300.0 * sim_uniform(strategy);
    out->temperature_c = 10.0 + 12.0 * sim_uniform(strategy);
    out->contamination_pct = 1.5 + 3.5 * sim_uniform(strategy);
    out->filter_dp_kpa = 1.5 + 2.5 * sim_uniform(strategy);
    out->regulator = GRP_REGULATOR_WORKING;
    out->safety_valve_tripped = false;
}

static void sim_finish(GrpSimStrategy *strategy, GrpReading *out)
{
    out->timestamp_s = strategy->timestamp_s;
    strategy->sample_index += 1U;
    strategy->timestamp_s += strategy->interval_s;
}

static void sim_generate_normal(GrpSimStrategy *strategy, GrpReading *out)
{
    sim_fill_normal(strategy, out);
    sim_finish(strategy, out);
}

static void sim_generate_warning(GrpSimStrategy *strategy, GrpReading *out)
{
    uint64_t phase = strategy->sample_index % 5U;

    sim_fill_normal(strategy, out);
    switch (phase) {
    case 0U:
        out->pressure_in_mpa = 0.25 + 0.03 * sim_uniform(strategy);
        break;
    case 1U:
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.12 + 0.05 * sim_uniform(strategy));
        break;
    case 2U:
        out->filter_dp_kpa = 7.0 + 2.5 * sim_uniform(strategy);
        break;
    case 3U:
        out->contamination_pct = 12.0 + 6.0 * sim_uniform(strategy);
        break;
    default:
        out->pressure_in_mpa = 0.62 + 0.05 * sim_uniform(strategy);
        break;
    }
    sim_finish(strategy, out);
}

static void sim_generate_emergency(GrpSimStrategy *strategy, GrpReading *out)
{
    uint64_t phase = strategy->sample_index % 4U;

    sim_fill_normal(strategy, out);
    switch (phase) {
    case 0U:
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.25 + 0.10 * sim_uniform(strategy));
        break;
    case 1U:
        out->contamination_pct = 22.0 + 8.0 * sim_uniform(strategy);
        out->safety_valve_tripped = true;
        break;
    case 2U:
        out->regulator = GRP_REGULATOR_FAILED;
        break;
    default:
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.30 + 0.10 * sim_uniform(strategy));
        out->contamination_pct = 24.0 + 6.0 * sim_uniform(strategy);
        out->safety_valve_tripped = true;
        break;
    }
    sim_finish(strategy, out);
}

/**
 * Сценарий mixed: норма -> резерв -> предупреждения -> аварии -> восстановление.
 * Период сценария — 24 измерения.
 */
static void sim_generate_mixed(GrpSimStrategy *strategy, GrpReading *out)
{
    uint64_t phase = strategy->sample_index % 24U;

    sim_fill_normal(strategy, out);
    if (phase >= 4U && phase <= 6U) {
        out->regulator = GRP_REGULATOR_RESERVE;
    } else if (phase >= 7U && phase <= 9U) {
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.13 + 0.04 * sim_uniform(strategy));
    } else if (phase >= 10U && phase <= 11U) {
        out->filter_dp_kpa = 7.5 + 2.0 * sim_uniform(strategy);
    } else if (phase >= 12U && phase <= 13U) {
        out->pressure_in_mpa = 0.25 + 0.03 * sim_uniform(strategy);
    } else if (phase >= 14U && phase <= 15U) {
        out->contamination_pct = 12.0 + 6.0 * sim_uniform(strategy);
    } else if (phase >= 16U && phase <= 17U) {
        out->pressure_out_mpa = strategy->setpoint_out_mpa * (1.25 + 0.08 * sim_uniform(strategy));
        out->safety_valve_tripped = true;
    } else if (phase >= 18U && phase <= 19U) {
        out->contamination_pct = 23.0 + 6.0 * sim_uniform(strategy);
        out->safety_valve_tripped = true;
    } else if (phase >= 20U && phase <= 21U) {
        out->regulator = GRP_REGULATOR_FAILED;
    }
    sim_finish(strategy, out);
}

static GrpSourceResult sim_next(GrpReadingSource *source, GrpReading *out,
                                char *err, size_t errsz)
{
    GrpSimImpl *impl;
    GrpSimStrategy *strategy;

    if (source == NULL || source->impl == NULL || out == NULL) {
        grp_set_error(err, errsz, "Некорректный вызов имитационного источника");
        return GRP_SOURCE_ERROR;
    }

    impl = (GrpSimImpl *)source->impl;
    strategy = &impl->strategy;
    if (strategy->generate == NULL) {
        grp_set_error(err, errsz, "Стратегия имитации не инициализирована");
        return GRP_SOURCE_ERROR;
    }
    strategy->generate(strategy, out);
    return GRP_SOURCE_OK;
}

static void sim_destroy(GrpReadingSource *source)
{
    if (source == NULL) {
        return;
    }
    free(source->impl);
    source->impl = NULL;
    free(source);
}

static const GrpReadingSourceOps g_sim_ops = {
    "имитатор (PRNG)",
    sim_next,
    sim_destroy
};

GrpReadingSource *grp_source_create_simulation(const GrpConfig *config,
                                               GrpSimProfile profile,
                                               char *err, size_t errsz)
{
    GrpReadingSource *source;
    GrpSimImpl *impl;
    GrpSimStrategy *strategy;

    if (config == NULL) {
        grp_set_error(err, errsz, "Для имитации не задана конфигурация");
        return NULL;
    }
    if (profile < GRP_PROFILE_NORMAL || profile > GRP_PROFILE_MIXED) {
        grp_set_error(err, errsz, "Неизвестный профиль имитации");
        return NULL;
    }

    source = (GrpReadingSource *)calloc(1U, sizeof(*source));
    impl = (GrpSimImpl *)calloc(1U, sizeof(*impl));
    if (source == NULL || impl == NULL) {
        free(source);
        free(impl);
        grp_set_error(err, errsz, "Недостаточно памяти для создания имитационного источника");
        return NULL;
    }

    strategy = &impl->strategy;
    strategy->rng_state = config->seed != 0U ? config->seed : 0x9E3779B9U;
    strategy->timestamp_s = 0.0;
    strategy->interval_s = config->interval_s;
    strategy->setpoint_out_mpa = config->setpoint_out_mpa;
    strategy->sample_index = 0U;
    strategy->name = grp_profile_name(profile);

    switch (profile) {
    case GRP_PROFILE_NORMAL:
        strategy->generate = sim_generate_normal;
        break;
    case GRP_PROFILE_WARNING:
        strategy->generate = sim_generate_warning;
        break;
    case GRP_PROFILE_EMERGENCY:
        strategy->generate = sim_generate_emergency;
        break;
    case GRP_PROFILE_MIXED:
    default:
        strategy->generate = sim_generate_mixed;
        break;
    }

    source->ops = &g_sim_ops;
    source->impl = impl;
    return source;
}
