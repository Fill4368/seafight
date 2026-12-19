#pragma once
#include <vector>
#include "types.h"

struct ShotRecord {
    int player;
    int x;
    int y;
    ShotResult result;
};

class GameState {
public:
    void record(int player, int x, int y, ShotResult result);
    int moves_count() const;
    int hits_count(int player) const;
    double accuracy(int player) const;
    bool is_finished() const;
    const std::vector<ShotRecord>& history() const;
    void set_finished(bool f);

private:
    std::vector<ShotRecord> history_;
    bool finished_ = false;
};
