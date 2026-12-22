#include "grp/source.h"
#include "test_support.h"

#include <filesystem>
#include <string>
#include <vector>

namespace {

std::vector<GrpReading> collect(GrpReadingSource *source, std::size_t count)
{
    std::vector<GrpReading> readings;
    for (std::size_t index = 0U; index < count; ++index) {
        GrpReading reading{};
        char error[GRP_ERROR_SIZE] = {};
        const GrpSourceResult result = grp_source_next(source, &reading, error, sizeof(error));
        if (result != GRP_SOURCE_OK) {
            ADD_FAILURE() << "source error: " << error;
            break;
        }
        readings.push_back(reading);
    }
    return readings;
}

std::size_t count_states(const std::vector<GrpReading> &readings, const GrpConfig &config,
                         GrpStatus expected)
{
    std::size_t count = 0U;
    for (const GrpReading &reading : readings) {
        GrpEvaluation evaluation{};
        grp_classify_reading(&config, &reading, &evaluation);
        if (evaluation.overall == expected) {
            ++count;
        }
    }
    return count;
}

} // namespace

TEST(SourceTest, SimulationNormalProfileStaysNormal)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_NORMAL, nullptr, 0U);
    ASSERT_NE(nullptr, source);
    EXPECT_STREQ("имитатор (PRNG)", grp_source_name(source));

    const std::vector<GrpReading> readings = collect(source, 200U);
    ASSERT_EQ(200U, readings.size());
    for (const GrpReading &reading : readings) {
        GrpEvaluation evaluation{};
        grp_classify_reading(&config, &reading, &evaluation);
        EXPECT_EQ(GRP_STATUS_NORMAL, evaluation.overall);
        EXPECT_TRUE(evaluation.gas_supply_available);
    }
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationWarningProfileProducesWarnings)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_WARNING, nullptr, 0U);
    ASSERT_NE(nullptr, source);

    const std::vector<GrpReading> readings = collect(source, 100U);
    ASSERT_EQ(100U, readings.size());
    EXPECT_EQ(100U, count_states(readings, config, GRP_STATUS_WARNING));
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationEmergencyProfileProducesAlarms)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_EMERGENCY, nullptr, 0U);
    ASSERT_NE(nullptr, source);

    const std::vector<GrpReading> readings = collect(source, 50U);
    ASSERT_EQ(50U, readings.size());
    EXPECT_EQ(50U, count_states(readings, config, GRP_STATUS_ALARM));
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationMixedProfileCoversNormalWarningAlarm)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = grp_source_create_simulation(
        &config, GRP_PROFILE_MIXED, nullptr, 0U);
    ASSERT_NE(nullptr, source);

    const std::vector<GrpReading> readings = collect(source, 24U);
    ASSERT_EQ(24U, readings.size());
    EXPECT_EQ(9U, count_states(readings, config, GRP_STATUS_NORMAL));
    EXPECT_EQ(9U, count_states(readings, config, GRP_STATUS_WARNING));
    EXPECT_EQ(6U, count_states(readings, config, GRP_STATUS_ALARM));
    grp_source_destroy(source);
}

