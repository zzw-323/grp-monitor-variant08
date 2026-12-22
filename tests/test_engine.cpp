#include "grp/engine.h"
#include "test_support.h"

#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace {

GrpReading warning_reading(double timestamp_s)
{
    GrpReading reading = grp_test::normal_reading(timestamp_s);
    reading.pressure_out_mpa = 0.300 * 1.15;
    return reading;
}

GrpReading alarm_reading(double timestamp_s)
{
    GrpReading reading = grp_test::normal_reading(timestamp_s);
    reading.pressure_out_mpa = 0.300 * 1.25;
    return reading;
}

} // namespace

class EngineTest : public ::testing::Test {
protected:
    GrpConfig config;
    GrpEventBus *bus = nullptr;
    grp_test::CaptureObserver observer;
    GrpEngine *engine = nullptr;

    void SetUp() override
    {
        char error[GRP_ERROR_SIZE] = {};
        config = grp_test::default_config();
        bus = grp_event_bus_create();
        ASSERT_NE(nullptr, bus);
        ASSERT_TRUE(grp_event_bus_subscribe(bus, &observer.base));
        engine = grp_engine_create(&config, bus, error, sizeof(error));
        ASSERT_NE(nullptr, engine) << error;
    }

    void TearDown() override
    {
        grp_engine_destroy(engine);
        grp_event_bus_destroy(bus);
    }

    void send(const GrpReading &reading)
    {
        char error[GRP_ERROR_SIZE] = {};
        ASSERT_TRUE(grp_engine_process(engine, &reading, error, sizeof(error))) << error;
    }
};

TEST_F(EngineTest, NormalReadingPublishesReadingEvent)
{
    send(grp_test::normal_reading(0.0));

    ASSERT_EQ(1U, observer.events.size());
    EXPECT_EQ(GRP_EVENT_READING, observer.events[0].type);
    EXPECT_EQ(GRP_STATUS_NORMAL, observer.events[0].severity);
    EXPECT_EQ(1U, observer.events[0].id);
    EXPECT_NE(std::string(observer.events[0].message).find("Pвх="), std::string::npos);
    EXPECT_NE(std::string(observer.events[0].message).find("состояние=НОРМА"), std::string::npos);
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
    EXPECT_TRUE(grp_engine_has_reading(engine));
    EXPECT_EQ(1U, grp_engine_statistics(engine)->sample_count);
}

TEST_F(EngineTest, ThresholdTransitionsPublishParameterAndStateEvents)
{
    send(grp_test::normal_reading(0.0));
    send(warning_reading(1.0));
    EXPECT_EQ(GRP_STATUS_WARNING, grp_engine_state(engine));
    EXPECT_EQ(4U, observer.events.size());

    send(alarm_reading(2.0));
    EXPECT_EQ(GRP_STATUS_ALARM, grp_engine_state(engine));
    EXPECT_EQ(7U, observer.events.size());

    send(grp_test::normal_reading(3.0));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
    EXPECT_EQ(10U, observer.events.size());

    EXPECT_EQ(4U, grp_test::count_events_of_type(observer.events, GRP_EVENT_READING));
    EXPECT_EQ(3U, grp_test::count_events_of_type(observer.events, GRP_EVENT_PARAM_CHANGE));
    EXPECT_EQ(3U, grp_test::count_events_of_type(observer.events, GRP_EVENT_STATE_CHANGE));

    for (std::size_t index = 0U; index < observer.events.size(); ++index) {
        EXPECT_EQ(index + 1U, observer.events[index].id);
    }
    EXPECT_EQ(2U, grp_engine_state_sample_count(engine, GRP_STATUS_NORMAL));
    EXPECT_EQ(1U, grp_engine_state_sample_count(engine, GRP_STATUS_WARNING));
    EXPECT_EQ(1U, grp_engine_state_sample_count(engine, GRP_STATUS_ALARM));
}

TEST_F(EngineTest, LineSwitchesOnlyCountWorkingReserveTransitions)
{
    GrpReading reading = grp_test::normal_reading(0.0);
    send(reading);

    reading = grp_test::normal_reading(1.0);
    reading.regulator = GRP_REGULATOR_RESERVE;
    send(reading);
    EXPECT_EQ(1U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));

    send(grp_test::normal_reading(2.0));
    EXPECT_EQ(2U, grp_engine_line_switch_count(engine));

    reading = grp_test::normal_reading(3.0);
    reading.regulator = GRP_REGULATOR_FAILED;
    send(reading);
    EXPECT_EQ(2U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(GRP_STATUS_ALARM, grp_engine_state(engine));

    reading = grp_test::normal_reading(4.0);
    reading.regulator = GRP_REGULATOR_RESERVE;
    send(reading);
    EXPECT_EQ(2U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));

    EXPECT_EQ(2U, grp_test::count_events_of_type(observer.events, GRP_EVENT_LINE_SWITCH));
}

