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

    std::cout << "All Board tests passed successfully!" << std::endl;
    return 0;
}
