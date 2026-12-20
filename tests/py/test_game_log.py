import json
import os
from datetime import datetime

import pytest

pytest.importorskip("battleship_core", reason="сначала соберите модуль: build.sh / build.bat")

from game_log import (GameLogError, load_game, new_log_path, save_game,  # noqa: E402
                      save_game_auto, summary)
from game_loop import play_bot_vs_bot, run_bot_series  # noqa: E402

HEADER_WORDS = ("Режим", "Партий", "Побед heat", "Побед hunt", "Среднее ходов")


def test_round_trip(tmp_path):
    res = play_bot_vs_bot("hunt", "heat", seed=3)
    path = save_game(res, str(tmp_path / "g.json"))
    loaded = load_game(path)
    for key in ("mode", "winner", "moves", "accuracy", "history", "seed", "bots", "aborted"):
        assert loaded[key] == res[key]
    assert len(loaded["history"]) == loaded["moves"] == res["moves"]
    datetime.fromisoformat(loaded["timestamp"])


def test_replay_from_log_gives_same_game(tmp_path):
    res = play_bot_vs_bot("hunt", "heat", seed=11)
    log = load_game(save_game(res, str(tmp_path / "g.json")))
    again = play_bot_vs_bot(log["bots"]["bot1"], log["bots"]["bot2"], seed=log["seed"])
    assert again["history"] == log["history"] and again["winner"] == log["winner"]


def test_unique_names_within_one_second(tmp_path):
    now = datetime(2026, 12, 20, 15, 11, 32)
    names = set()
    for _ in range(3):
        path = new_log_path(str(tmp_path), now)
        open(path, "w").close()
        names.add(os.path.basename(path))
    assert "game_20261220_151132.json" in names and len(names) == 3


def test_summary_empty_dir_is_header_only(tmp_path):
    lines = summary(str(tmp_path)).split("\n")
    assert len(lines) == 1 and all(word in lines[0] for word in HEADER_WORDS)
    assert summary(str(tmp_path / "нет_такой_папки")) == lines[0]


def test_summary_counts_series(tmp_path):
    run_bot_series("hunt", "heat", 25, seed=1, save_dir=str(tmp_path))
    assert len(list(tmp_path.glob("game_*.json"))) == 25
    lines = summary(str(tmp_path)).split("\n")
    assert len(lines) == 2
    cells = lines[1].split()
    assert cells[0] == "bot_vs_bot" and cells[1] == "25"
    assert int(cells[2]) + int(cells[3]) == 25  # побед heat + побед hunt


@pytest.mark.parametrize("content", ["{не json", "", '{"moves": 3', "[1, 2]", "null"])
def test_broken_json_gives_readable_error(tmp_path, content):
    path = tmp_path / "bad.json"
    path.write_text(content, encoding="utf-8")
    with pytest.raises(GameLogError) as err:
        load_game(str(path))
    assert "bad.json" in str(err.value)


def test_moves_mismatch_and_missing_fields(tmp_path):
    res = play_bot_vs_bot("heat", "heat", seed=2)
    path = save_game(res, str(tmp_path / "g.json"))
    data = json.load(open(path, encoding="utf-8"))
    data["moves"] += 1
    (tmp_path / "m.json").write_text(json.dumps(data), encoding="utf-8")
    with pytest.raises(GameLogError, match="moves"):
        load_game(str(tmp_path / "m.json"))
    del data["winner"]
    (tmp_path / "w.json").write_text(json.dumps(data), encoding="utf-8")
    with pytest.raises(GameLogError, match="winner"):
        load_game(str(tmp_path / "w.json"))
    with pytest.raises(GameLogError, match="не найден"):
        load_game(str(tmp_path / "нет.json"))


def test_summary_skips_broken_log_and_reports_it(tmp_path):
    save_game_auto(play_bot_vs_bot("hunt", "heat", seed=1), str(tmp_path))
    (tmp_path / "game_broken.json").write_text("{oops", encoding="utf-8")
    text = summary(str(tmp_path))
    assert "game_broken.json" in text and "bot_vs_bot" in text
