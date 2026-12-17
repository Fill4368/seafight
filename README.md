Архитектура: три слоя
  
  Слой 3. ПРЕЗЕНТАЦИЯ (Python)                        
  main.py, ui.py, game_loop.py                        
  Отрисовка полей, ввод игрока, меню, вывод статистики 

  Слой 2. МОСТ (pybind11)                             
  bindings.cpp → модуль battleship_core               
  Экспорт классов и типов: Board, ShotResult, Coord   

  Слой 1. ЯДРО (C++)                                  
  board.cpp, ship.cpp, bot.cpp, state.cpp             
  Правила, состояние партии, ИИ                       
