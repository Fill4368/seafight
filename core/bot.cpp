#include "bot.h"
#include <cstdlib>

Bot::Bot(const Board& board, Strategy strategy) : board_(board), strategy_(strategy) {
    for (int y = 0; y < Board::SIZE; ++y) {
        for (int x = 0; x < Board::SIZE; ++x) {
            forbidden_[y][x] = false;
        }
    }
    heat_ = std::vector<std::vector<double>>(Board::SIZE, std::vector<double>(Board::SIZE, 0.0));
}

bool Bot::is_inside(int x, int y) const {
    return x >= 0 && x < Board::SIZE && y >= 0 && y < Board::SIZE;
}

void Bot::mark_around_sunk() {
    for (int i = 0; i < wounded_.size(); ++i) {
        int cx = wounded_[i].first;
        int cy = wounded_[i].second;

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                int nx = cx + dx;
                int ny = cy + dy;
                if (is_inside(nx, ny)) {
                    forbidden_[ny][nx] = true;
                }
            }
        }
    }
}

void Bot::on_result(int x, int y, ShotResult result) {
    if (!is_inside(x, y)) {
        return;
    }

    forbidden_[y][x] = true;

    if (result == ShotResult::Hit) {
        wounded_.push_back({ x, y });

        if (wounded_.size() >= 2) {
            has_orientation_ = true;
            if (wounded_[0].second == wounded_[1].second) {
                orientation_ = Orientation::Horizontal;
            }
            else {
                orientation_ = Orientation::Vertical;
            }
        }
    }
    else if (result == ShotResult::Sunk) {
        wounded_.push_back({ x, y });
        mark_around_sunk();
        wounded_.clear();
        has_orientation_ = false;
    }
}

void Bot::update_heat_map() {
    for (int y = 0; y < Board::SIZE; ++y) {
        for (int x = 0; x < Board::SIZE; ++x) {
            heat_[y][x] = 0.0;
        }
    }

    for (int size = 1; size <= 4; ++size) {
        for (int y = 0; y < Board::SIZE; ++y) {
            for (int x = 0; x < Board::SIZE; ++x) {

                if (x + size <= Board::SIZE) {
                    bool can_place = true;
                    for (int k = 0; k < size; ++k) {
                        int cx = x + k;
                        int cy = y;
                        if (forbidden_[cy][cx] || board_.cell(cx, cy) == Cell::Miss || board_.cell(cx, cy) == Cell::Hit) {
                            can_place = false;
                            break;
                        }
                    }
                    if (can_place) {
                        for (int k = 0; k < size; ++k) {
                            heat_[y][x + k] += 1.0;
                        }
                    }
                }

                if (size > 1 && y + size <= Board::SIZE) {
                    bool can_place = true;
                    for (int k = 0; k < size; ++k) {
                        int cx = x;
                        int cy = y + k;
                        if (forbidden_[cy][cx] || board_.cell(cx, cy) == Cell::Miss || board_.cell(cx, cy) == Cell::Hit) {
                            can_place = false;
                            break;
                        }
                    }
                    if (can_place) {
                        for (int k = 0; k < size; ++k) {
                            heat_[y + k][x] += 1.0;
                        }
                    }
                }

            }
        }
    }
}

std::pair<int, int> Bot::move() {
    if (!wounded_.empty()) {
        std::vector<std::pair<int, int>> candidates;

        if (has_orientation_) {
            for (int i = 0; i < wounded_.size(); ++i) {
                int wx = wounded_[i].first;
                int wy = wounded_[i].second;

                if (orientation_ == Orientation::Horizontal) {
                    if (is_inside(wx - 1, wy) && !forbidden_[wy][wx - 1]) {
                        candidates.push_back({ wx - 1, wy });
                    }
                    if (is_inside(wx + 1, wy) && !forbidden_[wy][wx + 1]) {
                        candidates.push_back({ wx + 1, wy });
                    }
                }
                else {
                    if (is_inside(wx, wy - 1) && !forbidden_[wy - 1][wx]) {
                        candidates.push_back({ wx, wy - 1 });
                    }
                    if (is_inside(wx, wy + 1) && !forbidden_[wy + 1][wx]) {
                        candidates.push_back({ wx, wy + 1 });
                    }
                }
            }
        }

        if (candidates.empty()) {
            int wx = wounded_[0].first;
            int wy = wounded_[0].second;
            int dx[4] = { -1, 1, 0, 0 };
            int dy[4] = { 0, 0, -1, 1 };

            for (int d = 0; d < 4; ++d) {
                int nx = wx + dx[d];
                int ny = wy + dy[d];
                if (is_inside(nx, ny) && !forbidden_[ny][nx]) {
                    candidates.push_back({ nx, ny });
                }
            }
        }

        if (!candidates.empty()) {
            int idx = rand() % candidates.size();
            return candidates[idx];
        }
    }

    if (strategy_ == Strategy::Hunt) {
        return random_free_cell();
    }

    update_heat_map();

    double max_heat = -1.0;
    std::vector<std::pair<int, int>> best_cells;

    for (int y = 0; y < Board::SIZE; ++y) {
        for (int x = 0; x < Board::SIZE; ++x) {
            if (!forbidden_[y][x]) {
                if (heat_[y][x] > max_heat) {
                    max_heat = heat_[y][x];
                    best_cells.clear();
                    best_cells.push_back({ x, y });
                }
                else if (heat_[y][x] == max_heat) {
                    best_cells.push_back({ x, y });
                }
            }
        }
    }

    if (!best_cells.empty()) {
        int idx = rand() % best_cells.size();
        return best_cells[idx];
    }

    return { -1, -1 };  
}

std::pair<int, int> Bot::random_free_cell() const {
    std::vector<std::pair<int, int>> free_cells;
    for (int y = 0; y < Board::SIZE; ++y) {
        for (int x = 0; x < Board::SIZE; ++x) {
            Cell c = board_.cell(x, y);
            if (!forbidden_[y][x] && c != Cell::Miss && c != Cell::Hit) {
                free_cells.push_back({ x, y });
            }
        }
    }
    if (free_cells.empty()) {
        return { -1, -1 };
    }
    return free_cells[rand() % free_cells.size()];
}

const std::vector<std::vector<double>>& Bot::last_heat_map() const {
    return heat_;
}
