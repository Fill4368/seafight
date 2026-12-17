import battleship_core


def test_add():
    assert battleship_core.add(2, 3) == 5
    assert battleship_core.add(-1, 1) == 0