TEST(SourceTest, SimulationUsesConfiguredIntervalAndSeedDeterministically)
{
    GrpConfig config = grp_test::default_config();
    config.interval_s = 2.5;
    config.seed = 123456U;

    GrpReadingSource *first_source = grp_source_create_simulation(
        &config, GRP_PROFILE_NORMAL, nullptr, 0U);
    GrpReadingSource *second_source = grp_source_create_simulation(
        &config, GRP_PROFILE_NORMAL, nullptr, 0U);
    ASSERT_NE(nullptr, first_source);
    ASSERT_NE(nullptr, second_source);

    const std::vector<GrpReading> first = collect(first_source, 10U);
    const std::vector<GrpReading> second = collect(second_source, 10U);
    ASSERT_EQ(10U, first.size());
    ASSERT_EQ(10U, second.size());
    for (std::size_t index = 0U; index < first.size(); ++index) {
        EXPECT_DOUBLE_EQ(first[index].timestamp_s, second[index].timestamp_s);
        EXPECT_DOUBLE_EQ(first[index].pressure_in_mpa, second[index].pressure_in_mpa);
        EXPECT_DOUBLE_EQ(first[index].pressure_out_mpa, second[index].pressure_out_mpa);
        EXPECT_DOUBLE_EQ(first[index].flow_m3h, second[index].flow_m3h);
        EXPECT_DOUBLE_EQ(first[index].temperature_c, second[index].temperature_c);
        EXPECT_DOUBLE_EQ(first[index].contamination_pct, second[index].contamination_pct);
        EXPECT_DOUBLE_EQ(first[index].filter_dp_kpa, second[index].filter_dp_kpa);
        EXPECT_EQ(first[index].regulator, second[index].regulator);
        EXPECT_EQ(first[index].safety_valve_tripped, second[index].safety_valve_tripped);
    }
    EXPECT_DOUBLE_EQ(0.0, first[0].timestamp_s);
    EXPECT_DOUBLE_EQ(2.5, first[1].timestamp_s);
    EXPECT_DOUBLE_EQ(22.5, first[9].timestamp_s);
    grp_source_destroy(first_source);
    grp_source_destroy(second_source);
}

