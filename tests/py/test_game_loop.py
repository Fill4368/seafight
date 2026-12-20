import pytest

pytest.importorskip("battleship_core", reason="сначала соберите модуль: build.sh / build.bat")

import battleship_core as bc  # noqa: E402

from game_loop import MAX_SHOTS, make_bot, play_bot_vs_bot, play_human_vs_bot, run_bot_series  # noqa: E402

ALL_CELLS = [f"{c}{n}" for n in range(1, 11) for c in "abcdefghij"]


def _check_result(res, winners):
    assert not res["aborted"]
    assert res["winner"] in winners
    assert 0 < res["moves"] == len(res["history"]) <= MAX_SHOTS
    last = res["history"][-1]
    assert last["result"] == "Sunk"  # партия заканчивается потоплением последнего корабля


@pytest.mark.parametrize("kinds", [("heat", "heat"), ("hunt", "hunt"), ("hunt", "heat"), ("heat", "hunt")])
def test_bot_vs_bot_finishes(kinds):
    for seed in range(1, 6):
        _check_result(play_bot_vs_bot(*kinds, seed=seed), {"bot1", "bot2"})


def test_bot_vs_bot_is_deterministic():
    a = play_bot_vs_bot("hunt", "heat", seed=7)
    b = play_bot_vs_bot("hunt", "heat", seed=7)
    assert a["history"] == b["history"] and a["winner"] == b["winner"]


def test_bot_vs_bot_100_games():
    stats = run_bot_series("hunt", "heat", 100, seed=1)
    assert stats["aborted"] == 0
    assert stats["wins"]["bot1"] + stats["wins"]["bot2"] == 100


def test_unknown_bot_type():
    with pytest.raises(ValueError):
        play_bot_vs_bot("nope", "heat", seed=1)


def test_turn_changes_only_on_miss():
    res = play_bot_vs_bot("heat", "heat", seed=3)
    hist = res["history"]
    for prev, nxt in zip(hist, hist[1:]):
        if prev["result"] == "Miss":
            assert nxt["player"] != prev["player"]
        else:
            assert nxt["player"] == prev["player"]


def _scripted_input(monkeypatch, answers):
    it = iter(answers)
    monkeypatch.setattr("builtins.input", lambda prompt="": next(it))


def test_human_vs_bot_with_garbage_input(monkeypatch, capsys):
    garbage = ["z99", "abc", "", "a11"]
    _scripted_input(monkeypatch, garbage + ALL_CELLS * 3)
    res = play_human_vs_bot(seed=5)
    _check_result(res, {"human", "bot"})
    out = capsys.readouterr().out
    assert out.count("Некорректный ввод") >= len(garbage)
    assert "Ваше поле" in out and "Поле противника" in out


def test_human_vs_bot_no_repeated_shots(monkeypatch):
    _scripted_input(monkeypatch, ["a1", "a1", "a1"] + ALL_CELLS * 3)
    res = play_human_vs_bot(seed=9)
    seen = set()
    for h in res["history"]:
        key = (h["player"], h["x"], h["y"])
        assert key not in seen
        seen.add(key)


def test_hunt_bot_never_repeats_and_finishes():
    board = bc.Board(11)
    board.random_fleet()
    bot = bc.Bot(board, bc.Strategy.Hunt)
    for _ in range(100):
        if board.all_sunk():
            break
        x, y = bot.move()
        res = board.shoot(x, y)
        assert res != bc.ShotResult.Invalid
        bot.on_result(x, y, res)
    assert board.all_sunk()


def test_stuck_bot_aborts_game_instead_of_hanging(monkeypatch):
    class StuckBot:
        def __init__(self, board): pass
        def move(self): return (-1, -1)
        def on_result(self, x, y, r): pass

    monkeypatch.setattr("game_loop.make_bot", lambda kind, board: StuckBot(board))
    res = play_bot_vs_bot("heat", "heat", seed=1)
    assert res["aborted"] is True and res["winner"] is None


def test_make_bot_types():
    board = bc.Board(1)
    board.random_fleet()
    heat, hunt = make_bot("heat", board), make_bot("hunt", board)
    assert isinstance(heat, bc.Bot) and isinstance(hunt, bc.Bot)
    heat.move()
    hunt.move()
    # heat-бот считает карту плотности, hunt — нет
    assert any(v > 0 for row in heat.last_heat_map() for v in row)
    assert all(v == 0 for row in hunt.last_heat_map() for v in row)
