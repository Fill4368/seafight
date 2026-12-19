#include "game_state.h"
#include <cassert>
#include <iostream>
#include <cmath>

int main() {
    // 1. Пустая история -> moves_count == 0, accuracy == 0.0, is_finished == false
    GameState gs_empty;
    assert(gs_empty.moves_count() == 0);
    assert(gs_empty.hits_count(0) == 0);
    assert(gs_empty.accuracy(0) == 0.0);
    assert(gs_empty.is_finished() == false);

    // 2. Все промахи -> accuracy == 0.0
    GameState gs_misses;
    for (int i = 0; i < 10; ++i) {
        gs_misses.record(0, i, 0, ShotResult::Miss);
    }
    assert(gs_misses.moves_count() == 10);
    assert(gs_misses.hits_count(0) == 0);
    assert(gs_misses.accuracy(0) == 0.0);

    // 3. Все попадания (включая Sunk) -> accuracy == 1.0
    GameState gs_hits;
    gs_hits.record(1, 0, 0, ShotResult::Hit);
    gs_hits.record(1, 1, 0, ShotResult::Hit);
    gs_hits.record(1, 2, 0, ShotResult::Sunk);
    assert(gs_hits.moves_count() == 3);
    assert(gs_hits.hits_count(1) == 3);
    assert(gs_hits.accuracy(1) == 1.0);

    // 4. Партия из 100 ходов игрока 0 (30 попаданий, 70 промахов) -> accuracy == 0.3
    GameState gs_hundred;
    for (int i = 0; i < 30; ++i) {
        ShotResult res = (i % 5 == 0) ? ShotResult::Sunk : ShotResult::Hit;
        gs_hundred.record(0, i % 10, i / 10, res);
    }
    for (int i = 30; i < 100; ++i) {
        gs_hundred.record(0, i % 10, i / 10, ShotResult::Miss);
    }
    // Добавим ходы второго игрока, чтобы убедиться, что статистика не смешивается
    gs_hundred.record(1, 0, 0, ShotResult::Hit);

    assert(gs_hundred.moves_count() == 101);
    assert(gs_hundred.hits_count(0) == 30);
    assert(std::abs(gs_hundred.accuracy(0) - 0.3) < 0.0001);
    assert(gs_hundred.accuracy(1) == 1.0);

    // 5. Проверка флага окончания игры
    gs_hundred.set_finished(true);
    assert(gs_hundred.is_finished() == true);

    std::cout << "All GameState tests passed successfully!" << std::endl;
    return 0;
}
