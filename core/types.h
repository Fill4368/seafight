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

enum class ShotResult {
    Miss,
    Hit,
    Sunk,
    Invalid
};
