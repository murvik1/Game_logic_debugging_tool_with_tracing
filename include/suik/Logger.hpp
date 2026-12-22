#pragma once

#include "suik/Export.hpp"
#include "suik/LogTypes.hpp"
#include <variant>
#include <chrono>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <source_location>
#include <string>
#include <string_view>
#include <vector>

namespace suik {

enum class LogError : std::uint8_t {
    FileOpenFailed = 1,
    AlreadyInitialized = 2,
    NotInitialized = 3
};

class SUIK_API Logger {
public:
    static Logger& instance() noexcept;
    using DiagnosticResult = std::variant<std::monostate, LogRecord, std::uint64_t>;
    [[nodiscard]] std::expected<void, LogError> init(std::string_view file_path);
    void shutdown() noexcept;

    void setThreadName(std::string_view name);

    void log(LogLevel level,
             std::string_view message,
             const std::source_location& loc = std::source_location::current()) noexcept;

    [[nodiscard]] std::vector<LogRecord> getRecentLogs() const;
    [[nodiscard]] std::optional<LogRecord> getLastError() const;
    [[nodiscard]] std::uint64_t droppedCount() const noexcept;
    [[nodiscard]] DiagnosticResult queryDiagnostics(bool only_errors = true) const;

private:
    Logger();
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class SUIK_API ScopeTracer {
public:
    explicit ScopeTracer(
        const std::source_location& loc = std::source_location::current()) noexcept;
    ~ScopeTracer() noexcept;

    ScopeTracer(const ScopeTracer&) = delete;
    ScopeTracer& operator=(const ScopeTracer&) = delete;

private:
    std::source_location loc_;
    std::chrono::steady_clock::time_point start_;
};

} 
#ifdef SUIK_LOG_ENABLED
    #define SUIK_CONCAT_IMPL(x, y) x##y
    #define SUIK_CONCAT(x, y) SUIK_CONCAT_IMPL(x, y)

    #define SUIK_TRACE() ::suik::ScopeTracer SUIK_CONCAT(suik_tracer_, __LINE__)
    #define SUIK_LOG_TRACE(msg) ::suik::Logger::instance().log(::suik::LogLevel::Trace, (msg))
    #define SUIK_LOG_DEBUG(msg) ::suik::Logger::instance().log(::suik::LogLevel::Debug, (msg))
    #define SUIK_LOG_INFO(msg)  ::suik::Logger::instance().log(::suik::LogLevel::Info, (msg))
    #define SUIK_LOG_WARN(msg)  ::suik::Logger::instance().log(::suik::LogLevel::Warn, (msg))
    #define SUIK_LOG_ERROR(msg) ::suik::Logger::instance().log(::suik::LogLevel::Error, (msg))
    #define SUIK_LOG_FATAL(msg) ::suik::Logger::instance().log(::suik::LogLevel::Fatal, (msg))
#else
    #define SUIK_TRACE()        ((void)0)
    #define SUIK_LOG_TRACE(msg) ((void)0)
    #define SUIK_LOG_DEBUG(msg) ((void)0)
    #define SUIK_LOG_INFO(msg)  ((void)0)
    #define SUIK_LOG_WARN(msg)  ((void)0)
    #define SUIK_LOG_ERROR(msg) ((void)0)
    #define SUIK_LOG_FATAL(msg) ((void)0)
#endif
