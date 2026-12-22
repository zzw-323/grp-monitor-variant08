#include "grp/commands.h"
#include "test_support.h"

#include <cstdio>
#include <filesystem>
#include <string>

class CommandsTest : public ::testing::Test {
protected:
    GrpConfig config;
    GrpApplication *app = nullptr;
    GrpCommandRegistry *registry = nullptr;
    FILE *output = nullptr;

    void SetUp() override
    {
        char error[GRP_ERROR_SIZE] = {};
        config = grp_test::default_config();
        app = grp_app_create(&config, GRP_SOURCE_SIMULATION, nullptr,
                             GRP_PROFILE_MIXED, nullptr, error, sizeof(error));
        ASSERT_NE(nullptr, app) << error;
        output = std::tmpfile();
        ASSERT_NE(nullptr, output);
        app->out = output;
        registry = grp_command_registry_create();
        ASSERT_NE(nullptr, registry);
    }

    void TearDown() override
    {
        grp_command_registry_destroy(registry);
        grp_app_destroy(app);
        if (output != nullptr) {
            std::fclose(output);
        }
    }

    GrpCommandStatus run(const std::string &line, std::string *error = nullptr)
    {
        char buffer[GRP_ERROR_SIZE] = {};
        const GrpCommandStatus status =
            grp_command_registry_execute(registry, app, line.c_str(), buffer, sizeof(buffer));
        if (error != nullptr) {
            *error = buffer;
        }
        return status;
    }
};

TEST_F(CommandsTest, RegistersExpectedCommandCount)
{
    EXPECT_EQ(8U, grp_command_registry_count(registry));
}

TEST_F(CommandsTest, ReadAndReportOperateOnApplication)
{
    EXPECT_EQ(GRP_COMMAND_OK, run("read 3"));
    EXPECT_EQ(3U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("read \"4\""));
    EXPECT_EQ(7U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("read"));
    EXPECT_EQ(31U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("status"));
    EXPECT_EQ(GRP_COMMAND_OK, run("stats"));
    EXPECT_EQ(GRP_COMMAND_OK, run("events 3"));
    EXPECT_EQ(GRP_COMMAND_OK, run("help"));
    EXPECT_EQ(GRP_COMMAND_OK, run("report"));

    const std::string text = grp_test::read_stream(output);
    EXPECT_NE(text.find("Прочитано измерений: 3"), std::string::npos);
    EXPECT_NE(text.find("Состояние ГРП:"), std::string::npos);
    EXPECT_NE(text.find("Суммарный расход газа:"), std::string::npos);
    EXPECT_NE(text.find("Доступные команды:"), std::string::npos);
    EXPECT_NE(text.find("ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА"), std::string::npos);
}

TEST_F(CommandsTest, ReportSavesFileAndHandlesQuotedPath)
{
    ASSERT_EQ(GRP_COMMAND_OK, run("read 5"));
    grp_test::TempFile file("report with spaces");
    const std::string line = "report \"" + file.path.string() + "\"";
    std::string error;

    EXPECT_EQ(GRP_COMMAND_OK, run(line, &error)) << error;
    EXPECT_TRUE(std::filesystem::exists(file.path));
    const std::string report = grp_test::read_text_file(file.path);
    EXPECT_NE(report.find("ОТЧЁТ О РАБОТЕ ГАЗОРЕГУЛЯТОРНОГО ПУНКТА"), std::string::npos);
    const std::string output_text = grp_test::read_stream(output);
    EXPECT_NE(output_text.find("Отчёт сохранён:"), std::string::npos);
}

TEST_F(CommandsTest, ResetClearsIntervalAndQuitStopsApplication)
{
    ASSERT_EQ(GRP_COMMAND_OK, run("read 8"));
    ASSERT_NE(0U, grp_engine_statistics(app->engine)->sample_count);

    EXPECT_EQ(GRP_COMMAND_OK, run("reset"));
    EXPECT_EQ(0U, grp_engine_statistics(app->engine)->sample_count);
    EXPECT_EQ(0U, grp_engine_line_switch_count(app->engine));
    size_t event_count = 1U;
    (void)grp_engine_events(app->engine, &event_count);
    EXPECT_EQ(0U, event_count);
    EXPECT_TRUE(grp_engine_has_reading(app->engine));

    EXPECT_EQ(GRP_COMMAND_QUIT, run("quit"));
    EXPECT_FALSE(app->running);
}

TEST_F(CommandsTest, RejectsUnknownAndMalformedCommands)
{
    std::string error;

    EXPECT_EQ(GRP_COMMAND_ERROR, run("unknown", &error));
    EXPECT_NE(error.find("Неизвестная команда"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("read nope", &error));
    EXPECT_NE(error.find("Некорректное число"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("read 0", &error));
    EXPECT_NE(error.find("Некорректное число"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("events wrong", &error));
    EXPECT_NE(error.find("Некорректное число"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("\"unterminated", &error));
    EXPECT_NE(error.find("кавычка"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("read 1 2", &error));
    EXPECT_NE(error.find("Использование"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("help extra", &error));
    EXPECT_NE(error.find("Использование"), std::string::npos);

    error.clear();
    EXPECT_EQ(GRP_COMMAND_ERROR, run("quit extra", &error));
    EXPECT_NE(error.find("Использование"), std::string::npos);
    EXPECT_TRUE(app->running);
}

TEST_F(CommandsTest, IgnoresBlankInput)
{
    EXPECT_EQ(GRP_COMMAND_OK, run("   "));
    EXPECT_EQ(GRP_COMMAND_OK, run(""));
    EXPECT_EQ(0U, grp_engine_statistics(app->engine)->sample_count);
    EXPECT_TRUE(app->running);
}
