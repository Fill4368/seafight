import pytest

import input as game_input
from input import ask_coord, format_coord, parse_coord


@pytest.mark.parametrize(
    "text, expected",
    [
        ("a5", (0, 4)),
        ("A5", (0, 4)),
        ("j10", (9, 9)),
        ("J10", (9, 9)),
        ("a1", (0, 0)),
        ("k1", None),
        ("a0", None),
        ("a11", None),
        ("a05", None),
        ("", None),
        ("   ", None),
        ("abc", None),
        ("z99", None),
        ("5a", None),
        ("a 5", None),  # пробел внутри — ошибка (зафиксировано в докстринге)
        (" a5 ", (0, 4)),  # пробелы по краям игнорируются
        ("a-5", None),
        ("a5\n", (0, 4)),
    ],
)
def test_parse_coord(text, expected):
    assert parse_coord(text) == expected


def test_parse_coord_non_string():
    assert parse_coord(None) is None


def test_format_coord_roundtrip():
    for x in range(10):
        for y in range(10):
            assert parse_coord(format_coord(x, y)) == (x, y)


def _feed(monkeypatch, answers):
    it = iter(answers)
    monkeypatch.setattr("builtins.input", lambda prompt="": next(it))


def test_ask_coord_repeats_on_garbage(monkeypatch, capsys):
    _feed(monkeypatch, ["z99", "abc", "", "a11", "a5"])
    valid = {(x, y) for x in range(10) for y in range(10)}
    assert ask_coord(valid) == (0, 4)
    assert capsys.readouterr().out.count(game_input.ERROR_MESSAGE) == 4


def test_ask_coord_rejects_cell_outside_valid(monkeypatch, capsys):
    _feed(monkeypatch, ["a5", "b6"])
    assert ask_coord({(1, 5)}) == (1, 5)
    assert game_input.ERROR_MESSAGE in capsys.readouterr().out
