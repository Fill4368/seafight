#pragma once
#include "board.h"
#include <vector>
#include <utility>

class Bot {
public:
    explicit Bot(const Board& board, Strategy strategy = Strategy::Heat);

    std::pair<int, int> move();
    void on_result(int x, int y, ShotResult result);
    const std::vector<std::vector<double>>& last_heat_map() const;

private:
    const Board& board_;
    Strategy strategy_;
    std::vector<std::pair<int, int>> wounded_;
    bool forbidden_[Board::SIZE][Board::SIZE];
    std::vector<std::vector<double>> heat_;
    bool has_orientation_ = false;
    Orientation orientation_ = Orientation::Horizontal;

    bool is_inside(int x, int y) const;
    void mark_around_sunk();
    void update_heat_map();
    std::pair<int, int> random_free_cell() const;
};
