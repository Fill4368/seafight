"""Игровой цикл (7 шагов из ТЗ) для режимов «человек vs бот» и «бот vs бот».

Игрок 0 ходит первым. Поле board[i] — поле игрока i; игрок i стреляет по
board[1 - i]. Бот игрока i хранит ссылку на поле, по которому стреляет.
"""
import random

import battleship_core as bc

from game_log import save_game_auto
from input import ask_coord, format_coord
from render import SIZE, render_two_boards

MAX_SHOTS = 2 * SIZE * SIZE  # больше выстрелов в одной партии быть не может
_RESULT_TEXT = {"Miss": "мимо", "Hit": "попадание!", "Sunk": "потоплен!"}


def _new_boards(seed: int | None):
    """Два поля со случайными флотами; seed делает партию воспроизводимой."""
    if seed is None:
        seed = random.randrange(1, 2**30)
    boards = []
    for s in (seed, seed + 1):
        board = bc.Board(s)
        board.random_fleet()
        boards.append(board)
    return boards, seed


def make_bot(kind: str, board):
    """Бот из C++ ядра, стреляющий по board: 'heat' — поиск по тепловой карте,
    'hunt' — поиск случайными выстрелами (добивание у обеих стратегий одинаковое)."""
    if kind == "heat":
        return bc.Bot(board, bc.Strategy.Heat)
    if kind == "hunt":
        return bc.Bot(board, bc.Strategy.Hunt)
    raise ValueError(f"Неизвестный тип бота: {kind!r} (ожидается 'hunt' или 'heat')")


def _unshot_cells(board) -> set[tuple[int, int]]:
    return {
        (x, y)
        for y in range(SIZE)
        for x in range(SIZE)
        if board.cell(x, y) not in (bc.Cell.Miss, bc.Cell.Hit)
    }


def _play(boards, movers, bots, after_shot=None) -> dict:
    """Общий цикл. movers[i]() -> (x, y); bots[i] — бот игрока i или None (человек)."""
    state = bc.GameState()
    history = []
    current = 0
    winner = None
    aborted = False

    while not state.is_finished():
        enemy = 1 - current
        x, y = movers[current]()                       # 1. ход
        result = boards[enemy].shoot(x, y)              # 2. выстрел

        if bots[current] is not None:                   # 3. бот узнаёт результат
            bots[current].on_result(x, y, result)

        if result == bc.ShotResult.Invalid:
            # Бот не нашёл допустимую клетку (не должно случаться) — завершаем.
            aborted = True
            state.set_finished(True)
            break

        state.record(current, x, y, result)             # 4. история
        history.append({"player": current, "x": x, "y": y, "result": result.name})
        if after_shot is not None:                      # 5. отрисовка
            after_shot(current, x, y, result)

        if boards[enemy].all_sunk():                    # 7. конец партии
            winner = current
            state.set_finished(True)
        elif len(history) >= MAX_SHOTS:                 # страховка от зацикливания
            aborted = True
            state.set_finished(True)
        elif result == bc.ShotResult.Miss:              # 6. промах — ход переходит
            current = enemy

    return {
        "winner_index": winner,
        "moves": state.moves_count(),
        "history": history,
        "aborted": aborted,
        "accuracy": [state.accuracy(0), state.accuracy(1)],
    }


def play_human_vs_bot(seed: int | None = None) -> dict:
    """Партия человек (игрок 0, ходит первым) против бота.

    Возвращает {'winner': 'human'|'bot'|None, 'moves': int, 'history': list, ...};
    winner=None только если партия прервана из-за сбоя бота.
    Ctrl+C / Ctrl+D пробрасываются вызывающему коду.
    """
    boards, seed = _new_boards(seed)
    human_board, bot_board = boards
    bot = make_bot("heat", human_board)  # бот стреляет по полю человека
    names = ("Вы", "Бот")

    def human_move():
        return ask_coord(_unshot_cells(bot_board))

    def show(player, x, y, result):
        print(f"\n{names[player]}: {format_coord(x, y)} — {_RESULT_TEXT[result.name]}")
        print(render_two_boards(human_board, bot_board))

    print(render_two_boards(human_board, bot_board))
    out = _play(boards, (human_move, bot.move), (None, bot), show)
    out["winner"] = {0: "human", 1: "bot"}.get(out.pop("winner_index"))
    out["accuracy"] = {"human": out["accuracy"][0], "bot": out["accuracy"][1]}
    out["mode"] = "human_vs_bot"
    out["bots"] = {"bot": "heat"}
    out["seed"] = seed
    return out


def play_bot_vs_bot(bot1_type: str, bot2_type: str, seed: int | None = None,
                    render: bool = False) -> dict:
    """Партия бот1 (ходит первым) против бота2; bot_type: 'hunt' | 'heat'.

    Возвращает {'winner': 'bot1'|'bot2'|None, 'moves', 'history', ...}.
    Без input(); render=True печатает оба поля после каждого выстрела.
    """
    boards, seed = _new_boards(seed)
    # бот игрока i стреляет по полю соперника
    bot1 = make_bot(bot1_type, boards[1])
    bot2 = make_bot(bot2_type, boards[0])

    def show(player, x, y, result):
        print(f"\nБот {player + 1} ({(bot1_type, bot2_type)[player]}): "
              f"{format_coord(x, y)} — {_RESULT_TEXT[result.name]}")
        print(render_two_boards(boards[0], boards[1]))

    out = _play(boards, (bot1.move, bot2.move), (bot1, bot2), show if render else None)
    out["winner"] = {0: "bot1", 1: "bot2"}.get(out.pop("winner_index"))
    out["accuracy"] = {"bot1": out["accuracy"][0], "bot2": out["accuracy"][1]}
    out["mode"] = "bot_vs_bot"
    out["bots"] = {"bot1": bot1_type, "bot2": bot2_type}
    out["seed"] = seed
    return out


def run_bot_series(bot1_type: str, bot2_type: str, games: int, seed: int = 1,
                   save_dir: str | None = None) -> dict:
    """Прогон N партий бот vs бот; возвращает сводную статистику.

    Если задан save_dir, каждая партия сохраняется туда отдельным JSON-логом."""
    wins = {"bot1": 0, "bot2": 0}
    aborted = 0
    moves_total = 0
    for i in range(games):
        res = play_bot_vs_bot(bot1_type, bot2_type, seed + 10 * i)
        if save_dir is not None:
            save_game_auto(res, save_dir)
        if res["winner"] is None:
            aborted += 1
            continue
        wins[res["winner"]] += 1
        moves_total += res["moves"]
    finished = games - aborted
    return {
        "games": games,
        "wins": wins,
        "aborted": aborted,
        "avg_moves": moves_total / finished if finished else 0.0,
    }
