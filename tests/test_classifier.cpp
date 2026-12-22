#include "grp/classifier.h"
#include "test_support.h"

#include <cmath>
#include <string>

namespace {

GrpEvaluation evaluate(const GrpConfig &config, const GrpReading &reading)
{
    GrpEvaluation evaluation{};
    grp_classify_reading(&config, &reading, &evaluation);
    return evaluation;
}

} // namespace

TEST(ClassifierTest, NormalReadingIsNormalAndSupplied)
{
    const GrpConfig config = grp_test::default_config();
    const GrpReading reading = grp_test::normal_reading();
    const GrpEvaluation evaluation = evaluate(config, reading);

    EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.overall);
    EXPECT_TRUE(evaluation.gas_supply_available);
    EXPECT_NEAR(0.0, evaluation.outlet_deviation_pct, 1e-9);
    for (int index = 0; index < static_cast<int>(GRP_SENSOR_COUNT); ++index) {
        EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.sensor[index]) << index;
    }
}

TEST(ClassifierTest, InletPressureBoundaries)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.pressure_in_mpa = 0.299;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.pressure_in_mpa = 0.300;
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);
    reading.pressure_in_mpa = 0.600;
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);
    reading.pressure_in_mpa = 0.601;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
}

TEST(ClassifierTest, OutletDeviationLevels)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.pressure_out_mpa = 0.300 * 1.099; // +9.9 %
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);

    reading.pressure_out_mpa = 0.300 * 0.88; // -12 %
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);

    reading.pressure_out_mpa = 0.300 * 1.15; // +15 %
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);

    reading.pressure_out_mpa = 0.300 * 1.21; // +21 %
    const GrpEvaluation alarm = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_ALARM, alarm.overall);
    EXPECT_EQ(GRP_STATUS_ALARM, alarm.sensor[GRP_SENSOR_PRESSURE_OUT]);
    EXPECT_NEAR(21.0, alarm.outlet_deviation_pct, 1e-6);
}

TEST(ClassifierTest, ContaminationThresholdsAreStrict)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.contamination_pct = 10.0;
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);
    reading.contamination_pct = 10.01;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.contamination_pct = 20.0;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.contamination_pct = 20.01;
    EXPECT_EQ(GRP_STATUS_ALARM, evaluate(config, reading).overall);
}

TEST(ClassifierTest, FilterAndRegulatorRules)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();

    reading.filter_dp_kpa = 6.0;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);
    reading.filter_dp_kpa = 2.4;

    reading.regulator = GRP_REGULATOR_RESERVE;
    GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.overall);
    EXPECT_TRUE(evaluation.gas_supply_available);
    EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.sensor[GRP_SENSOR_REGULATOR]);

    reading.regulator = GRP_REGULATOR_FAILED;
    evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.overall);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.sensor[GRP_SENSOR_REGULATOR]);
    EXPECT_FALSE(evaluation.gas_supply_available);
}

TEST(ClassifierTest, SafetyValveTriggersAlarmAndCutsSupply)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();
    reading.safety_valve_tripped = true;

    const GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.overall);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.sensor[GRP_SENSOR_SAFETY_VALVE]);
    EXPECT_FALSE(evaluation.gas_supply_available);
}

TEST(ClassifierTest, OptionalFlowAndTemperatureBounds)
{
    GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();
    reading.flow_m3h = 4000.0;
    reading.temperature_c = 80.0;

    EXPECT_EQ(GRP_STATUS_NORMAL, evaluate(config, reading).overall);

    config.flow_warn_enabled = true;
    config.flow_warn_low_m3h = 100.0;
    config.flow_warn_high_m3h = 2000.0;
    EXPECT_EQ(GRP_STATUS_WARNING, evaluate(config, reading).overall);

    config.temperature_warn_enabled = true;
    config.temperature_warn_low_c = 0.0;
    config.temperature_warn_high_c = 60.0;
    const GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_FLOW]);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_TEMPERATURE]);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.overall);
}

TEST(ClassifierTest, OverallSeverityIsMaximumOverSensors)
{
    const GrpConfig config = grp_test::default_config();
    GrpReading reading = grp_test::normal_reading();
    reading.pressure_in_mpa = 0.2;       // warning
    reading.contamination_pct = 25.0;    // alarm
    reading.filter_dp_kpa = 8.0;         // warning

    const GrpEvaluation evaluation = evaluate(config, reading);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_PRESSURE_IN]);
    EXPECT_EQ(GRP_STATUS_WARNING, evaluation.sensor[GRP_SENSOR_FILTER_DP]);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.sensor[GRP_SENSOR_CONTAMINATION]);
    EXPECT_EQ(GRP_STATUS_ALARM, evaluation.overall);
}

TEST(ClassifierTest, FormatsValuesWithConfiguredUnits)
{
    const GrpConfig config = grp_test::default_config();
    const GrpReading reading = grp_test::normal_reading();
    char buffer[128] = {};

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_PRESSURE_OUT, buffer, sizeof(buffer));
    EXPECT_STREQ("0.300 МПа", buffer);

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_FLOW, buffer, sizeof(buffer));
    EXPECT_STREQ("1200.0 м³/ч", buffer);

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_REGULATOR, buffer, sizeof(buffer));
    EXPECT_STREQ("рабочая", buffer);

    grp_format_sensor_value(&config, &reading, GRP_SENSOR_SAFETY_VALVE, buffer, sizeof(buffer));
    EXPECT_STREQ("норма", buffer);
}
