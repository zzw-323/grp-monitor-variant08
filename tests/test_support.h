#ifndef GRP_TEST_SUPPORT_H
#define GRP_TEST_SUPPORT_H

#include "grp/classifier.h"
#include "grp/config.h"
#include "grp/engine.h"
#include "grp/event.h"
#include "grp/observer.h"
#include "grp/report.h"
#include "grp/source.h"
#include "grp/stats.h"

#include <gtest/gtest.h>

#ifndef GRP_TEST_SOURCE_DIR
#define GRP_TEST_SOURCE_DIR "."
#endif

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace grp_test {

inline GrpConfig default_config()
{
    GrpConfig config;
    grp_config_init_defaults(&config);
    return config;
}

inline GrpReading normal_reading(double timestamp_s = 0.0)
{
    GrpReading reading{};
    reading.timestamp_s = timestamp_s;
    reading.pressure_in_mpa = 0.480;
    reading.pressure_out_mpa = 0.300;
    reading.flow_m3h = 1200.0;
    reading.temperature_c = 18.0;
    reading.contamination_pct = 3.0;
    reading.filter_dp_kpa = 2.4;
    reading.regulator = GRP_REGULATOR_WORKING;
    reading.safety_valve_tripped = false;
    return reading;
}

inline std::filesystem::path unique_temp_path(const std::string &stem)
{
    static std::atomic<unsigned long long> counter{0};
    const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    std::ostringstream name;
    name << "grp_test_" << stem << "_" << tick << "_" << counter++;
    return std::filesystem::temp_directory_path() / name.str();
}

struct TempFile {
    std::filesystem::path path;

    explicit TempFile(const std::string &stem)
        : path(unique_temp_path(stem))
    {
    }

    ~TempFile()
    {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};

inline void write_text_file(const std::filesystem::path &path, const std::string &content)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << content;
    output.close();
}

inline std::string read_text_file(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    std::ostringstream content;
    content << input.rdbuf();
    return content.str();
}

inline std::string read_stream(FILE *stream)
{
    std::string content;
    long size;
    char *buffer;

    std::fflush(stream);
    if (std::fseek(stream, 0L, SEEK_END) != 0) {
        return content;
    }
    size = std::ftell(stream);
    if (size <= 0L) {
        std::rewind(stream);
        return content;
    }
    std::rewind(stream);
    buffer = new char[static_cast<std::size_t>(size)];
    const std::size_t read = std::fread(buffer, 1U, static_cast<std::size_t>(size), stream);
    content.assign(buffer, read);
    delete[] buffer;
    std::rewind(stream);
    return content;
}

inline std::size_t count_events_of_type(const std::vector<GrpEvent> &events, GrpEventType type)
{
    std::size_t count = 0U;
    for (const GrpEvent &event : events) {
        if (event.type == type) {
            ++count;
        }
    }
    return count;
}

struct CaptureObserver {
    GrpObserver base;
    std::vector<GrpEvent> events;

    static void on_event(GrpObserver *observer, const GrpEvent *event)
    {
        if (observer != nullptr && observer->impl != nullptr && event != nullptr) {
            static_cast<CaptureObserver *>(observer->impl)->events.push_back(*event);
        }
    }

    CaptureObserver()
    {
        static const GrpObserverOps ops = {on_event, nullptr};
        base.ops = &ops;
        base.impl = this;
    }
};

} // namespace grp_test

#endif /* GRP_TEST_SUPPORT_H */
