#include "grp/stats.h"
#include "test_support.h"

TEST(StatsTest, EmptyStatisticsAreZero)
{
    GrpStatistics stats;

    grp_stats_reset(&stats);
    EXPECT_EQ(0U, stats.sample_count);
    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    EXPECT_DOUBLE_EQ(0.0, grp_series_average(&stats.flow));
    EXPECT_DOUBLE_EQ(0.0, grp_stats_duration_seconds(&stats));
}

TEST(StatsTest, AccumulatesMinMaxAverageAndDuration)
{
    GrpStatistics stats;
    GrpReading first = grp_test::normal_reading(0.0);
    GrpReading second = grp_test::normal_reading(3600.0);
    GrpReading third = grp_test::normal_reading(7200.0);

    grp_stats_reset(&stats);
    first.flow_m3h = 1000.0;
    second.flow_m3h = 2000.0;
    third.flow_m3h = 1500.0;
    first.temperature_c = 10.0;
    second.temperature_c = 20.0;
    third.temperature_c = 30.0;

    grp_stats_add(&stats, &first, nullptr, false);
    grp_stats_add(&stats, &second, &first, true);
    grp_stats_add(&stats, &third, &second, true);

    EXPECT_EQ(3U, stats.sample_count);
    EXPECT_DOUBLE_EQ(0.0, stats.first_timestamp_s);
    EXPECT_DOUBLE_EQ(7200.0, stats.last_timestamp_s);
    EXPECT_DOUBLE_EQ(7200.0, grp_stats_duration_seconds(&stats));
    EXPECT_DOUBLE_EQ(1000.0, stats.flow.minimum);
    EXPECT_DOUBLE_EQ(2000.0, stats.flow.maximum);
    EXPECT_DOUBLE_EQ(1500.0, grp_series_average(&stats.flow));
    EXPECT_DOUBLE_EQ(10.0, stats.temperature.minimum);
    EXPECT_DOUBLE_EQ(30.0, stats.temperature.maximum);
    EXPECT_DOUBLE_EQ(20.0, grp_series_average(&stats.temperature));
    EXPECT_EQ(3U, stats.flow.count);
    EXPECT_EQ(3U, stats.temperature.count);
}

TEST(StatsTest, IntegratesFlowWithTrapezoidRule)
{
    GrpStatistics stats;
    GrpReading first = grp_test::normal_reading(0.0);
    GrpReading second = grp_test::normal_reading(3600.0);
    GrpReading third = grp_test::normal_reading(7200.0);

    grp_stats_reset(&stats);
    first.flow_m3h = 1000.0;
    second.flow_m3h = 2000.0;
    third.flow_m3h = 1000.0;

    grp_stats_add(&stats, &first, nullptr, false);
    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    grp_stats_add(&stats, &second, &first, true);
    EXPECT_DOUBLE_EQ(1500.0, stats.total_volume_m3);
    grp_stats_add(&stats, &third, &second, true);
    EXPECT_DOUBLE_EQ(3000.0, stats.total_volume_m3);
}

TEST(StatsTest, NonPositiveIntervalsDoNotContributeVolume)
{
    GrpStatistics stats;
    GrpReading first = grp_test::normal_reading(10.0);
    GrpReading second = grp_test::normal_reading(10.0);
    GrpReading third = grp_test::normal_reading(5.0);

    grp_stats_reset(&stats);
    grp_stats_add(&stats, &first, nullptr, false);
    grp_stats_add(&stats, &second, &first, true);
    grp_stats_add(&stats, &third, &second, true);

    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    EXPECT_EQ(3U, stats.sample_count);
    EXPECT_DOUBLE_EQ(0.0, grp_stats_duration_seconds(&stats));
}

TEST(StatsTest, ResetClearsAllSeries)
{
    GrpStatistics stats;
    GrpReading reading = grp_test::normal_reading(0.0);

    grp_stats_reset(&stats);
    grp_stats_add(&stats, &reading, nullptr, false);
    grp_stats_reset(&stats);

    EXPECT_EQ(0U, stats.sample_count);
    EXPECT_EQ(0U, stats.flow.count);
    EXPECT_DOUBLE_EQ(0.0, stats.total_volume_m3);
    EXPECT_DOUBLE_EQ(0.0, stats.first_timestamp_s);
    EXPECT_DOUBLE_EQ(0.0, stats.last_timestamp_s);
}
