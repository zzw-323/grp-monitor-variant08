#include "grp/observer.h"
#include "grp/report.h"
#include "test_support.h"

#include <cstdio>
#include <filesystem>
#include <string>

namespace {

GrpEngine *create_engine(const GrpConfig &config, GrpEventBus *bus,
                         GrpReadingSource **source_out = nullptr)
{
    char error[GRP_ERROR_SIZE] = {};
    GrpEngine *engine = grp_engine_create(&config, bus, error, sizeof(error));
    if (engine == nullptr) {
        ADD_FAILURE() << error;
        return nullptr;
    }
    if (source_out != nullptr) {
        *source_out = grp_source_create_simulation(
            &config, GRP_PROFILE_MIXED, error, sizeof(error));
        if (*source_out == nullptr) {
            ADD_FAILURE() << error;
            grp_engine_destroy(engine);
            return nullptr;
        }
    }
    return engine;
}

void run_mixed(GrpEngine *engine, GrpReadingSource *source, std::size_t count)
{
    for (std::size_t index = 0U; index < count; ++index) {
        GrpReading reading{};
        char error[GRP_ERROR_SIZE] = {};
        if (grp_source_next(source, &reading, error, sizeof(error)) != GRP_SOURCE_OK) {
            ADD_FAILURE() << error;
            return;
        }
        if (!grp_engine_process(engine, &reading, error, sizeof(error))) {
            ADD_FAILURE() << error;
            return;
        }
    }
}

} // namespace

TEST(ReportTest, WritesSummaryStatisticsAndEvents)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = nullptr;
    GrpEngine *engine = create_engine(config, nullptr, &source);
    ASSERT_NE(nullptr, engine);
    ASSERT_NE(nullptr, source);
    run_mixed(engine, source, 24U);

    FILE *output = std::tmpfile();
    ASSERT_NE(nullptr, output);
    char error[GRP_ERROR_SIZE] = {};
    ASSERT_TRUE(grp_report_write(engine, output, error, sizeof(error)));
    const std::string report = grp_test::read_stream(output);
    std::fclose(output);

    EXPECT_NE(report.find("ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА"), std::string::npos);
    EXPECT_NE(report.find("Суммарный расход газа:"), std::string::npos);
    EXPECT_NE(report.find("Переключений линий: 2"), std::string::npos);
    EXPECT_NE(report.find("Прерываний газоснабжения: 1"), std::string::npos);
    EXPECT_NE(report.find("НОРМА=9, ПРЕДУПРЕЖДЕНИЕ=9, АВАРИЯ=6"), std::string::npos);
    EXPECT_NE(report.find("Давление на входе"), std::string::npos);
    EXPECT_NE(report.find("События ГРП и газоснабжения"), std::string::npos);
    EXPECT_NE(report.find("GAS_SUPPLY_LOST"), std::string::npos);
    EXPECT_NE(report.find("Газоснабжение: подаётся"), std::string::npos);
    EXPECT_NE(report.find("Конец отчёта"), std::string::npos);

    grp_source_destroy(source);
    grp_engine_destroy(engine);
}

TEST(ReportTest, EmptyReportLooksValid)
{
    const GrpConfig config = grp_test::default_config();
    GrpEngine *engine = create_engine(config, nullptr);
    ASSERT_NE(nullptr, engine);

    FILE *output = std::tmpfile();
    ASSERT_NE(nullptr, output);
    char error[GRP_ERROR_SIZE] = {};
    ASSERT_TRUE(grp_report_write(engine, output, error, sizeof(error)));
    const std::string report = grp_test::read_stream(output);
    std::fclose(output);

    EXPECT_NE(report.find("Измерений: 0;"), std::string::npos);
    EXPECT_NE(report.find("Событий нет."), std::string::npos);
    EXPECT_NE(report.find("Газоснабжение:"), std::string::npos);
    grp_engine_destroy(engine);
}

