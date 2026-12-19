#include "game_state.h"

void GameState::record(int player, int x, int y, ShotResult result) {
    ShotRecord item;
    item.player = player;
    item.x = x;
    item.y = y;
    item.result = result;
    history_.push_back(item);
}

int GameState::moves_count() const {
    return static_cast<int>(history_.size());
}

int GameState::hits_count(int player) const {
    int hits = 0;
    for (int i = 0; i < history_.size(); ++i) {
        if (history_[i].player == player) {
            if (history_[i].result == ShotResult::Hit || history_[i].result == ShotResult::Sunk) {
                hits++;
            }
        }
    }
    return hits;
}

double GameState::accuracy(int player) const {
    int total_player_shots = 0;
    int player_hits = 0;

    for (int i = 0; i < history_.size(); ++i) {
        if (history_[i].player == player) {
            total_player_shots++;
            if (history_[i].result == ShotResult::Hit || history_[i].result == ShotResult::Sunk) {
                player_hits++;
            }
        }
    }

    if (total_player_shots == 0) {
        return 0.0;
    }

    return static_cast<double>(player_hits) / total_player_shots;
}

bool GameState::is_finished() const {
    return finished_;
}

const std::vector<ShotRecord>& GameState::history() const {
    return history_;
}

void GameState::set_finished(bool f) {
    finished_ = f;
}
