#include "grp/config.h"
#include "grp/util.h"
#include "test_support.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

TEST(ConfigTest, DefaultsAreValidAndMatchVariant)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_TRUE(grp_config_validate(&config, error, sizeof(error)));
    EXPECT_DOUBLE_EQ(0.300, config.setpoint_out_mpa);
    EXPECT_DOUBLE_EQ(0.300, config.inlet_warn_low_mpa);
    EXPECT_DOUBLE_EQ(0.600, config.inlet_warn_high_mpa);
    EXPECT_DOUBLE_EQ(10.0, config.outlet_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.outlet_alarm_pct);
    EXPECT_DOUBLE_EQ(10.0, config.contamination_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.contamination_alarm_pct);
    EXPECT_DOUBLE_EQ(6.0, config.filter_warn_kpa);
    EXPECT_STREQ("МПа", config.unit_pressure);
    EXPECT_STREQ("м³/ч", config.unit_flow);
    EXPECT_STREQ("°C", config.unit_temperature);
    EXPECT_STREQ("% НКПР", config.unit_contamination);
    EXPECT_STREQ("кПа", config.unit_filter_dp);
    EXPECT_EQ(GRP_PROFILE_MIXED, config.default_profile);
}

TEST(ConfigTest, ApplyKnownValues)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    ASSERT_TRUE(grp_config_apply_value(&config, "setpoint_out_mpa", "0.42", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "outlet_warn_pct", "8.5", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "flow_warn_enabled", "true", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "flow_warn_high_m3h", "2500", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "temperature_warn_enabled", "1", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "seed", "777", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "interval_s", "2.5", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "profile", "emergency", error, sizeof(error)));
    ASSERT_TRUE(grp_config_apply_value(&config, "unit_pressure", "бар", error, sizeof(error)));
    ASSERT_TRUE(grp_config_validate(&config, error, sizeof(error)));

    EXPECT_DOUBLE_EQ(0.42, config.setpoint_out_mpa);
    EXPECT_DOUBLE_EQ(8.5, config.outlet_warn_pct);
    EXPECT_TRUE(config.flow_warn_enabled);
    EXPECT_DOUBLE_EQ(2500.0, config.flow_warn_high_m3h);
    EXPECT_TRUE(config.temperature_warn_enabled);
    EXPECT_EQ(777U, config.seed);
    EXPECT_DOUBLE_EQ(2.5, config.interval_s);
    EXPECT_EQ(GRP_PROFILE_EMERGENCY, config.default_profile);
    EXPECT_STREQ("бар", config.unit_pressure);
}

TEST(ConfigTest, RejectsUnknownKeysAndMalformedValues)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_config_apply_value(&config, "unknown_key", "1", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("Неизвестный параметр"), std::string::npos);

    error[0] = '\0';
    EXPECT_FALSE(grp_config_apply_value(&config, "outlet_warn_pct", "ten", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("Недопустимое"), std::string::npos);

    error[0] = '\0';
    EXPECT_FALSE(grp_config_apply_value(&config, "flow_warn_enabled", "maybe", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("логическое"), std::string::npos);

    error[0] = '\0';
    EXPECT_FALSE(grp_config_apply_value(&config, "profile", "random", error, sizeof(error)));
    EXPECT_NE(std::string(error).find("профиль"), std::string::npos);
}

TEST(ConfigTest, RejectsInvalidThresholdRanges)
{
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    config.outlet_warn_pct = 25.0;
    config.outlet_alarm_pct = 20.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("выходного давления"), std::string::npos);

    config = grp_test::default_config();
    config.contamination_alarm_pct = 150.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));

    config = grp_test::default_config();
    config.flow_warn_enabled = true;
    config.flow_warn_low_m3h = 200.0;
    config.flow_warn_high_m3h = 100.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));

    config = grp_test::default_config();
    config.interval_s = 0.0;
    EXPECT_FALSE(grp_config_validate(&config, error, sizeof(error)));
}

TEST(ConfigTest, LoadsRepositoryConfiguration)
{
    const std::filesystem::path path =
        std::filesystem::path(GRP_TEST_SOURCE_DIR) / "config" / "grp.conf";
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    ASSERT_TRUE(grp_config_load(path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_DOUBLE_EQ(0.300, config.setpoint_out_mpa);
    EXPECT_DOUBLE_EQ(0.300, config.inlet_warn_low_mpa);
    EXPECT_DOUBLE_EQ(0.600, config.inlet_warn_high_mpa);
    EXPECT_DOUBLE_EQ(10.0, config.outlet_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.outlet_alarm_pct);
    EXPECT_DOUBLE_EQ(10.0, config.contamination_warn_pct);
    EXPECT_DOUBLE_EQ(20.0, config.contamination_alarm_pct);
    EXPECT_DOUBLE_EQ(6.0, config.filter_warn_kpa);
    EXPECT_FALSE(config.flow_warn_enabled);
    EXPECT_FALSE(config.temperature_warn_enabled);
    EXPECT_EQ(24U, config.default_cycles);
    EXPECT_EQ(GRP_PROFILE_MIXED, config.default_profile);
    EXPECT_STREQ("% НКПР", config.unit_contamination);
}

TEST(ConfigTest, ReportsFileAndLineForInvalidConfiguration)
{
    grp_test::TempFile file("bad_config.conf");
    grp_test::write_text_file(file.path,
                              "[thresholds]\n"
                              "outlet_warn_pct = not-a-number\n");
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    const std::string message(error);
    EXPECT_NE(message.find(":2:"), std::string::npos);
    EXPECT_NE(message.find("Недопустимое"), std::string::npos);
}

TEST(ConfigTest, RejectsUnknownSectionAndMissingEquals)
{
    grp_test::TempFile file("bad_section.conf");
    grp_test::write_text_file(file.path, "[unknown]\nsetpoint_out_mpa=0.3\n");
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_FALSE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("неизвестная секция"), std::string::npos);

    grp_test::write_text_file(file.path, "[grp]\nsetpoint_out_mpa 0.3\n");
    EXPECT_FALSE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("key=value"), std::string::npos);
}

TEST(ConfigTest, ParsesOptionalBoundsAndComments)
{
    grp_test::TempFile file("optional.conf");
    grp_test::write_text_file(file.path,
                              "# comment\n"
                              "[thresholds]\n"
                              "flow_warn_enabled=true  # inline comment\n"
                              "flow_warn_low_m3h=100\n"
                              "flow_warn_high_m3h=3000\n"
                              "temperature_warn_enabled=true\n"
                              "temperature_warn_low_c=-20\n"
                              "temperature_warn_high_c=60\n"
                              "[units]\n"
                              "unit_flow=м3/ч\n");
    GrpConfig config = grp_test::default_config();
    char error[GRP_ERROR_SIZE] = {};

    ASSERT_TRUE(grp_config_load(file.path.string().c_str(), &config, error, sizeof(error)));
    EXPECT_TRUE(config.flow_warn_enabled);
    EXPECT_DOUBLE_EQ(3000.0, config.flow_warn_high_m3h);
    EXPECT_TRUE(config.temperature_warn_enabled);
    EXPECT_DOUBLE_EQ(-20.0, config.temperature_warn_low_c);
    EXPECT_STREQ("м3/ч", config.unit_flow);
}
