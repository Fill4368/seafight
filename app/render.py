"""Консольная отрисовка полей (без графики).

Доска — любой объект с методом ``cell(x, y)``, где x — столбец (a-j),
y — строка (1-10), как в core/board.h. Значение клетки — enum ``Cell``
(Water / Ship / Miss / Hit): подходит и enum из pybind11, и обычный Python-enum.
"""

SIZE = 10

WATER = "~"
MISS = "□"
HIT = "■"
SHIP = "#"

LETTERS = "abcdefghij"

# Ширина одного поля: "NN " (3) + 10 клеток через пробел (19) = 22
BOARD_WIDTH = 3 + SIZE * 2 - 1
GAP = "    "

_FALLBACK = ("Water", "Ship", "Miss", "Hit")  # порядок как в core/types.h


def _cell_name(cell) -> str:
    """Имя клетки: 'Water' | 'Ship' | 'Miss' | 'Hit'."""
    name = getattr(cell, "name", None)
    if name is not None:
        return str(name)
    return _FALLBACK[int(cell)]


def _symbol(cell, reveal: bool) -> str:
    name = _cell_name(cell)
    if name == "Hit":
        return HIT
    if name == "Miss":
        return MISS
    if name == "Ship" and reveal:
        return SHIP
    return WATER  # вода, а у врага ещё и нетронутые корабли


def _board_lines(board, reveal: bool) -> list[str]:
    lines = ["   " + " ".join(LETTERS.upper())]
    for y in range(SIZE):
        row = " ".join(_symbol(board.cell(x, y), reveal) for x in range(SIZE))
        lines.append(f"{y + 1:>2} {row}")
    return lines


def render_board(board, reveal: bool = False) -> str:
    """Одно поле 10×10 с подписями столбцов (A-J) и строк (1-10).

    reveal=False — только выстрелы (поле врага): корабли скрыты, видны
    лишь промахи и попадания. reveal=True — всё поле (своё), корабли '#'.
    Символы: ~ вода, □ промах, ■ попадание, # корабль.
    """
    return "\n".join(_board_lines(board, reveal))


def render_two_boards(my_board, enemy_board) -> str:
    """Два поля рядом: слева своё (целиком), справа противника (только выстрелы)."""
    left = _board_lines(my_board, reveal=True)
    right = _board_lines(enemy_board, reveal=False)
    title = "Ваше поле".center(BOARD_WIDTH) + GAP + "Поле противника".center(BOARD_WIDTH)
    rows = [l.ljust(BOARD_WIDTH) + GAP + r for l, r in zip(left, right)]
    return "\n".join([title.rstrip(), *rows])
