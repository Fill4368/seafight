#include "bot.h"
#include <cassert>
#include <iostream>
#include <cmath>
#include <chrono>

int main() {
    // Кейс 1: когда раненых нет, move() возвращает валидную клетку внутри поля
    Board empty_board;
    Bot b1(empty_board);
    std::pair<int, int> m1 = b1.move();
    assert(m1.first >= 0 && m1.first < Board::SIZE);
    assert(m1.second >= 0 && m1.second < Board::SIZE);

    // Кейс 2: одно попадание в (5,5) -> следующий выстрел строго в одного из 4 соседей
    Bot b2(empty_board);
    b2.on_result(5, 5, ShotResult::Hit);
    std::pair<int, int> m2 = b2.move();
    int dist = std::abs(m2.first - 5) + std::abs(m2.second - 5);
    assert(dist == 1); // сосед по горизонтали или вертикали

    // Кейс 3: два попадания в линию (5,5) и (6,5) -> бот стреляет только в (4,5) или (7,5)
    b2.on_result(6, 5, ShotResult::Hit);
    std::pair<int, int> m3 = b2.move();
    assert(m3.second == 5);
    assert(m3.first == 4 || m3.first == 7);

    // Кейс 4 и DoD: сценарий «попадание -> добивание» на реальном поле (<= 4 ходов после первого попадания)
    Board game_board;
    game_board.place_ship(3, 4, 3, Orientation::Horizontal); // корабль в (3,4), (4,4), (5,4)
    Bot hunter(game_board);

    // Имитируем первое попадание в середину корабля (4, 4)
    ShotResult first = game_board.shoot(4, 4);
    assert(first == ShotResult::Hit);
    hunter.on_result(4, 4, first);

    int steps = 0;
    bool sunk = false;
    while (steps < 4) {
        std::pair<int, int> next_shot = hunter.move();
        ShotResult res = game_board.shoot(next_shot.first, next_shot.second);
        assert(res != ShotResult::Invalid); // бот не должен стрелять в запрещённые клетки
        hunter.on_result(next_shot.first, next_shot.second, res);
        steps++;

        if (res == ShotResult::Sunk) {
            sunk = true;
            break;
        }
    }
    assert(sunk == true);
    assert(steps <= 4);

    // После Sunk wounded_ очищен: следующий ход бота не должен быть в обводку корабля (например, в (4,3))
    for (int i = 0; i < 20; ++i) {
        std::pair<int, int> after_sunk = hunter.move();
        assert(!(after_sunk.first >= 2 && after_sunk.first <= 6 &&
            after_sunk.second >= 3 && after_sunk.second <= 5));
    }

    // --- Тесты для Issue #8: Heat Map ---

    // Кейс 1: на пустом поле центральные клетки имеют больший вес, чем угловые, и карта симметрична
    Board empty_hm;
    Bot hm_bot(empty_hm);
    hm_bot.move(); // запускает расчёт heat map
    const auto& map1 = hm_bot.last_heat_map();

    assert(map1[4][4] > map1[0][0]);       // центр выгоднее угла
    assert(map1[0][0] == map1[9][9]);      // диагональная симметрия углов
    assert(map1[0][9] == map1[9][0]);
    assert(map1[4][4] == map1[5][5]);      // симметрия центра

    // Кейс 2: потопленный однопалубный корабль в углу (0,0) -> обводка (1,0), (0,1), (1,1) имеет heat == 0
    Board corner_board;
    corner_board.place_ship(0, 0, 1, Orientation::Horizontal);
    Bot corner_bot(corner_board);
    ShotResult s_res = corner_board.shoot(0, 0);
    corner_bot.on_result(0, 0, s_res);
    corner_bot.move();
    const auto& map2 = corner_bot.last_heat_map();

    assert(map2[0][0] == 0.0);
    assert(map2[0][1] == 0.0);
    assert(map2[1][0] == 0.0);
    assert(map2[1][1] == 0.0);

    // Кейс 3: move() всегда возвращает клетку с максимальным значением heat_ на 10 случайных полях
    for (int seed = 10; seed < 20; ++seed) {
        Board rand_b(seed);
        rand_b.random_fleet();
        Bot rand_bot(rand_b);

        // Сделаем пару промахов для разнообразия карты
        rand_bot.on_result(seed % 10, (seed * 3) % 10, ShotResult::Miss);

        std::pair<int, int> chosen = rand_bot.move();
        const auto& current_map = rand_bot.last_heat_map();

        double max_val = -1.0;
        for (int y = 0; y < Board::SIZE; ++y) {
            for (int x = 0; x < Board::SIZE; ++x) {
                if (current_map[y][x] > max_val) {
                    max_val = current_map[y][x];
                }
            }
        }
        assert(current_map[chosen.second][chosen.first] == max_val);
    }

    // Замер времени по DoD: среднее время одного хода на 1000 вызовов move() <= 1 мс
    Board bench_board;
    Bot bench_bot(bench_board);
    auto start_time = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < 1000; ++i) {
        bench_bot.move();
    }
    auto end_time = std::chrono::high_resolution_clock::now();
    double total_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
    double avg_ms = total_ms / 1000.0;

    std::cout << "Average Bot::move() time: " << avg_ms << " ms" << std::endl;
    assert(avg_ms <= 1.0);

    // --- Стратегия Hunt: случайный поиск + то же добивание ---

    // Hunt-1: после попадания в (5,5) добивает соседей, после двух в линию — только вдоль линии
    Board hunt_empty;
    Bot hunt_bot(hunt_empty, Strategy::Hunt);
    hunt_bot.on_result(5, 5, ShotResult::Hit);
    std::pair<int, int> h1 = hunt_bot.move();
    assert(std::abs(h1.first - 5) + std::abs(h1.second - 5) == 1);
    hunt_bot.on_result(6, 5, ShotResult::Hit);
    for (int i = 0; i < 20; ++i) {
        std::pair<int, int> h2 = hunt_bot.move();
        assert(h2.second == 5 && (h2.first == 4 || h2.first == 7));
    }

    // Hunt-2: на полных флотах бот не стреляет в обстрелянные клетки и топит весь флот
    for (int seed = 1; seed <= 20; ++seed) {
        Board hb(seed);
        hb.random_fleet();
        Bot bot(hb, Strategy::Hunt);
        int shots = 0;
        while (!hb.all_sunk()) {
            std::pair<int, int> s = bot.move();
            ShotResult r = hb.shoot(s.first, s.second);
            assert(r != ShotResult::Invalid);
            bot.on_result(s.first, s.second, r);
            ++shots;
            assert(shots <= Board::SIZE * Board::SIZE);
        }
    }

    // Hunt-3: все клетки обстреляны -> (-1, -1), shoot() даёт Invalid (у обеих стратегий)
    for (Strategy st : { Strategy::Hunt, Strategy::Heat }) {
        Board full;
        Bot exhausted(full, st);
        for (int y = 0; y < Board::SIZE; ++y) {
            for (int x = 0; x < Board::SIZE; ++x) {
                exhausted.on_result(x, y, ShotResult::Miss);
            }
        }
        std::pair<int, int> none = exhausted.move();
        assert(none.first == -1 && none.second == -1);
        assert(full.shoot(none.first, none.second) == ShotResult::Invalid);
    }

    std::cout << "All Bot tests passed successfully!" << std::endl;
    return 0;
}
