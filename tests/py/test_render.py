from enum import Enum

from render import HIT, MISS, SHIP, WATER, render_board, render_two_boards


class Cell(Enum):
    Water = 0
    Ship = 1
    Miss = 2
    Hit = 3


class FakeBoard:
    """Минимальная доска: только метод cell(x, y), как у battleship_core.Board."""

    def __init__(self, cells=None):
        self._cells = cells or {}

    def cell(self, x, y):
        return self._cells.get((x, y), Cell.Water)


def _board():
    return FakeBoard({(0, 0): Cell.Ship, (1, 0): Cell.Hit, (2, 0): Cell.Miss, (9, 9): Cell.Ship})


def test_empty_board_is_all_water():
    lines = render_board(FakeBoard()).split("\n")
    assert len(lines) == 11
    assert all(set(row[3:].replace(" ", "")) == {WATER} for row in lines[1:])


def test_enemy_view_hides_ships():
    text = render_board(_board(), reveal=False)
    assert SHIP not in text
    assert HIT in text and MISS in text


def test_own_view_shows_ships():
    text = render_board(_board(), reveal=True)
    assert text.count(SHIP) == 2
    assert HIT in text and MISS in text


def test_cell_positions():
    rows = render_board(_board(), reveal=True).split("\n")
    assert rows[1].split()[1:4] == [SHIP, HIT, MISS]  # строка 1: a1, b1, c1
    assert rows[10].split()[-1] == SHIP  # j10


def test_two_boards_titles_and_alignment():
    text = render_two_boards(_board(), _board())
    lines = text.split("\n")
    assert "Ваше поле" in lines[0] and "Поле противника" in lines[0]
    assert len(lines) == 12
    widths = {len(line) for line in lines[1:]}
    assert len(widths) == 1  # все строки одной длины — нет «съезда»
    assert lines[0].index("Поле противника") == lines[1].index("A", 5)  # заголовок над правым полем


def test_two_boards_hides_enemy_ships_but_not_own():
    text = render_two_boards(_board(), _board())
    assert text.count(SHIP) == 2  # только на своём поле
