# Документация по созданию новелл (RU)

Этот документ описывает, как создавать контент для движка: сцены, выборы, скрипты, мини‑игры и карты.

## 1. Быстрый старт

1) Структура ассетов (рекомендуемая):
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

2) Запуск из `build/`:
- ассеты должны лежать в `build/assets/`.
- движок автоматически ищет `assets/`, `../assets`, `build/assets`.
- можно задать путь через переменную окружения `RAYLIBNVL_ASSETS`.

3) Минимальная сцена:
```json
{
  "heroName": "Алекс",
  "dialog": ["Привет", "Это тест"],
  "choices": [
    {"text": "Дальше", "next": 1}
  ]
}
```
Сохраните в `assets/scenes/0.json` (или `build/assets/scenes/0.json` при запуске из build).

## 2. Формат сцен (JSON)

### Обязательные поля
- `heroName` — имя говорящего (строка)
- `dialog` — текст (строка или массив строк)

### Необязательные поля
- `image` — путь к фону (строка, напр. `assets/images/1.png`)
- `music` — путь к музыке (строка, напр. `assets/music/0.ogg`)
- `script` — скрипт, выполняется при входе в сцену (строка)
- `choices` — массив вариантов выбора

### choices
Каждый choice может быть:
- переходом на сцену: `{"text":"...","next": 3}`
- скриптом: `{"text":"...","script":"assets/scripts/foo.lua"}`
- или оба сразу: скрипт выполняется, затем переход (если скрипт не вызвал `engine.goto_scene`).

Пример:
```json
"choices": [
  {"text": "Пойти дальше", "next": 2},
  {"text": "Сделать что-то", "script": "assets/scripts/do.lua"}
]
```

## 3. Автоподхват ресурсов

Если `image/music/script` в сцене не указаны, движок пробует:
- `assets/images/{sceneId}.png`
- `assets/music/{sceneId}.ogg`
- `assets/scripts/{sceneId}.lua`

Это удобно для конвейерной генерации.

## 4. Управление

- `Space / Enter` — продолжить текст
- `Up / Down` — выбор варианта
- `Enter` — подтвердить выбор
- `A` — авто‑режим (пролистывает текст, но останавливается на выборе)
- `Esc` — меню
- `Tab` — скрыть/показать UI

## 5. Lua скриптинг

Скрипты выполняются:
- при входе в сцену (`script` поля сцены)
- при выборе (`script` в choice)

### Основные функции
- `engine.set_flag(key, value)` — установить флаг (число)
- `engine.get_flag(key)` — получить флаг
- `engine.goto_scene(id)` — перейти на сцену
- `engine.set_hero(name)` — сменить имя
- `engine.set_dialog(text)` — заменить текущий диалог на одну строку
- `engine.set_background(path)` — сменить фон
- `engine.set_music(path)` — сменить музыку
- `engine.clear_choices()` — очистить варианты
- `engine.add_choice(text, nextId, scriptPath)` — добавить вариант
- `engine.log(msg)` — лог

### Пример ветвления
```lua
local karma = engine.get_flag("karma") or 0
engine.clear_choices()
if karma >= 3 then
  engine.add_choice("Хорошая концовка", 10, nil)
else
  engine.add_choice("Плохая концовка", 11, nil)
end
```

## 6. Мини‑игры на Lua

Движок поддерживает мини‑режим (отрисовка/логика управляются Lua):

- `engine.start_minigame(updateFn, drawFn)`
- `engine.stop_minigame()`
- `engine.draw_text(...)`, `engine.draw_rect(...)`
- `engine.get_mouse()`, `engine.is_mouse_pressed(btn)`
- `engine.is_key_pressed(key)`
- `engine.get_screen()`

### Пример
```lua
local x = 50
local function update(dt)
  x = x + 100 * dt
  if x > 600 then engine.stop_minigame() end
end
local function draw()
  engine.draw_rect(0,0,1280,720,0,0,0,120)
  engine.draw_text("Minigame", 40, 40, 28, 255,255,255,255)
  engine.draw_rect(x, 200, 120, 30, 255,200,0,255)
end
engine.start_minigame(update, draw)
```

## 7. Топ‑даун карты (простые 2D‑карты)

Карты — это обычный `.txt`:
- `#` — стены
- `.` — пол
- `S` — старт
- `E` — выход
- `A,B,C,...` — триггеры (NPC, события)

### Запуск карты
```lua
engine.start_topdown("assets/maps/test1.txt", 1)
```
Параметр `1` — сцена, в которую перейти при выходе по `E` (если не перехватили триггер).

### Триггеры
Можно задать обработчик:
```lua
local function on_trigger(id, x, y)
  if id == "A" then
    engine.stop_topdown()
    engine.goto_scene(4) -- NPC
    return true
  elseif id == "E" then
    engine.stop_topdown()
    engine.goto_scene(5) -- подтверждение выхода
    return true
  end
  return false
end
engine.topdown_set_handler(on_trigger)
engine.start_topdown("assets/maps/test1.txt", 1)
```

## 8. Сохранения

Слоты находятся в `assets/saves/slotX.json`.
Сохраняется:
- id сцены
- позиция диалога
- выбранный вариант
- настройки
- флаги

## 9. Типичные проблемы

**Выборы не появляются**
- убедитесь, что `choices` есть в json
- выборы появляются только после последней строки диалога

**Шрифты показывают ???**
- в `assets/fonts` должен быть шрифт с кириллицей

**Ресурсы не находятся**
- запускаете из `build` → ассеты должны быть в `build/assets`
- можно принудительно указать путь: `RAYLIBNVL_ASSETS=/путь/к/assets`

## 11. Деплой/продакшн

### Опции CMake
- `-DPRODUCTION_BUILD=ON` — уменьшает лог‑спам (LOG_WARNING и выше)
- `-DSTATIC_LINKING=ON` — пытается линковать статически (нужны `.a` библиотеки)
- `-DCOPY_ASSETS=ON` — копирует папку `assets/` рядом с бинарником после сборки

Пример:
```
cmake -B build -DPRODUCTION_BUILD=ON -DCOPY_ASSETS=ON
cmake --build build
```

## 10. Рекомендации для конвейера

- Нумеровать сцены по порядку: `0.json`, `1.json`, ...
- Хранить фон/музыку с тем же номером для авто‑подхвата
- Скрипты складывать отдельно, а в сцене указывать путь
- Использовать флаги для глобального состояния
