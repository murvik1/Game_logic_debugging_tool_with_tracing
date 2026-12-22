#include "suik/Logger.hpp"
#include "suik/Concepts.hpp"

#include "containers/HashMap.h"
#include "containers/Vector_T.h"
#include "memory/PoolAllocator.hpp"
#include "memory/SmartPtrs.hpp"

#include <boost/circular_buffer.hpp>
#include <boost/lockfree/queue.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <format>
#include <fstream>
#include <functional>
#include <mutex>
#include <thread>

namespace suik {

static_assert(suik::LockFreeElement<suik::LogRecord>);

namespace {

constexpr std::size_t kQueueCapacity = 8192;
constexpr std::size_t kRingBufferCapacity = 1000;

[[nodiscard]] std::uint64_t nowMicroseconds() noexcept {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(now).count());
}

[[nodiscard]] std::uint32_t currentThreadIdHash() noexcept {
    const auto id = std::this_thread::get_id();
    return static_cast<std::uint32_t>(std::hash<std::thread::id>{}(id));
}

template <std::size_t N>
void copyStringSafe(char (&dest)[N], std::string_view src) noexcept {
    const std::size_t len = std::min(src.size(), N - 1);
    if (len > 0) {
        std::memcpy(dest, src.data(), len);
    }
    dest[len] = '\0';
}

[[nodiscard]] std::string_view extractFileName(std::string_view path) noexcept {
    const auto pos = path.find_last_of("/\\");
    if (pos == std::string_view::npos) {
        return path;
    }
    return path.substr(pos + 1);
}

struct FileCloser {
    void operator()(std::ofstream* stream) const noexcept {
        if (stream != nullptr) {
            if (stream->is_open()) {
                stream->flush();
                stream->close();
            }
            delete stream;
        }
    }
};

} 

struct Logger::Impl {
    boost::lockfree::queue<LogRecord, boost::lockfree::capacity<kQueueCapacity>> queue;
    boost::circular_buffer<LogRecord> ring_buffer{kRingBufferCapacity};
    HashMap<std::uint32_t, std::string> thread_names;

    UniquePtr<std::ofstream, FileCloser> file_stream;
    std::jthread worker;
    mutable std::mutex ring_mutex;
    mutable std::mutex names_mutex;

    std::atomic<bool> initialized{false};
    std::atomic<std::uint64_t> dropped{0};

    void writeRecordToFile(const LogRecord& rec) {
        if (!file_stream || !file_stream->is_open()) {
            return;
        }

        std::string thread_label;
        {
            std::lock_guard<std::mutex> lock(names_mutex);
            auto it = thread_names.find(rec.thread_id);
            if (it != thread_names.end()) {
                thread_label = it->second;
            }
        }

        if (thread_label.empty()) {
            thread_label = std::format("T-{}", rec.thread_id);
        }

        const auto line = std::format("[{:>10} us] [{}] [{}] {}:{} ({}) - {}\n",
                                      rec.timestamp_us,
                                      levelToStringRuntime(rec.level),
                                      thread_label,
                                      rec.file,
                                      rec.line,
                                      rec.function,
                                      rec.message);
        (*file_stream) << line;
    }

    void drainQueue() {
        LogRecord rec{};
        while (queue.pop(rec)) {
            {
                std::lock_guard<std::mutex> lock(ring_mutex);
                ring_buffer.push_back(rec);
            }
            writeRecordToFile(rec);
        }
        if (file_stream && file_stream->is_open()) {
            file_stream->flush();
        }
    }

    void workerLoop(std::stop_token stoken) {
        while (!stoken.stop_requested()) {
            LogRecord rec{};
            bool had_items = false;
            while (queue.pop(rec)) {
                had_items = true;
                {
                    std::lock_guard<std::mutex> lock(ring_mutex);
                    ring_buffer.push_back(rec);
                }
                writeRecordToFile(rec);
            }

            if (had_items) {
                if (file_stream && file_stream->is_open()) {
                    file_stream->flush();
                }
            } else {
                std::this_thread::sleep_for(std::chrono::microseconds(200));
            }
        }
        drainQueue();
    }
};

Logger& Logger::instance() noexcept {
    static Logger inst;
    return inst;
}

