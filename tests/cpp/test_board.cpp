#include "board.h"
#include <cassert>
#include <iostream>

int main() {
    Board b;

    // 1. Ставим 4-палубный горизонтально в (0,0) -> клетки (0,0), (1,0), (2,0), (3,0)
    assert(b.place_ship(0, 0, 4, Orientation::Horizontal) == true);

    // 2. Выход за границу справа (8,0 длиной 4) -> false
    assert(b.place_ship(8, 0, 4, Orientation::Horizontal) == false);

    // 3. Касание по вертикали (0,1) -> false
    assert(b.place_ship(0, 1, 2, Orientation::Horizontal) == false);

    // 4. Касание углами по диагонали (4,1) -> false
    assert(b.place_ship(4, 1, 2, Orientation::Horizontal) == false);

    // 5. Через одну клетку (5,0) -> true
    assert(b.place_ship(5, 0, 2, Orientation::Horizontal) == true);

    // 6. Проверяем, что после неудачной постановки поле не испортилось
    assert(b.place_ship(0, 1, 3, Orientation::Vertical) == false);
    assert(b.cell(0, 1) == Cell::Water);
    assert(b.cell(0, 2) == Cell::Water);

    // 7. Проверяем, что одинаковый seed даёт два одинаковых поля и ровно 20 палуб
    Board r1(42);
    r1.random_fleet();

    Board r2(42);
    r2.random_fleet();

    int ship_cells = 0;
    for (int y = 0; y < Board::SIZE; ++y) {
        for (int x = 0; x < Board::SIZE; ++x) {
            assert(r1.cell(x, y) == r2.cell(x, y));
            if (r1.cell(x, y) == Cell::Ship) {
                ship_cells++;
            }
        }
    }
    assert(ship_cells == 20); // 4 + 3 + 3 + 2 + 2 + 2 + 1 + 1 + 1 + 1 = 20

    // 8. 100 случайных генераций флота
    for (int i = 0; i < 100; ++i) {
        Board rb(i);
        rb.random_fleet();
        // На заполненном по правилам поле новый 4-палубный корабль в (0,0) не влезет
        assert(rb.place_ship(0, 0, 4, Orientation::Horizontal) == false);
    }

    // Тесты для Issue #6: Board::shoot и обводка при потоплении
    Board sb;
    // Корабль 1: двухпалубный в (1, 1) и (2, 1) — со всех сторон окружён водой
    sb.place_ship(1, 1, 2, Orientation::Horizontal);
    // Корабль 2: однопалубный у края поля в (0, 9)
    sb.place_ship(0, 9, 1, Orientation::Horizontal);

    // Кейс 9: выстрел за границу -> Invalid
    assert(sb.shoot(-1, 0) == ShotResult::Invalid);
    assert(sb.shoot(10, 5) == ShotResult::Invalid);

    // Кейс 1: выстрел в воду -> Miss
    assert(sb.shoot(5, 5) == ShotResult::Miss);
    assert(sb.cell(5, 5) == Cell::Miss);

    // Кейс 6: повторный выстрел в Miss -> Invalid
    assert(sb.shoot(5, 5) == ShotResult::Invalid);
    assert(sb.cell(5, 5) == Cell::Miss);

    // Кейс 2: выстрел в палубу (не последний) -> Hit
    assert(sb.shoot(1, 1) == ShotResult::Hit);
    assert(sb.cell(1, 1) == Cell::Hit);
    assert(sb.all_sunk() == false);

    // Кейс 7: повторный выстрел в Hit -> Invalid
    assert(sb.shoot(1, 1) == ShotResult::Invalid);

    // Кейс 3 и 4: добивание корабля -> Sunk и авто-обводка всех соседей (квадрат от 0,0 до 3,2)
    assert(sb.shoot(2, 1) == ShotResult::Sunk);
    for (int y = 0; y <= 2; ++y) {
        for (int x = 0; x <= 3; ++x) {
            if ((x == 1 && y == 1) || (x == 2 && y == 1)) {
                assert(sb.cell(x, y) == Cell::Hit);
            }
            else {
                assert(sb.cell(x, y) == Cell::Miss);
            }
        }
    }

    // Кейс 5: проверка, что чужой Ship не затирается при обводке (имитируем соседа вплотную)
    Board neighbor_test;
    neighbor_test.place_ship(0, 0, 1, Orientation::Horizontal);
    neighbor_test.place_ship(2, 0, 1, Orientation::Horizontal);
    assert(neighbor_test.shoot(0, 0) == ShotResult::Sunk);
    assert(neighbor_test.cell(1, 0) == Cell::Miss); // вода между ними стала Miss
    assert(neighbor_test.cell(2, 0) == Cell::Ship); // соседний корабль остался Ship

    // Кейс 8: потопление последнего корабля -> Sunk + all_sunk() == true
    assert(sb.shoot(0, 9) == ShotResult::Sunk);
    assert(sb.cell(0, 8) == Cell::Miss); // обводка у края поля сработала без выхода за границы
    assert(sb.cell(1, 8) == Cell::Miss);
    assert(sb.cell(1, 9) == Cell::Miss);
    assert(sb.all_sunk() == true);

    std::cout << "All Board tests passed successfully!" << std::endl;
    return 0;
}