TEST(SourceTest, ReadsRepositoryCsv)
{
    const std::filesystem::path path =
        std::filesystem::path(GRP_TEST_SOURCE_DIR) / "data" / "readings.csv";
    GrpReadingSource *source = grp_source_create_file(path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    EXPECT_STREQ("CSV-журнал", grp_source_name(source));

    std::vector<GrpReading> readings;
    for (;;) {
        GrpReading reading{};
        char error[GRP_ERROR_SIZE] = {};
        const GrpSourceResult result = grp_source_next(source, &reading, error, sizeof(error));
        if (result == GRP_SOURCE_EOF) {
            break;
        }
        ASSERT_EQ(GRP_SOURCE_OK, result) << error;
        readings.push_back(reading);
    }

    ASSERT_EQ(11U, readings.size());
    EXPECT_DOUBLE_EQ(0.0, readings[0].timestamp_s);
    EXPECT_DOUBLE_EQ(0.480, readings[0].pressure_in_mpa);
    EXPECT_DOUBLE_EQ(0.300, readings[0].pressure_out_mpa);
    EXPECT_EQ(GRP_REGULATOR_WORKING, readings[0].regulator);
    EXPECT_FALSE(readings[0].safety_valve_tripped);
    EXPECT_DOUBLE_EQ(22.5, readings[5].contamination_pct);
    EXPECT_EQ(GRP_REGULATOR_RESERVE, readings[4].regulator);
    EXPECT_EQ(GRP_REGULATOR_FAILED, readings[9].regulator);
    EXPECT_TRUE(readings[7].safety_valve_tripped);
    grp_source_destroy(source);
}

TEST(SourceTest, RejectsMalformedCsvRecord)
{
    grp_test::TempFile file("malformed.csv");
    grp_test::write_text_file(file.path,
                              "timestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
                              "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\n"
                              "0,0.480,not-a-number,1200,18,3,2.4,working,0\n");
    GrpReadingSource *source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    GrpReading reading{};
    char error[GRP_ERROR_SIZE] = {};

    EXPECT_EQ(GRP_SOURCE_ERROR, grp_source_next(source, &reading, error, sizeof(error)));
    const std::string message(error);
    EXPECT_NE(message.find("Строка 2"), std::string::npos);
    EXPECT_NE(message.find("не является числом"), std::string::npos);
    grp_source_destroy(source);
}

TEST(SourceTest, RejectsMissingAndExtraFields)
{
    grp_test::TempFile file("fields.csv");
    grp_test::write_text_file(file.path,
                              "timestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
                              "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\n"
                              "0,0.480,0.300,1200,18,3,2.4,working\n");
    GrpReadingSource *source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    GrpReading reading{};
    char error[GRP_ERROR_SIZE] = {};
    EXPECT_EQ(GRP_SOURCE_ERROR, grp_source_next(source, &reading, error, sizeof(error)));
    EXPECT_NE(std::string(error).find("ожидается 9 полей"), std::string::npos);
    grp_source_destroy(source);

    grp_test::write_text_file(file.path,
                              "0,0.480,0.300,1200,18,3,2.4,working,0,extra\n");
    source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    EXPECT_EQ(GRP_SOURCE_ERROR, grp_source_next(source, &reading, error, sizeof(error)));
    grp_source_destroy(source);
}

TEST(SourceTest, HandlesBomCrlfAndEmptyFile)
{
    grp_test::TempFile file("bom.csv");
    grp_test::write_text_file(
        file.path,
        "\xEF\xBB\xBFtimestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
        "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\r\n"
        "0,0.480,0.300,1200,18,3,2.4,working,0\r\n"
        "1,0.490,0.310,1300,19,4,2.5,reserve,1\r\n");
    GrpReadingSource *source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    const std::vector<GrpReading> readings = collect(source, 2U);
    ASSERT_EQ(2U, readings.size());
    EXPECT_DOUBLE_EQ(0.0, readings[0].timestamp_s);
    EXPECT_EQ(GRP_REGULATOR_RESERVE, readings[1].regulator);
    EXPECT_TRUE(readings[1].safety_valve_tripped);
    grp_source_destroy(source);

    grp_test::write_text_file(file.path,
                              "timestamp_s,pressure_in_mpa,pressure_out_mpa,flow_m3h,"
                              "temperature_c,contamination_pct,filter_dp_kpa,regulator,safety_valve\n"
                              "# no records\n");
    source = grp_source_create_file(file.path.string().c_str(), nullptr, 0U);
    ASSERT_NE(nullptr, source);
    GrpReading reading{};
    char error[GRP_ERROR_SIZE] = {};
    EXPECT_EQ(GRP_SOURCE_EOF, grp_source_next(source, &reading, error, sizeof(error)));
    grp_source_destroy(source);
}

TEST(SourceTest, FactoryCreatesBothSourceKinds)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *simulation = grp_source_factory_create(
        GRP_SOURCE_SIMULATION, &config, GRP_PROFILE_NORMAL, nullptr, nullptr, 0U);
    GrpReadingSource *file = grp_source_factory_create(
        GRP_SOURCE_FILE, &config, GRP_PROFILE_NORMAL,
        (std::filesystem::path(GRP_TEST_SOURCE_DIR) / "data" / "readings.csv").string().c_str(),
        nullptr, 0U);
    ASSERT_NE(nullptr, simulation);
    ASSERT_NE(nullptr, file);
    EXPECT_STREQ("имитатор (PRNG)", grp_source_name(simulation));
    EXPECT_STREQ("CSV-журнал", grp_source_name(file));
    EXPECT_STREQ("simulation", grp_source_kind_name(GRP_SOURCE_SIMULATION));
    EXPECT_STREQ("file", grp_source_kind_name(GRP_SOURCE_FILE));
    grp_source_destroy(simulation);
    grp_source_destroy(file);
}

TEST(SourceTest, ReportsCreationErrors)
{
    char error[GRP_ERROR_SIZE] = {};
    GrpReadingSource *missing = grp_source_create_file("no_such_file_grp.csv", error, sizeof(error));
    EXPECT_EQ(nullptr, missing);
    EXPECT_NE(std::string(error).find("Не удалось открыть"), std::string::npos);

    error[0] = '\0';
    missing = grp_source_factory_create(GRP_SOURCE_FILE, nullptr, GRP_PROFILE_NORMAL,
                                        nullptr, error, sizeof(error));
    EXPECT_EQ(nullptr, missing);
    EXPECT_NE(std::string(error).find("путь"), std::string::npos);

    error[0] = '\0';
    missing = grp_source_create_simulation(nullptr, GRP_PROFILE_NORMAL, error, sizeof(error));
    EXPECT_EQ(nullptr, missing);
    EXPECT_NE(std::string(error).find("конфигурация"), std::string::npos);
}
