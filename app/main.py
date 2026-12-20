"""Точка входа: меню игры в консоли."""
import os
import sys

# battleship_core (.so/.pyd) лежит в корне проекта, на уровень выше app/
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from game_log import LOGS_DIR, GameLogError, save_game_auto, summary
from game_loop import play_bot_vs_bot, play_human_vs_bot, run_bot_series

DEFAULT_GAMES = 100


def menu() -> int:
    """Показывает меню и возвращает выбранный пункт: 0, 1 или 2 (повтор при ошибке)."""
    while True:
        print("\n1 — человек против бота")
        print("2 — бот против бота (сравнение стратегий)")
        print("3 — сводка по сохранённым партиям")
        print("0 — выход")
        choice = input("Выбор: ").strip()
        if choice in ("0", "1", "2", "3"):
            return int(choice)
        print("Некорректный ввод, попробуйте ещё раз")


def ask_games() -> int:
    """Число партий для режима «бот против бота» (Enter — 100)."""
    while True:
        raw = input(f"Сколько партий? (Enter = {DEFAULT_GAMES}): ").strip()
        if not raw:
            return DEFAULT_GAMES
        if raw.isdigit() and 1 <= int(raw) <= 100_000:
            return int(raw)
        print("Некорректный ввод, попробуйте ещё раз")


def save_log(result: dict) -> None:
    """Сохраняет партию в logs/; ошибка записи не должна ронять игру."""
    try:
        print(f"Партия сохранена: {save_game_auto(result, LOGS_DIR)}")
    except (OSError, GameLogError) as e:
        print(f"Не удалось сохранить партию: {e}")


def run_human_vs_bot() -> None:
    result = play_human_vs_bot()
    save_log(result)
    if result["winner"] == "human":
        print("\nВы победили!")
    elif result["winner"] == "bot":
        print("\nБот победил. Повезёт в следующий раз!")
    else:
        print("\nПартия прервана из-за сбоя бота.")
    print(f"Всего выстрелов: {result['moves']}. "
          f"Меткость: вы {result['accuracy']['human']:.0%}, бот {result['accuracy']['bot']:.0%}")


def run_bot_vs_bot() -> None:
    games = ask_games()
    if games == 1:
        res = play_bot_vs_bot("hunt", "heat", render=True)
        save_log(res)
        print(f"\nПобедитель: {res['winner']}, выстрелов: {res['moves']}")
        return
    run_bot_series("hunt", "heat", games, save_dir=LOGS_DIR)
    print(f"\nСыграно {games} партий (hunt ходит первым), логи в {LOGS_DIR}\n")
    print(summary(LOGS_DIR))


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):  # символы □ ■ в консоли Windows
        sys.stdout.reconfigure(encoding="utf-8")
    try:
        while True:
            choice = menu()
            if choice == 0:
                return 0
            if choice == 1:
                run_human_vs_bot()
            elif choice == 2:
                run_bot_vs_bot()
            else:
                print("\n" + summary(LOGS_DIR))
    except (KeyboardInterrupt, EOFError):
        print("\nИгра прервана. До встречи!")
        return 0


if __name__ == "__main__":
    sys.exit(main())
