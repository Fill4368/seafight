cmake_minimum_required(VERSION 3.15)
project(battleship LANGUAGES CXX)

# Включаем стандарт C++17 (требование из ТЗ)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем установленный pybind11
find_package(pybind11 CONFIG REQUIRED)

# Указываем, из каких файлов собирается модуль для Python
pybind11_add_module(battleship_core
    bridge/bindings.cpp
    core/ship.cpp
    core/board.cpp
    core/bot.cpp
    core/game_state.cpp
)

# Говорим компилятору искать заголовочные файлы (.h) в папке core/
target_include_directories(battleship_core PRIVATE core)

# Заготовка для будущих C++ юнит-тестов (требование из ТЗ)
enable_testing()

# Юнит-тесты класса Board
add_executable(test_board tests/cpp/test_board.cpp core/board.cpp core/ship.cpp)
target_include_directories(test_board PRIVATE core)
add_test(NAME BoardTests COMMAND test_board)

# Юнит-тесты класса Bot
add_executable(test_bot tests/cpp/test_bot.cpp core/bot.cpp core/board.cpp core/ship.cpp)
target_include_directories(test_bot PRIVATE core)
add_test(NAME BotTests COMMAND test_bot)

add_executable(test_ship tests/cpp/test_ship.cpp core/ship.cpp)
target_include_directories(test_ship PRIVATE core)
add_test(NAME ShipTests COMMAND test_ship)


