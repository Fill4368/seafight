"""Логи партий: сохранение в JSON, чтение с проверкой и сводная таблица.

Формат файла logs/game_YYYYMMDD_HHMMSS.json:
{
  "timestamp": "2026-12-20T15:11:32", "mode": "human_vs_bot", "winner": "human",
  "moves": 47, "accuracy": {"human": 0.32, "bot": 0.41},
  "history": [{"player": 0, "x": 3, "y": 4, "result": "Hit"}, ...],
  "seed": 123, "bots": {"bot": "heat"}, "aborted": false
}
seed и bots позволяют воспроизвести партию заново (на той же платформе:
расстановка и боты используют rand() из C++).
"""
import json
import os
from datetime import datetime

LOGS_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "logs")

_REQUIRED = ("timestamp", "mode", "winner", "moves", "accuracy", "history")
_OPTIONAL = ("seed", "bots", "aborted")
_STRATEGIES = ("heat", "hunt")
_HEADER = ("Режим", "Партий", "Побед heat", "Побед hunt", "Среднее ходов", "Винрейт heat")


class GameLogError(ValueError):
    """Лог партии нельзя прочитать или он повреждён (сообщение понятно пользователю)."""


def _validate(data, name: str) -> None:
    if not isinstance(data, dict):
        raise GameLogError(f"{name}: ожидался JSON-объект с описанием партии")
    missing = [key for key in _REQUIRED if key not in data]
    if missing:
        raise GameLogError(f"{name}: нет полей {', '.join(missing)}")
    if not isinstance(data["history"], list):
        raise GameLogError(f"{name}: поле history должно быть списком")
    if not isinstance(data["moves"], int) or isinstance(data["moves"], bool):
        raise GameLogError(f"{name}: поле moves должно быть целым числом")
    if len(data["history"]) != data["moves"]:
        raise GameLogError(
            f"{name}: moves={data['moves']}, а в history {len(data['history'])} ходов")
    for i, step in enumerate(data["history"]):
        if not isinstance(step, dict) or not {"player", "x", "y", "result"} <= step.keys():
            raise GameLogError(f"{name}: некорректная запись хода №{i + 1}")


def save_game(result: dict, path: str) -> str:
    """Сохраняет результат партии (из play_*) в JSON-файл; возвращает путь."""
    data = {"timestamp": result.get("timestamp") or datetime.now().isoformat(timespec="seconds")}
    for key in _REQUIRED[1:] + _OPTIONAL:
        if key in result:
            data[key] = result[key]
    _validate(data, os.path.basename(path))
    folder = os.path.dirname(path)
    if folder:
        os.makedirs(folder, exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False, indent=2)
    return path


def new_log_path(logs_dir: str = LOGS_DIR, now: datetime | None = None) -> str:
    """logs/game_YYYYMMDD_HHMMSS.json; если файл есть (партии в одну секунду) — суффикс _002, _003…"""
    stamp = (now or datetime.now()).strftime("%Y%m%d_%H%M%S")
    path = os.path.join(logs_dir, f"game_{stamp}.json")
    n = 2
    while os.path.exists(path):
        path = os.path.join(logs_dir, f"game_{stamp}_{n:03d}.json")
        n += 1
    return path


def save_game_auto(result: dict, logs_dir: str = LOGS_DIR) -> str:
    """Сохраняет партию в logs/game_<время>.json и возвращает путь."""
    return save_game(result, new_log_path(logs_dir))


def load_game(path: str) -> dict:
    """Читает лог партии. Бросает GameLogError с понятным текстом, если файл
    нельзя прочитать, это не JSON или число ходов не совпадает с историей."""
    name = os.path.basename(path)
    try:
        with open(path, encoding="utf-8") as f:
            data = json.load(f)
    except FileNotFoundError:
        raise GameLogError(f"{name}: файл не найден") from None
    except OSError as e:
        raise GameLogError(f"{name}: не удалось прочитать файл ({e.strerror})") from None
    except (json.JSONDecodeError, UnicodeDecodeError) as e:
        where = f" (строка {e.lineno})" if isinstance(e, json.JSONDecodeError) else ""
        raise GameLogError(f"{name}: файл повреждён, это не корректный JSON{where}") from None
    _validate(data, name)
    return data


def _row_label(game: dict) -> str:
    bots = game.get("bots") or {}
    kinds = sorted(set(bots.values()))
    if game["mode"] == "bot_vs_bot" and kinds != list(_STRATEGIES):
        return f"{game['mode']} ({'+'.join(sorted(bots.values()))})"
    return str(game["mode"])


def summary(logs_dir: str = LOGS_DIR) -> str:
    """Таблица по всем логам в logs_dir: партии, победы стратегий, среднее число ходов.

    Прерванные партии (aborted) в таблицу не входят, повреждённые файлы
    пропускаются и перечисляются под таблицей. Пустая папка — только заголовок."""
    games, broken = [], []
    if os.path.isdir(logs_dir):
        for name in sorted(os.listdir(logs_dir)):
            if name.endswith(".json"):
                try:
                    games.append(load_game(os.path.join(logs_dir, name)))
                except GameLogError as e:
                    broken.append(str(e))

    groups: dict[str, list[dict]] = {}
    aborted = 0
    for game in games:
        if game.get("aborted"):
            aborted += 1
            continue
        groups.setdefault(_row_label(game), []).append(game)

    rows = []
    for label, items in sorted(groups.items()):
        wins = {s: 0 for s in _STRATEGIES}
        played = {s: 0 for s in _STRATEGIES}
        for game in items:
            bots = game.get("bots") or {}
            for kind in set(bots.values()):
                if kind in played:
                    played[kind] += 1
            kind = bots.get(game["winner"])
            if kind in wins:
                wins[kind] += 1
        avg = sum(g["moves"] for g in items) / len(items)
        heat_rate = f"{wins['heat'] / len(items):.0%}" if played["heat"] else "-"
        rows.append((
            label, str(len(items)),
            str(wins["heat"]) if played["heat"] else "-",
            str(wins["hunt"]) if played["hunt"] else "-",
            f"{avg:.1f}", heat_rate,
        ))

    table = [_HEADER] + rows
    widths = [max(len(row[i]) for row in table) for i in range(len(_HEADER))]
    lines = ["  ".join(cell.ljust(w) for cell, w in zip(row, widths)).rstrip() for row in table]
    if aborted:
        lines.append(f"Прерванных партий (не учтены): {aborted}")
    for message in broken:
        lines.append(f"Пропущен повреждённый лог — {message}")
    return "\n".join(lines)
