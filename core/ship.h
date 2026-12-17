#pragma once
#include "types.h"
#include <vector>
#include <utility>

class Ship {
public:
    Ship(int x, int y, int size, Orientation orient);

    bool hit(int x, int y);
    bool is_sunk() const;
    int size() const;
    int hits() const;
    std::vector<std::pair<int, int>> cells() const;
    bool contains(int x, int y) const;

private:
    int x_;
    int y_;
    int size_;
    Orientation orient_;
    int hits_ = 0;
    std::vector<std::pair<int, int>> hit_cells_;
};