TEST_F(EngineTest, InitialReserveIsNotCountedAsObservedSwitch)
{
    GrpReading reading = grp_test::normal_reading(0.0);
    reading.regulator = GRP_REGULATOR_RESERVE;

    send(reading);

    EXPECT_EQ(0U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(0U, grp_test::count_events_of_type(observer.events, GRP_EVENT_LINE_SWITCH));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
}

TEST_F(EngineTest, FailureAndValveEventsCutAndRestoreGasSupply)
{
    send(grp_test::normal_reading(0.0));

    GrpReading emergency = grp_test::normal_reading(1.0);
    emergency.regulator = GRP_REGULATOR_FAILED;
    emergency.safety_valve_tripped = true;
    send(emergency);

    EXPECT_EQ(GRP_STATUS_ALARM, grp_engine_state(engine));
    EXPECT_EQ(1U, grp_engine_gas_supply_interruptions(engine));
    EXPECT_FALSE(grp_engine_last_evaluation(engine)->gas_supply_available);
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_REGULATOR_FAILURE));
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_SAFETY_VALVE));
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_GAS_SUPPLY_LOST));

    const std::size_t events_after_emergency = observer.events.size();
    send(emergency);
    EXPECT_EQ(events_after_emergency + 1U, observer.events.size());
    EXPECT_EQ(GRP_EVENT_READING, observer.events.back().type);
    EXPECT_EQ(1U, grp_engine_gas_supply_interruptions(engine));

    send(grp_test::normal_reading(2.0));
    EXPECT_EQ(GRP_STATUS_NORMAL, grp_engine_state(engine));
    EXPECT_EQ(1U, grp_engine_gas_supply_interruptions(engine));
    EXPECT_TRUE(grp_engine_last_evaluation(engine)->gas_supply_available);
    EXPECT_EQ(1U, grp_test::count_events_of_type(observer.events, GRP_EVENT_GAS_SUPPLY_RESTORED));
}

TEST_F(EngineTest, HistoryLimitDropsOldEventsAndCountsThem)
{
    grp_engine_destroy(engine);
    engine = nullptr;

    char error[GRP_ERROR_SIZE] = {};
    config.history_limit = 5U;
    engine = grp_engine_create(&config, bus, error, sizeof(error));
    ASSERT_NE(nullptr, engine) << error;

    for (int index = 0; index < 10; ++index) {
        send(grp_test::normal_reading(static_cast<double>(index)));
    }

    EXPECT_EQ(10U, observer.events.size());
    size_t stored = 0U;
    const GrpEvent *events = grp_engine_events(engine, &stored);
    EXPECT_EQ(5U, stored);
    EXPECT_EQ(5U, grp_engine_events_dropped(engine));
    ASSERT_NE(nullptr, events);
    EXPECT_EQ(6U, events[0].id);
    EXPECT_EQ(10U, events[4].id);
}

TEST_F(EngineTest, ResetIntervalPreservesCurrentStateAsBaseline)
{
    send(warning_reading(0.0));
    EXPECT_EQ(GRP_STATUS_WARNING, grp_engine_state(engine));
    const std::size_t warning_events = observer.events.size();
    EXPECT_GE(warning_events, 2U);

    grp_engine_reset_interval(engine);
    EXPECT_EQ(0U, grp_engine_statistics(engine)->sample_count);
    size_t event_count = 0U;
    (void)grp_engine_events(engine, &event_count);
    EXPECT_EQ(0U, event_count);
    EXPECT_EQ(0U, grp_engine_line_switch_count(engine));
    EXPECT_EQ(0U, grp_engine_state_sample_count(engine, GRP_STATUS_WARNING));
    EXPECT_TRUE(grp_engine_has_reading(engine));
    EXPECT_EQ(GRP_STATUS_WARNING, grp_engine_state(engine));

    const std::size_t before = observer.events.size();
    send(warning_reading(1.0));
    EXPECT_EQ(before + 1U, observer.events.size());
    EXPECT_EQ(GRP_EVENT_READING, observer.events.back().type);
    EXPECT_EQ(1U, grp_engine_statistics(engine)->sample_count);
}

TEST_F(EngineTest, RejectsNonFiniteReading)
{
    GrpReading reading = grp_test::normal_reading(0.0);
    reading.pressure_out_mpa = std::numeric_limits<double>::quiet_NaN();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_engine_process(engine, &reading, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("NaN"), std::string::npos);
    EXPECT_FALSE(grp_engine_has_reading(engine));
    EXPECT_TRUE(observer.events.empty());
}

TEST_F(EngineTest, IntegratesGasVolumeOverTime)
{
    GrpReading first = grp_test::normal_reading(0.0);
    GrpReading second = grp_test::normal_reading(3600.0);
    first.flow_m3h = 1000.0;
    second.flow_m3h = 2000.0;

    send(first);
    send(second);

    EXPECT_EQ(2U, grp_engine_statistics(engine)->sample_count);
    EXPECT_DOUBLE_EQ(1500.0, grp_engine_statistics(engine)->total_volume_m3);
    EXPECT_DOUBLE_EQ(1500.0, grp_series_average(&grp_engine_statistics(engine)->flow));
    EXPECT_DOUBLE_EQ(3600.0, grp_stats_duration_seconds(grp_engine_statistics(engine)));
}
