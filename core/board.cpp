#include "board.h"
#include <cstdlib>

Board::Board(int seed) : seed_(seed) {
    srand(seed_);
    clear();
}

void Board::clear() {
    for (int y = 0; y < SIZE; ++y) {
        for (int x = 0; x < SIZE; ++x) {
            grid_[y][x] = Cell::Water;
        }
    }
    ships_.clear();
    shots_.clear();
}

bool Board::is_inside(int x, int y) const {
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE;
}

Cell Board::cell(int x, int y) const {
    if (!is_inside(x, y)) {
        return Cell::Water;
    }
    return grid_[y][x];
}

bool Board::place_ship(int x, int y, int size, Orientation orient) {
    Ship candidate(x, y, size, orient);
    std::vector<std::pair<int, int>> target_cells = candidate.cells();
    for (int i = 0; i < target_cells.size(); ++i) {
        int cx = target_cells[i].first;
        int cy = target_cells[i].second;
        if (!is_inside(cx, cy)) {
            return false;
        }
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                int nx = cx + dx;
                int ny = cy + dy;

                if (is_inside(nx, ny) && grid_[ny][nx] != Cell::Water) {
                    return false;
                }
            }
        }
    }

    for (int i = 0; i < target_cells.size(); ++i) {
        int cx = target_cells[i].first;
        int cy = target_cells[i].second;
        grid_[cy][cx] = Cell::Ship;
    }

    ships_.push_back(candidate);
    return true;
}

void Board::random_fleet() {
    int fleet_sizes[10] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };

    while (true) {
        clear();
        bool all_placed = true;

        for (int i = 0; i < 10; ++i) {
            int size = fleet_sizes[i];
            bool placed = false;
            for (int attempt = 0; attempt < 1000; ++attempt) {
                int x = rand() % SIZE;
                int y = rand() % SIZE;
                Orientation orient = (rand() % 2 == 0) ? Orientation::Horizontal : Orientation::Vertical;

                if (place_ship(x, y, size, orient)) {
                    placed = true;
                    break;
                }
            }

            if (!placed) {
                all_placed = false;
                break;
            }
        }

        if (all_placed) {
            break;
        }
    }
}

ShotResult Board::shoot(int x, int y) {
    if (!is_inside(x, y)) {
        return ShotResult::Invalid;
    }
    if (grid_[y][x] == Cell::Miss || grid_[y][x] == Cell::Hit) {
        return ShotResult::Invalid;
    }
    shots_.push_back({ x, y });
    if (grid_[y][x] == Cell::Water) {
        grid_[y][x] = Cell::Miss;
        return ShotResult::Miss;
    }

    grid_[y][x] = Cell::Hit;
    for (int i = 0; i < ships_.size(); ++i) {
        if (ships_[i].contains(x, y)) {
            ships_[i].hit(x, y);
            if (ships_[i].is_sunk()) {
                std::vector<std::pair<int, int>> sunk_cells = ships_[i].cells();

                for (int c = 0; c < sunk_cells.size(); ++c) {
                    int cx = sunk_cells[c].first;
                    int cy = sunk_cells[c].second;

                    for (int dy = -1; dy <= 1; ++dy) {
                        for (int dx = -1; dx <= 1; ++dx) {
                            int nx = cx + dx;
                            int ny = cy + dy;

                            if (is_inside(nx, ny) && grid_[ny][nx] == Cell::Water) {
                                grid_[ny][nx] = Cell::Miss;
                            }
                        }
                    }
                }
                return ShotResult::Sunk;
            }
            return ShotResult::Hit;
        }
    }

    return ShotResult::Hit;
}
bool Board::all_sunk() const {
    if (ships_.empty()) {
        return false;
    }
    for (int i = 0; i < ships_.size(); ++i) {
        if (!ships_[i].is_sunk()) {
            return false;
        }
    }
    return true;
}

std::vector<std::vector<double>> Board::heat_map() const {
    return std::vector<std::vector<double>>(SIZE, std::vector<double>(SIZE, 0.0));
}

