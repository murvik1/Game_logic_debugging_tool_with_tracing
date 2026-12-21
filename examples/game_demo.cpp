#include <suik/Logger.hpp>

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

namespace {

void simulatePhysicsFrame(int frame) {
    SUIK_TRACE();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    if (frame == 7) {
        SUIK_LOG_WARN("Physics solver took longer than expected");
    }
}

void simulateRenderFrame(int frame) {
    SUIK_TRACE();
    std::this_thread::sleep_for(std::chrono::milliseconds(8));
    if (frame == 8) {
        SUIK_LOG_ERROR("Texture streaming timeout on frame 8");
    }
}

void simulateAIDecision(int frame) {
    SUIK_TRACE();
    std::this_thread::sleep_for(std::chrono::milliseconds(3));
    SUIK_LOG_INFO("NPC pathfinding updated");
    if (frame == 9) {
        SUIK_LOG_FATAL("Navigation mesh corrupted!");
    }
}

}

int main() {
    std::cout << "=== Suik Game Logic Debugger Demo ===\n";

    auto init_status = suik::Logger::instance().init("demo_game_session.log");
    if (!init_status) {
        std::cerr << "Failed to initialize logger!\n";
        return 1;
    }

    suik::Logger::instance().setThreadName("MainEngine");
    SUIK_LOG_INFO("Engine subsystems starting...");

    std::jthread physics_thread([] {
        suik::Logger::instance().setThreadName("PhysicsThread");
        for (int f = 1; f <= 10; ++f) {
            simulatePhysicsFrame(f);
        }
    });

    std::jthread render_thread([] {
        suik::Logger::instance().setThreadName("RenderThread");
        for (int f = 1; f <= 10; ++f) {
            simulateRenderFrame(f);
        }
    });

    std::jthread ai_thread([] {
        suik::Logger::instance().setThreadName("AIThread");
        for (int f = 1; f <= 10; ++f) {
            simulateAIDecision(f);
        }
    });

    physics_thread.join();
    render_thread.join();
    ai_thread.join();


    std::this_thread::sleep_for(std::chrono::milliseconds(20));


    if (auto last_err = suik::Logger::instance().getLastError(); last_err.has_value()) {
        std::cout << "\n[In-Game Console] Last critical error detected:\n  -> "
                  << last_err->file << ":" << last_err->line << " (" << last_err->function
                  << "): " << last_err->message << "\n";
    }

    const auto recent = suik::Logger::instance().getRecentLogs();
    std::cout << "[In-Game Console] Total events stored in ring buffer: " << recent.size() << "\n";
    std::cout << "[In-Game Console] Dropped messages: " << suik::Logger::instance().droppedCount()
              << "\n";

    suik::Logger::instance().shutdown();
    std::cout << "Full trace log written to: demo_game_session.log\n";
    return 0;
}
