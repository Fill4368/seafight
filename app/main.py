"""Точка входа: меню игры в консоли."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from game_loop import play_bot_vs_bot, play_human_vs_bot, run_bot_series

DEFAULT_GAMES = 100


def menu() -> int:
    """Показывает меню и возвращает выбранный пункт: 0, 1 или 2 (повтор при ошибке)."""
    while True:
        print("\n1 — человек против бота")
        print("2 — бот против бота (сравнение стратегий)")
        print("0 — выход")
        choice = input("Выбор: ").strip()
        if choice in ("0", "1", "2"):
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


def run_human_vs_bot() -> None:
    result = play_human_vs_bot()
    if result["winner"] == "human":
        print("\nВы победили!")
    elif result["winner"] == "bot":
        print("\nБот победил. Повезёт в следующий раз!")
    else:
        print("\nПартия прервана из-за сбоя бота.")
    print(f"Всего выстрелов: {result['moves']}. "
          f"Меткость: вы {result['accuracy'][0]:.0%}, бот {result['accuracy'][1]:.0%}")


def run_bot_vs_bot() -> None:
    games = ask_games()
    if games == 1:
        res = play_bot_vs_bot("hunt", "heat", render=True)
        print(f"\nПобедитель: {res['winner']}, выстрелов: {res['moves']}")
        return
    stats = run_bot_series("hunt", "heat", games)
    done = games - stats["aborted"]
    print(f"\nСыграно партий: {done} из {games}")
    for key, label in (("bot1", "hunt (ходит первым)"), ("bot2", "heat")):
        wins = stats["wins"][key]
        share = wins / done if done else 0
        print(f"  {label}: {wins} побед ({share:.0%})")
    print(f"Среднее число выстрелов за партию: {stats['avg_moves']:.1f}")
    if stats["aborted"]:
        print(f"Прервано из-за сбоя бота: {stats['aborted']}")


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    try:
        while True:
            choice = menu()
            if choice == 0:
                return 0
            if choice == 1:
                run_human_vs_bot()
            else:
                run_bot_vs_bot()
    except (KeyboardInterrupt, EOFError):
        print("\nИгра прервана. До встречи!")
        return 0


if __name__ == "__main__":
    sys.exit(main())
