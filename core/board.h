#pragma once
#include "ship.h"
#include "types.h"
#include <vector>
#include <utility>

class Board {
public:
    static const int SIZE = 10;

    Board(int seed = 0);

    bool place_ship(int x, int y, int size, Orientation orient);
    void random_fleet();
    ShotResult shoot(int x, int y);
    bool all_sunk() const;
    Cell cell(int x, int y) const;

    std::vector<std::vector<double>> heat_map() const;

private:
    Cell grid_[SIZE][SIZE];
    std::vector<Ship> ships_;
    std::vector<std::pair<int, int>> shots_;
    int seed_;

    void clear();
    bool is_inside(int x, int y) const;
};
