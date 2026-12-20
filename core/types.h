#pragma once

enum class Orientation {
    Horizontal,
    Vertical
};

enum class Cell {
    Water,
    Ship,
    Miss,
    Hit
};

// Стратегия поиска кораблей (добивание раненого корабля одинаково у обеих)
enum class Strategy {
    Heat,   // поиск по карте плотности (heat map)
    Hunt    // поиск случайными выстрелами
};

enum class ShotResult {
    Miss,
    Hit,
    Sunk,
    Invalid
};
