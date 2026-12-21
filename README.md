# Suik Game Logic Debugger & Async Tracer

Многопоточный асинхронный логгер и инструмент трассировки вызовов функций на **C++20/23** для игровых движков и приложений реального времени (выполнено в рамках курсового проекта ТПУ, Вариант 7).

## Основные возможности

- **6 уровней важности**: `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Fatal` с `consteval`-преобразованием на этапе компиляции.
- **Lock-free передача сообщений**: использование очереди фиксированного размера `boost::lockfree::queue<LogRecord, boost::lockfree::capacity<8192>>` без блокировок игровых потоков (`Physics`, `Render`, `AI`, `Audio`).
- **Асинхронная запись в файл**: фоновый рабочий поток на базе `std::jthread` и `std::stop_token` (C++20) с поддержкой именования потоков.
- **Кольцевой буфер событий**: хранение последних 1000 записей в памяти (`boost::circular_buffer<LogRecord>`) для мгновенной диагностики сбоев и получения последней ошибки (`std::optional<LogRecord>`).
- **RAII-трассировка вызовов**: макрос `SUIK_TRACE()` на базе `std::source_location` автоматически фиксирует вход (`-> ENTER`), выход (`<- EXIT`) и время выполнения функции в микросекундах.
- **Нулевые накладные расходы в Release**: при сборке в режиме `Release` флаг `SUIK_LOG_ENABLED` отключается по умолчанию, а все макросы сворачиваются в `((void)0)`.
- **Идиома PIMPL и C++23**: публичный заголовок `suik/Logger.hpp` изолирован от зависимостей Boost; ошибки инициализации обрабатываются через `std::expected<void, LogError>`.

## Требования и сборка

- Компилятор с поддержкой **C++23** (MSVC 19.38+, GCC 13+, Clang 17+)
- **CMake** ≥ 3.24
- **Conan** ≥ 2.0

```bash
# 1. Установка зависимостей (Boost, GoogleTest)
conan install . --build=missing -s build_type=Release -s compiler.cppstd=23

# 2. Конфигурация проекта (с включенным логгером для запуска тестов)
cmake --preset conan-default -DSUIK_LOG_ENABLED=ON

# 3. Сборка библиотеки Suik и тестов SuikTests
cmake --build --preset conan-release

# 4. Запуск Unit-тестов и бенчмарка
ctest --preset conan-release --output-on-failure --verbose
```

## Пример использования

```cpp
#include <suik/Logger.hpp>

void updatePhysics(float dt) {
    SUIK_TRACE(); // Автоматически замерит время работы функции
    if (dt > 0.1f) {
        SUIK_LOG_WARN("Physics delta time spike detected");
    }
}

int main() {
    auto init_res = suik::Logger::instance().init("game_session.log");
    if (!init_res) {
        return 1;
    }

    suik::Logger::instance().setThreadName("PhysicsThread");
    updatePhysics(0.016f);

    suik::Logger::instance().shutdown();
    return 0;
}
```
## Демонстрационное приложение (`SuikGameDemo`)

В проект включён многопоточный симулятор игрового цикла (`examples/game_demo.cpp`), эмулирующий работу потоков физики (`PhysicsThread`), рендера (`RenderThread`) и искусственного интеллекта (`AIThread`):

```bash
# Запуск демонстрации (после сборки с -DSUIK_LOG_ENABLED=ON)
./build/Release/SuikGameDemo.exe
```

Пример вывода игровой консоли при обнаружении ошибки в кольцевом буфере:

```text
=== Suik Game Logic Debugger Demo ===

[In-Game Console] Last critical error detected:
  -> game_demo.cpp:22 (simulateRenderFrame): Texture streaming timeout on frame 8
[In-Game Console] Total events stored in ring buffer: 74
[In-Game Console] Dropped messages: 0
Full trace log written to: demo_game_session.log
```