TEST(ReportTest, SavesToFileAndReportsErrors)
{
    const GrpConfig config = grp_test::default_config();
    GrpReadingSource *source = nullptr;
    GrpEngine *engine = create_engine(config, nullptr, &source);
    ASSERT_NE(nullptr, engine);
    ASSERT_NE(nullptr, source);
    run_mixed(engine, source, 5U);

    grp_test::TempFile file("saved_report.txt");
    char error[GRP_ERROR_SIZE] = {};
    ASSERT_TRUE(grp_report_save(engine, file.path.string().c_str(), error, sizeof(error)));
    const std::string report = grp_test::read_text_file(file.path);
    EXPECT_NE(report.find("Суммарный расход газа:"), std::string::npos);

    const std::filesystem::path missing =
        grp_test::unique_temp_path("no_such_directory") / "report.txt";
    EXPECT_FALSE(grp_report_save(engine, missing.string().c_str(), error, sizeof(error)));
    EXPECT_NE(std::string(error).find("Не удалось открыть"), std::string::npos);

    grp_source_destroy(source);
    grp_engine_destroy(engine);
}

TEST(ReportTest, FileObserverWritesReadingsAndEvents)
{
    const GrpConfig config = grp_test::default_config();
    grp_test::TempFile file("log.txt");
    GrpEventBus *bus = grp_event_bus_create();
    ASSERT_NE(nullptr, bus);
    char error[GRP_ERROR_SIZE] = {};
    GrpObserver *observer = grp_file_observer_create(file.path.string().c_str(),
                                                     error, sizeof(error));
    ASSERT_NE(nullptr, observer) << error;
    ASSERT_TRUE(grp_event_bus_subscribe(bus, observer));

    GrpReadingSource *source = nullptr;
    GrpEngine *engine = create_engine(config, bus, &source);
    ASSERT_NE(nullptr, engine);
    ASSERT_NE(nullptr, source);
    run_mixed(engine, source, 24U);
    grp_engine_destroy(engine);
    grp_source_destroy(source);
    grp_event_bus_destroy(bus);

    const std::string log = grp_test::read_text_file(file.path);
    EXPECT_NE(log.find("# Журнал системы мониторинга ГРП"), std::string::npos);
    EXPECT_NE(log.find("READING"), std::string::npos);
    EXPECT_NE(log.find("STATE_CHANGE"), std::string::npos);
    EXPECT_NE(log.find("LINE_SWITCH"), std::string::npos);
    EXPECT_NE(log.find("GAS_SUPPLY_LOST"), std::string::npos);
    EXPECT_NE(log.find("GAS_SUPPLY_RESTORED"), std::string::npos);
    EXPECT_NE(log.find("Pвх="), std::string::npos);
}

TEST(ReportTest, ConsoleObserverHonorsReadingFilter)
{
    const GrpConfig config = grp_test::default_config();
    FILE *stream = std::tmpfile();
    ASSERT_NE(nullptr, stream);
    GrpEventBus *bus = grp_event_bus_create();
    ASSERT_NE(nullptr, bus);
    GrpObserver *observer = grp_console_observer_create(stream, false);
    ASSERT_NE(nullptr, observer);
    ASSERT_TRUE(grp_event_bus_subscribe(bus, observer));
    char error[GRP_ERROR_SIZE] = {};
    GrpEngine *engine = grp_engine_create(&config, bus, error, sizeof(error));
    ASSERT_NE(nullptr, engine);

    GrpReading warning = grp_test::normal_reading(0.0);
    warning.pressure_out_mpa = 0.300 * 1.15;
    ASSERT_TRUE(grp_engine_process(engine, &warning, error, sizeof(error)));

    const std::string output = grp_test::read_stream(stream);
    EXPECT_NE(output.find("Давление на выходе"), std::string::npos);
    EXPECT_EQ(output.find("Pвх="), std::string::npos);

    grp_engine_destroy(engine);
    grp_event_bus_destroy(bus);
    std::fclose(stream);
}

TEST(ReportTest, ObserverCreationFailsOnBadPath)
{
    char error[GRP_ERROR_SIZE] = {};
    GrpObserver *observer = grp_file_observer_create(
        (grp_test::unique_temp_path("missing_observer_dir") / "log.txt").string().c_str(),
        error, sizeof(error));
    EXPECT_EQ(nullptr, observer);
    EXPECT_NE(std::string(error).find("Не удалось открыть"), std::string::npos);

    EXPECT_EQ(nullptr, grp_console_observer_create(nullptr, true));
}
