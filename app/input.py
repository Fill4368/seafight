"""Ввод координат с клавиатуры."""
import re

# Буква a-j (любой регистр) + число 1-10, без пробелов и ведущих нулей.
_COORD_RE = re.compile(r"([a-jA-J])(10|[1-9])")

ERROR_MESSAGE = "Некорректный ввод, попробуйте ещё раз"
PROMPT = "Ваш ход (a5): "


def parse_coord(s: str) -> tuple[int, int] | None:
    """'a5' -> (0, 4): (столбец, строка), оба с нуля. None при ошибке.

    Регистр буквы не важен ('A5' == 'a5'). Пробелы по краям игнорируются
    (' a5 ' -> (0, 4)), но пробел внутри — ошибка: 'a 5' -> None.
    Допустимо a-j и 1-10; 'a0', 'a11', 'k1', 'a05', '' -> None.
    """
    if not isinstance(s, str):
        return None
    m = _COORD_RE.fullmatch(s.strip())
    if m is None:
        return None
    letter, num = m.groups()
    return ord(letter.lower()) - ord("a"), int(num) - 1


def format_coord(x: int, y: int) -> str:
    """(0, 4) -> 'a5'. Обратная к parse_coord (для сообщений игроку)."""
    return f"{chr(ord('a') + x)}{y + 1}"


def ask_coord(valid_cells: set[tuple[int, int]]) -> tuple[int, int]:
    """Спрашивает координату, пока не введут клетку из valid_cells.

    Ошибочный ввод (не координата или клетка вне valid_cells, например
    уже обстрелянная) не роняет игру: печатается сообщение и вопрос
    повторяется. Ctrl+C / Ctrl+D (KeyboardInterrupt / EOFError) не
    перехватываются — это решает вызывающий код.
    """
    while True:
        coord = parse_coord(input(PROMPT))
        if coord is not None and coord in valid_cells:
            return coord
        print(ERROR_MESSAGE)