Logger::Logger() : impl_(std::make_unique<Impl>()) {}

Logger::~Logger() {
    shutdown();
}
Logger::DiagnosticResult Logger::queryDiagnostics(bool only_errors) const {
    if (!only_errors) {
        return droppedCount();
    }
    if (auto err = getLastError(); err.has_value()) {
        return *err;
    }
    return std::monostate{};
}


std::expected<void, LogError> Logger::init(std::string_view file_path) {
    bool expected = false;
    if (!impl_->initialized.compare_exchange_strong(expected, true)) {
        return std::unexpected(LogError::AlreadyInitialized);
    }

    auto* raw_stream = new std::ofstream(std::string(file_path), std::ios::out | std::ios::trunc);
    if (!raw_stream->is_open()) {
        delete raw_stream;
        impl_->initialized.store(false);
        return std::unexpected(LogError::FileOpenFailed);
    }

    impl_->file_stream.reset(raw_stream);
    impl_->dropped.store(0);
    {
        std::lock_guard<std::mutex> lock(impl_->ring_mutex);
        impl_->ring_buffer.clear();
    }

    impl_->worker = std::jthread([this](std::stop_token st) { impl_->workerLoop(st); });
    return {};
}

void Logger::shutdown() noexcept {
    if (!impl_->initialized.exchange(false)) {
        return;
    }

    if (impl_->worker.joinable()) {
        impl_->worker.request_stop();
        impl_->worker.join();
    }

    impl_->file_stream.reset(nullptr);
}

void Logger::setThreadName(std::string_view name) {
    const std::uint32_t tid = currentThreadIdHash();
    std::lock_guard<std::mutex> lock(impl_->names_mutex);
    impl_->thread_names[tid] = std::string(name);
}

void Logger::log(LogLevel level,
                 std::string_view message,
                 const std::source_location& loc) noexcept {
    if (!impl_->initialized.load(std::memory_order_acquire)) {
        return;
    }

    LogRecord rec{};
    rec.timestamp_us = nowMicroseconds();
    rec.thread_id = currentThreadIdHash();
    rec.line = loc.line();
    rec.level = level;
    copyStringSafe(rec.file, extractFileName(loc.file_name()));
    copyStringSafe(rec.function, loc.function_name());
    copyStringSafe(rec.message, message);

    if (!impl_->queue.push(rec)) {
        impl_->dropped.fetch_add(1, std::memory_order_relaxed);
    }
}

std::vector<LogRecord> Logger::getRecentLogs() const {
    Vector<LogRecord, PoolAllocator<LogRecord>> temp;
    {
        std::lock_guard<std::mutex> lock(impl_->ring_mutex);
        temp.reserve(impl_->ring_buffer.size());
        for (const auto& item : impl_->ring_buffer) {
            temp.push_back(item);
        }
    }

    std::vector<LogRecord> result;
    result.reserve(temp.size());
    for (const auto& item : temp) {
        result.push_back(item);
    }
    return result;
}

std::optional<LogRecord> Logger::getLastError() const {
    std::lock_guard<std::mutex> lock(impl_->ring_mutex);
    for (auto it = impl_->ring_buffer.rbegin(); it != impl_->ring_buffer.rend(); ++it) {
        if (it->level == LogLevel::Error || it->level == LogLevel::Fatal) {
            return *it;
        }
    }
    return std::nullopt;
}

std::uint64_t Logger::droppedCount() const noexcept {
    return impl_->dropped.load(std::memory_order_relaxed);
}

ScopeTracer::ScopeTracer(const std::source_location& loc) noexcept
    : loc_(loc), start_(std::chrono::steady_clock::now()) {
    Logger::instance().log(LogLevel::Trace, "-> ENTER", loc_);
}

ScopeTracer::~ScopeTracer() noexcept {
    const auto end = std::chrono::steady_clock::now();
    const auto elapsed_us =
        std::chrono::duration_cast<std::chrono::microseconds>(end - start_).count();

    char buf[64]{};
    const auto res = std::format_to_n(buf, sizeof(buf) - 1, "<- EXIT ({} us)", elapsed_us);
    *res.out = '\0';
    Logger::instance().log(LogLevel::Trace, buf, loc_);
}

} 
