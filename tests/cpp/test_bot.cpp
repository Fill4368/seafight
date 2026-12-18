#include "bot.h"
#include <cassert>
#include <iostream>
#include <cmath>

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

    std::cout << "All Bot tests passed successfully!" << std::endl;
    return 0;
}
