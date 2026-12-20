#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace suik {

enum class LogLevel : std::uint8_t {
    Trace = 0,
    Debug = 1,
    Info  = 2,
    Warn  = 3,
    Error = 4,
    Fatal = 5
};

[[nodiscard]] consteval std::string_view levelToString(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO";
        case LogLevel::Warn:  return "WARN";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Fatal: return "FATAL";
    }
    return "UNKNOWN";
}

[[nodiscard]] constexpr std::string_view levelToStringRuntime(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO";
        case LogLevel::Warn:  return "WARN";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Fatal: return "FATAL";
    }
    return "UNKNOWN";
}

struct alignas(64) LogRecord {
    std::uint64_t timestamp_us{0};
    std::uint32_t thread_id{0};
    std::uint32_t line{0};
    LogLevel level{LogLevel::Info};
    char file[63]{};
    char function[64]{};
    char message[112]{};
};

static_assert(std::is_trivially_copyable_v<LogRecord>, "LogRecord must be trivially copyable");
static_assert(sizeof(LogRecord) == 256, "LogRecord must be exactly 256 bytes without padding");
static_assert(levelToString(LogLevel::Fatal) == "FATAL");

}