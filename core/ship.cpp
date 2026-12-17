#include "ship.h"

Ship::Ship(int x, int y, int size, Orientation orient)
    : x_(x), y_(y), size_(size), orient_(orient), hits_(0) {
}

std::vector<std::pair<int, int>> Ship::cells() const {
    std::vector<std::pair<int, int>> result;

    for (int i = 0; i < size_; ++i) {
        if (orient_ == Orientation::Horizontal) {
            result.push_back({ x_ + i, y_ });
        }
        else {
            result.push_back({ x_, y_ + i });
        }
    }
    return result;
}

bool Ship::contains(int x, int y) const {
    std::vector<std::pair<int, int>> ship_cells = cells();

    for (int i = 0; i < ship_cells.size(); ++i) {
        if (ship_cells[i].first == x && ship_cells[i].second == y) {
            return true;
        }
    }
    return false;
}

bool Ship::hit(int x, int y) {
    if (!contains(x, y)) {
        return false;
    }
    for (int i = 0; i < hit_cells_.size(); ++i) {
        if (hit_cells_[i].first == x && hit_cells_[i].second == y) {
            return false;
        }
    }
    hit_cells_.push_back({ x, y });
    hits_++;
    return true;
}

int Ship::hits() const {
    return hits_;
}

int Ship::size() const {
    return size_;
}

bool Ship::is_sunk() const {
    return hits_ == size_;
}
