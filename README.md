# raylibnvl

Небольшой движок визуальных новелл на C + raylib с JSON‑сценами и Lua‑скриптингом.

## Возможности
- JSON сцены (`assets/scenes/int.json`)
- диалог + выборы
- Lua‑скриптинг (условия, флаги, переходы)
- мини‑игры на Lua
- топ‑даун режим с картами и триггерами
- сохранения по слотам

## Быстрый старт

```bash
cmake -B build
cmake --build build
./build/my_raylib_app
```

Ассеты должны лежать в `assets/` рядом с бинарником (или укажите `RAYLIBNVL_ASSETS=/path/to/assets`).

## Структура ассетов
```
assets/
  scenes/
  scripts/
  images/
  music/
  fonts/
  maps/
  saves/
```

## Документация
- `DOCS_NOVEL_RU.md` — создание новелл
- `DOCS_ENGINE_RU.md` — внутренняя архитектура
- `DOCS_BUILD_RU.md` — сборка/статика

## Сборка (production)
```bash
cmake -B build -DPRODUCTION_BUILD=ON -DCOPY_ASSETS=ON
cmake --build build
```

## Лицензия
TBD
