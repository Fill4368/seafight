import battleship_core as bc


def test_seed_determinism():
    b1 = bc.Board(42)
    b1.random_fleet()

    b2 = bc.Board(42)
    b2.random_fleet()

    for y in range(10):
        for x in range(10):
            assert b1.cell(x, y) == b2.cell(x, y)


def test_bot_and_types():
    board = bc.Board(10)
    board.random_fleet()
    bot = bc.Bot(board)

    bot.on_result(0, 0, bc.ShotResult.Miss)

    move = bot.move()
    assert isinstance(move, tuple)
    assert len(move) == 2
    assert isinstance(move[0], int) and isinstance(move[1], int)

    res = board.shoot(move[0], move[1])
    assert type(res) is bc.ShotResult


def test_gamestate_empty_and_20_moves():
    gs = bc.GameState()
    assert gs.accuracy(0) == 0.0
    assert gs.is_finished() is False

    b_player = bc.Board(1)
    b_player.random_fleet()

    b_bot = bc.Board(2)
    b_bot.random_fleet()

    ai_for_player = bc.Bot(b_bot)
    ai_for_bot = bc.Bot(b_player)

    for step in range(20):
        if not b_bot.all_sunk():
            px, py = ai_for_player.move()
            p_res = b_bot.shoot(px, py)
            ai_for_player.on_result(px, py, p_res)
            gs.record(0, px, py, p_res)

        if not b_player.all_sunk():
            bx, by = ai_for_bot.move()
            b_res = b_player.shoot(bx, by)
            ai_for_bot.on_result(bx, by, b_res)
            gs.record(1, bx, by, b_res)

        if b_bot.all_sunk() or b_player.all_sunk():
            gs.set_finished(True)
            break

    assert gs.moves_count() > 0
    assert 0.0 <= gs.accuracy(0) <= 1.0
