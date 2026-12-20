#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "types.h"
#include "board.h"
#include "bot.h"
#include "game_state.h"

namespace py = pybind11;

PYBIND11_MODULE(battleship_core, m) {
    m.doc() = "Battleship C++ core module";

    // Перечисления
    py::enum_<Orientation>(m, "Orientation")
        .value("Horizontal", Orientation::Horizontal)
        .value("Vertical", Orientation::Vertical);

    py::enum_<Cell>(m, "Cell")
        .value("Water", Cell::Water)
        .value("Ship", Cell::Ship)
        .value("Miss", Cell::Miss)
        .value("Hit", Cell::Hit);

    py::enum_<Strategy>(m, "Strategy")
        .value("Heat", Strategy::Heat)
        .value("Hunt", Strategy::Hunt);

    py::enum_<ShotResult>(m, "ShotResult")
        .value("Miss", ShotResult::Miss)
        .value("Hit", ShotResult::Hit)
        .value("Sunk", ShotResult::Sunk)
        .value("Invalid", ShotResult::Invalid);

    // Игровое поле
    py::class_<Board>(m, "Board")
        .def(py::init<int>(), py::arg("seed") = 0)
        .def("place_ship", &Board::place_ship)
        .def("random_fleet", &Board::random_fleet)
        .def("shoot", &Board::shoot)
        .def("all_sunk", &Board::all_sunk)
        .def("cell", &Board::cell)
        .def("heat_map", &Board::heat_map);

    // Бот
    py::class_<Bot>(m, "Bot")
        .def(py::init<const Board&, Strategy>(), py::arg("board"),
             py::arg("strategy") = Strategy::Heat, py::keep_alive<1, 2>())
        .def("move", &Bot::move)
        .def("on_result", &Bot::on_result)
        .def("last_heat_map", &Bot::last_heat_map);

    // История и состояние партии
    py::class_<ShotRecord>(m, "ShotRecord")
        .def_readonly("player", &ShotRecord::player)
        .def_readonly("x", &ShotRecord::x)
        .def_readonly("y", &ShotRecord::y)
        .def_readonly("result", &ShotRecord::result);

    py::class_<GameState>(m, "GameState")
        .def(py::init<>())
        .def("record", &GameState::record)
        .def("moves_count", &GameState::moves_count)
        .def("hits_count", &GameState::hits_count)
        .def("accuracy", &GameState::accuracy)
        .def("is_finished", &GameState::is_finished)
        .def("set_finished", &GameState::set_finished)
        .def("history", &GameState::history);
}
