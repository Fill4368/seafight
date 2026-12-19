#include "ship.h"
#include <cassert>
#include <iostream>

int main() {
    Ship s(0, 0, 3, Orientation::Horizontal);

    // 1. Проверка принадлежности клеток
    assert(s.contains(2, 0) == true);
    assert(s.contains(3, 0) == false);

    // 2. Попадание и проверка повторного выстрела
    assert(s.hit(1, 0) == true);
    assert(s.hits() == 1);
    assert(s.hit(1, 0) == false);
    assert(s.hits() == 1);

    // 3. Не потоплен при 2 из 3
    assert(s.hit(0, 0) == true);
    assert(s.is_sunk() == false);

    // 4. Потоплен при 3 из 3
    assert(s.hit(2, 0) == true);
    assert(s.is_sunk() == true);

    std::cout << "All Ship tests passed successfully!" << std::endl;
    return 0;
}
