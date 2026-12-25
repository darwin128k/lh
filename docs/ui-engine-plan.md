# План UI-движка под lh (до web player)

Статус: рабочий план. Harness `lh_test_ui_slice` перенесён из архива и зелёный;
UI-движок не начат. Текущий этап — 0 (решения/harness).
Дата: 2026-12-13; обновление 2026-12-14.
Связано: `docs/plan.md`, `docs/design/drawing.md`, `docs/cleanup.md`, `AGENTS.md`,
`CMakePresets.json`.

Цель: получить кирпичный, быстрый, адаптивный и гибкий UI-движок под lh
(в обсуждении — `gl`), который собирается и работает в объявленной матрице
платформ, а web player — отдельный пример после стабилизации ядра и транспорта.
Web сознательно отложен.

## 1. Что уже есть и чего не хватает

Есть:

- `lh/core/draw`: `canvas` (display list в чанки), `machine` (играть на backend),
  `target` (растеризатор в память), converter/pieces/occlusion. Сейчас команды
  только `fill_rect`, `translate`, `clip`, `unclip`. Полупрозрачный `fill_rect`
  уже смешивается в memory target (`lh_draw_span_blend`, source-over, straight
  alpha) — отдельная команда blend срезу не нужна; пиксельного blit нет.
- `lh/core/input`, `lh/core/math`, `lh/core/memory` — кирпичи для ввода, математики
  и памяти. `lh/core/font` и `lh/core/pixel` в 0.5.0 отсутствуют: их удалил
  коммит `93ebe605` (363 файла, +171/−48 112 строк). Пиксель/бленд нужны для
  первого среза; шрифт/текст — позже.
- `lh/rail` — абстрактный runtime/задачи/потоки; для рендера не обязателен.
- CMake-пресеты: `host`, `m68k-qemu`, `cortex-m0/m4`. `emcc` в PATH нет.
- `LH_LIBRARY_OPTION_WEB` — HTTP/WebSocket host (`lh/os/web`), а не wasm для
  браузера. Это разные вещи.
- Mega Drive удалён из lh 2026-12-14 (решение владельца): пресет `megadrive`,
  `LH_PLATFORM`, toolchain `m68k-elf`, стартовый код картриджа, backend
  `src/lh/os/system/megadrive/`, `lh_test_megadrive` и стенды `bench/megadrive/`.
  68000/big-endian по-прежнему проверяется через `m68k-qemu`. Консольной цели
  у движка сейчас нет.
- Harness `lh_test_ui_slice` (перенесён из архива `lh-0.5.0-working.tar.gz`):
  один экран из rect/alpha/clip/translate, детерминизм, damage-only перерисовка,
  alpha над прозрачным таргетом; 4 теста, реальный memory target, без новых
  core API. Он зелёный на GCC 15/SysGCC.

Не хватает:

- UI-слоя: сцена, компоненты, лейаут, ввод, композиция.
- Команд draw для бленда/alpha и пиксельного blit для первого среза; текст/
  шрифт — позже. `lh/core/pixel` нужен сейчас, `lh/core/font` — будущая
  поддержка; оба в 0.5.0 отсутствуют.
- Явного frame-контракта: кто владеет state/layout/commands/damage/backend.
- Конкретной ABI компонентов и правил для своих компонентов.
- Адаптивного лейаута: не «resize», а измерение, ограничения, перенос, скролл,
  масштаб/orientation/safe area и инкрементальность.
- Политики памяти/аллокаций под встраиваемые профили.
- Транспортного контракта, который не знает UI-команд; REST определяет приложение.
- Решения, что такое «веб»: wasm/Emscripten, HTTP/WebSocket host или оба.

### 1.1. Что удалено и что с этим делать

На `0.5.0` (`37f5134`) коммит `93ebe605` (2026-12-03) удалил 363 файла
(+171/−48 112 строк): 132+ файла `include/lh/ui/`, `include/lh/core/font/*`,
`include/lh/core/pixel/*`, шрифт и связанные тесты/примеры. Сообщение говорит
только об удалении тестов, но по статистике снята и реализация. Это фиксируем,
а не оставляем «код не начат» без пояснений.

- Stage 1 без шрифта: пиксельный слой нужен сейчас, шрифт/текст — позже.
  Пиксель реализуем/восстанавливаем минимум для software/fake; font не в срезе.
- Старый UI (entity/component/layout/scroll/canvas backends) — референс и замеры,
  а не код для переноса; не форкать ядро под старую UI-модель.
- Решение по font (восстановить из git или писать заново) отложено, пока оно не
  понадобится. Пока font нет, срез не закрывается текстом.

### 1.2. Frame-контракт (черновик для Stage 0)

Один владелец на слой и проверяемый порядок; черновик, не финальный ABI.

| Слой | Владелец | Что делает в кадре |
|---|---|---|
| state/scene | приложение/движок UI | держит entities/components, помечает dirty |
| layout | движок UI | пересчитывает dirty-поддерево, публикует rect/metrics |
| commands | command buffer (host) | принимает emitted-команды, сцену не владеет |
| backend | backend/context | рисует буфер, UI-состояние не читает |
| transport | приложение | переносит непрозрачные сообщения, UI не знает |

Порядок: `begin_frame` -> input/hit/capture/focus -> layout dirty -> emit
команд (при переполнении стоп/разбить по политике, без тихой обрезки) -> convert
-> `end_frame`/`present`. Инварианты: backend не хранит UI-state; command buffer не
владеет сценой; один владелец dirty; resize до layout/present; ошибки backend —
отказ кадра, не частичная отрисовка. Осталось решить: double buffering, ёмкость/
рост command buffer, поведение при overflow, порядок resize/input/present,
атомарность present.

### 1.3. Бюджеты и политика аллокаций (черновик)

Числа целей — решение владельца; столбец «срез» — замер текущего harness
(2026-12-14), а не бюджет. План не закрывается без целей.

| Показатель | Срез (замер) | 10 кнопок (бенч) | 100 кнопок (бенч) | Full | MCU | Как мерить |
|---|---|---|---|---|---|---|
| RAM static/heap | target 320×240 = 300 KB | target 320×240 | target 320×240 | ? | ? | linker map + runtime high-water |
| Stack high-water | не мерено | не мерено | не мерено | ? | ? | canary/замер стека |
| Flash/RO | не мерено | не мерено | не мерено | ? | ? | map/size |
| Display list/кадр | 214 B (18 команд) | 279 B (19 команд) | 1 449 B (109 команд) | ? | ? | `BM_ui_frame_display_list_bytes` |
| Draw calls/кадр | 14 полный, 4 damage | 19 полный | 109 полный | ? | ? | `BM_ui_frame_backend_calls` |
| Alloc count (play) | 0 | 0 | 0 | ? | ? | `BM_ui_frame_play_allocations` |
| Alloc count (record) | 6 (рост с 1, ×2) | 6 (`malloc`) / 0 (`arena`) | 8 (`malloc`) / 0 (`arena`) | ? | 0 (`arena`) | `BM_ui_frame_record_allocations` |
| Record time (canvas) | — | 467 ns (`malloc`) / 697 ns (`arena`, 400 B) | 1.9 µs (`malloc`) / 2.98 µs (`arena`, 1.6 KB) | ? | ? | `BM_ui_frame_record` / `_arena` |
| Machine play time | — | 230 ns | 1.15 µs | ? | ? | `BM_ui_frame_play_machine` |
| Target play (320×240) | 33 µs | 19.8 µs | 23.8 µs | ? | ? | `BM_ui_frame_play_target` |
| Target play (1280×720) | 0.5–1.4 ms | 305 µs (0.3 ms) | 272 µs (0.27 ms) | 16.7 ms (60 fps) | ? | `BM_ui_frame_play_target` |
| Target blit (320×240 / 1280×720) | — | 7.1 / 7.4 µs | 73.3 / 71.6 µs | ? | ? | `BM_ui_frame_blit_target` |
| Target label (10 / 50 глифов 8×12) | — | 4.1 µs (10) | 20.1 µs (50) | ? | ? | `BM_ui_frame_label_target` |
| Target list (5 / 100 строк с текстом, 320×240) | — | 29.0 µs (5) | 61.0 µs (100) | ? | ? | `BM_ui_frame_list_target` |
| Target round (`r=8`, 320×240 / 1280×720) | — | 18.4 / 223 µs | 23.0 / 247 µs | ? | ? | `BM_ui_frame_round_target` |
| Target border (`2 px`, 320×240 / 1280×720) | — | 8.5 / 25.9 µs | 16.8 / 45.6 µs | ? | ? | `BM_ui_frame_border_target` |
| `lh_ui_frame` end-to-end (320×240, 235 B, 0 malloc) | — | 17.6 µs | — | ? | ? | `BM_ui_frame_coordinator_target` |
| Hit-test (за событие) | — | 16 ns | 161 ns | ? | ? | `BM_ui_frame_hit_test` |
| Command buffer capacity | растёт (`lh_array`) | 279 B | 1.45 KB | ? | ? | размер/рост |


Вывод замера: на host срез укладывается в 60 fps с запасом ×12–30 на полном
кадре 1280×720 (разброс — частота ноутбука). Play не аллоцирует; record
аллоцирует из-за роста списка с ёмкости 1 — для MCU нужен список
на фиксированном буфере (решение Stage 1, не сейчас).

Политика: «нет malloc в hot path» — правило профиля, не абсолют; явно определить
аллокатор/arena/пулы, что считается аллокацией и fragmentation; hot path — emit/
paint/layout/input, аллокации предсказуемы или отсутствуют; command buffer —
фиксированная ёмкость или рост, при переполнении стоп/разбить, метрика capacity/
peak. Бюджет — не только максимум, но и поведение при превышении: сначала
упрощаем профиль/функцию/набор компонентов, не меняем модель без решения/замера.

### 1.4. Первый срез на 8 часов (черновик)

Host/software, один экран, пиксель/бленд/blit, без текста/шрифта: панель, 3
кнопки (hover/press/click), список из 5 строк с выбором; ввод мышь+клавиши
выбора/активации. Цель замера: 1280×720 @60 fps на host. Режим: immediate-команды для отрисовки + минимальный retained state для
ввода/выделения; полный ABI/layout/portability/web — позже; гибрид — по
измерению. Не делаем за 8 часов: полный ABI, layout engine, шрифт, web/transport,
runtime Cortex (только сборка/пресеты, если успеет). Ориентир: 0:45
charter/harness; 2 ч pixel core (blend/alpha/blit, software/fake, golden); 2.5 ч
один экран/ввод; 1 ч метрики/5 прогонов; 1 ч фиксы/edge cases; 0.5 ч отчёт/следующий
гейт. Если срез требует больше слоёв/API, чем старый `gl`, — упрощаем срез.

## 2. Что в схеме не так и что нужно довести

| Момент | В чём риск | Что довести |
|---|---|---|
| Схема обсуждалась раньше кода | Легко уйти в абстракцию без проверяемого среза | Сначала решения + минимальный вертикальный срез; не строить все виджеты сразу |
| `core/draw` умеет только `fill_rect` | UI может предполагать текст/картинку/бленд, которых нет | Stage 1: явный набор примитивов, расширение canvas/machine/backend, тесты/golden, 68000/big-endian |
| «ID + компоненты» — это про память, не про API | Нет контракта компонента: что делает, когда живёт, как рисуется/обрабатывает ввод | Stage 2: ABI (measure/arrange/paint/input/lifecycle), 2–3 компонента, свой компонент без правки core |
| Адаптивный лейаут = «box + constraints» | Не хватает content-based sizing, min/max/aspect/fill, переноса, скролла, масштаба, инкрементальности | Stage 3: семантика размера/измерения/переполнения, матрица экранов, dirty/incremental, без CSS |
| Retained + immediate — не контракт | Не ясно, кто владеет state/layout/commands, когда пересобирается список, как backend не захватывает состояние | Stage 2–3: frame lifecycle и инварианты; golden/metrics; один владелец на каждый слой |
| Backend-абстракция может быть слишком тонкой или толстой | `fill_rect/text/image` не обязательно подходит под map/tile, GDI, Canvas2D | Stage 1: software/fake; Stage 4: target-бэкенды; capability matrix и профили, не один универсальный бэкенд |
| «Arena/pools, без malloc» звучит абстрактно | Нужны worst-case, ёмкость command buffer, рост пулов, фрагментация, сброс/reset | Stage 0–1: бюджет и политика аллокаций; замеры heap/stack/alloc count; правила per-profile |
| Транспорт/REST пока обсуждается слишком общо | Generic transport без схемы/версий/ошибок/backpressure/безопасности негодится | Stage 5 (после ядра): generic transport, app-defined endpoints, fake non-UI transport, versioning/errors/timeouts |
| «Веб» не определён | Можно потратить этап на не тот инструментарий (wasm vs HTTP host) | Отдельное решение; пока блокировать не должны этапы ядра; «везде» — матрица с явным web-статусом |
| Скоуп полегче перерастёт в CSS/effects/3D | Ядро раздувается до веб-движка | Non-goals: CSS, flex/grid/3D/тени/blur — позже/отдельные кирпичи; сначала текст/списки/кнопки/скролл |
| «Работает везде» без проверки | Это утверждение, а не результат | CI-матрица, golden images, метрики, feature profiles; web — только после решения/инструментария |

Ключевое правило из прошлой ошибки: **транспорт не исполняет UI-команды и не знает
сцены**. Веб-плеер, который выполнял вшитые команды, был нарушением слоя. Транспорт
переносит непрозрачные сообщения/запросы; приложение само решает, что это за REST/WS
эндпоинты и что делать с ответом. Движок получает уже семантические события/состояние.

## 3. Модель и границы

`lh/ui` — чистая предметная модель UI над `lh/core`, а не ещё один
платформенный слой и не таблица backend-вызовов. Она владеет retained state,
layout, hit-test/focus и эмиссией команд в `lh/core/draw`. Она не владеет окном,
потоками, временем, пиксельным буфером или OS handle.

Правильная схема:

```
application / host
  ├─ rail: time, loop, threading
  ├─ input adapter: OS events → core/input semantic events
  ├─ ui: scene, state, layout, hit-test, focus
  │    └─ core/draw canvas → display list → draw backend
  └─ presentation: draw target/pixels → os/window
```

Зависимости:

- `lh/ui` включает только `lh/core` (`math`, `input`, `draw`, `memory`).
- `lh/ui` не включает `lh/os` и `lh/rail` и не содержит `ui/base` или
  `ui/backend` с платформенными callbacks.
- `lh/core/draw` уже имеет правильный backend contract (`begin`, `fill_rect`,
  `end`) и не должен получать второй UI-backend contract поверх себя.
- `lh/rail` остаётся отдельным контрактом платформенных служб: clock, lock,
  signal, thread. UI вызывает его только через приложение/frame driver, если
  приложению нужен rail.
- `lh/os/window` отвечает за окно и native presentation. Связка pixels → window
  живёт в host/application adapter, а не в UI model и не в core/draw.

Папки и роли:

- `include/lh/ui/`, `src/lh/ui/` — scene/state, layout, widgets, hit-test,
  focus и frame orchestration без OS-зависимостей;
- `lh/core/draw` — canvas/display-list/machine/backend/target, самостоятельный
  renderer brick;
- `lh/os/*` — существующие OS parts и их native backends;
- приложение или отдельный host/sample — тонкий composition root, где сходятся
  `ui`, `draw`, `input`, `rail` и `os/window`.

Первый UI API поэтому не `begin/present/end` таблица. Сначала нужны чистые
компоненты `ui`, которые принимают семантические события и получают
`lh_draw_canvas_t` для эмиссии. Pixel target и present остаются снаружи.

- Retained state + immediate commands: состояние/лейаут retained, команды emitted
  per frame/dirty; backend только рисует. Гибрид — по умолчанию, но с явным
  frame-контрактом.
- Компактные entity-ID + плоские массивы/пулы компонентов; не `lv_obj_t`-огромный
  объект; композиция вместо наследования; свой компонент — новый маленький массив/
  функции, без type-erasure в hot path. Динамика — фиксированные архетипы/пулы.
- Не CSS-движок: box + ограничения; flex/grid — отдельные кирпичи; стили данные,
  селекторы/каскад только при реальной потребности.
- Память: arena/пулы, мало объектов, нет мелких malloc в hot path; command buffer
  ring, glyph atlas, texture pools; «без malloc» — правило профиля, а не лозунг.
- Профили: Full / MCU / web (когда определим). Один core, разные
  бэкенды и бюджеты; «работает» = build + functional test + metrics.
- Web не блокирует ядро. Web player — отдельный пример/приложение, не компонент
  библиотеки; REST/эндпоинты определяет приложение/бэкенд.

### 3.1. Кто есть кто

| Сущность | Владеет | Не владеет | Зависит от |
|---|---|---|---|
| `lh/core` | универсальными кирпичами и типами | продуктом, окном, потоками | только от более мелких core-кирпичей |
| `lh/core/draw` | форматом команд, canvas, machine, target и renderer backend | сценой, виджетами, окном | `core/math`, `core/memory` |
| `lh/ui` | UI-состоянием, сценой, layout, hit-test, focus, widget behavior | пикселями, окном, временем, потоками, OS input handles | `core` включая `core/draw` и `core/input` |
| `lh/rail` | переносимым loop/task/thread API и platform-service contract | UI-state, окнами, rendering | core; backend ставится host'ом |
| `lh/os` | portable OS parts: window, input, fs, net, app runtime | продуктовой сценой и UI policy | core; native implementation снизу |
| `lh/os/system/*` | только native calls/types конкретной ОС | portable wrappers и UI policy | compiler/OS SDK и мелкие core-типы |
| application / host | product state, composition root, frame order и wiring | универсальным UI/core кодом | `ui`, `draw`, `os`, optional `rail` |
| transport (optional) | доставкой bytes/messages между процессами/машинами | UI commands, scene и rendering | `core/net`, `os/web` или application-specific adapter |

**Transport** — это только способ доставить данные: TCP/UDP, HTTP, WebSocket,
serial, IPC и т.п. Он отвечает за соединение, framing, timeout, retry,
backpressure и доставку bytes/messages. Он не отвечает за смысл сообщения.

Смысл принадлежит протоколу приложения: например, запрос `load_users` и ответ
с данными пользователей — это решение application, а не UI и не transport.
UI получает уже разобранное состояние или семантическое событие. Transport не
получает display list, не рисует и не исполняет команды UI. Для текущего UI
движка transport вообще не нужен; он появится только если приложение решит
получать данные по сети или отдавать UI наружу.

Ключевое различие: `os/app` — это runtime приложения (step, timers, windows),
а не место для product state. Конкретное приложение/host создаёт UI, принимает
семантические события, вызывает его, передаёт `lh_draw_canvas_t`, затем
соединяет результат `core/draw` с `os/window`.

Порядок одного кадра:

```text
host получает OS input
  → переводит его в core/input event
  → вызывает ui: input / layout / emit(canvas)
  → core/draw: play(display list, damage)
  → target/backend рисует
  → host/os/window показывает pixels
```

Если новая функция неясно куда относится, проверяем владельца:
- меняет UI-выбор, focus или layout — `lh/ui`;
- сериализует или проигрывает команды — `lh/core/draw`;
- ждёт, будит или запускает поток — `lh/rail`;
- вызывает Win32/POSIX/драйвер — `lh/os/system/*`;
- связывает всё для конкретного продукта — application/host.


## 4. Тестовая матрица и инструменты

| Уровень | Сборка/запуск | Что доказывает | Что не доказывает |
|---|---|---|---|
| host/fake backend | CMake `host`, `ctest`, host-тесты `lh_test_draw`, `lh_test_ui_slice`/fake renderer | Логика UI, layout, input, композиция, golden images, аллокации | Целевое железо и его тайминг |
| m68k-qemu | CMake `m68k-qemu`, статическая линковка, qemu-m68k-static | 68000/CPU/ABI/big-endian/выравнивание, переносимость core и тестов | Железо/кадр/ввод; ОС/libc могут скрыть bare-metal ограничения |
| Cortex-M0/M4 | CMake presets, target `lh`; позже минимальное приложение | Сборка/линковка под bare ARM, статическая память/выравнивание | Runtime/UI без отдельного harness |
| Web | Пока deferred: `emcc` нет, `LH_LIBRARY_OPTION_WEB` — HTTP/WebSocket host | — | Wasm/браузер пока не тестируется |

Инструменты и практика:

- Сборка: CMake/Ninja, пресеты `host`, `m68k-qemu`, `cortex-m0/m4`.
  Текущий рабочий host build может быть `build-writer`; пресеты создают свои
  `build-*` каталоги. Не смешивать разные toolchain/рантаймы (в истории были
  проблемы `MDd`/`MTd` и SysGCC/UCRT64).
- Тесты: `ctest`/GoogleTest. Для host: `ctest --preset host` или
  `ctest --test-dir build-writer`; для m68k: `ctest --preset m68k-qemu`.
- Golden: host-картинки (memory target), побайтово одинаковые на host и m68k.
  Быстрее кадр с другим рисунком — не результат.
- Метрики: время кадра, вызовы backend, байты списка, heap/alloc count,
  arena/stack high-water, ёмкость command buffer. Повторы — через
  volatile-указатель, чтобы оптимизатор их не выбросил. Пять прогонов на число.
- Формат/качество: `clang-format`, `git diff --check`, public API/доки/тесты,
  `AGENTS.md` (без `static`, CRLF/LF по `.gitattributes`, без массовых перезаписей).
  Doxygen в окружении не установлен — док-сборка не проверялась.
- Известные baseline-узлы: `lh_test_os` может оставаться red
  (`socket_poll.reports_eof_as_readiness`), `build-work` (clang) ломается на
  runtime mismatch; фиксировать baseline и не путать с новыми правками.

### Решение по 68000

- Модель не меняется: core/scene/commands/backends/profiles. 68000 — проверка
  big-endian/выравнивания/отсутствия FPU через `m68k-qemu`, а не профиль-цель.
- Консольной цели нет (Mega Drive удалён 2026-12-14). Bare-цели — Cortex-M0/M4
  (сборка `lh`); runtime на железе — когда появится плата и harness.
- Что может упрощаться под MCU: malloc/float/текстуры/эффекты, фиксированные
  пулы, command buffer/stack budgets. Что не должно меняться: ABI компонентов,
  frame-контракт, адаптивный лейаут, границы core/backends.
- Если фича не влезает в профиль — упрощаем профиль/функцию, не переписываем модель.

## 5. Этапы

Один этап = один проверяемый срез. После каждого — сборка/тесты/golden/метрики и
решение: продолжать / упростить / менять модель. Не смешивать этапы и не тянуть
web, пока не будет гейта.

### Stage 0 — Решения и тонкий harness (без UI-кода)

Цель: зафиксировать рамки, чтобы следующие этапы не утонули.

Что добавляем:

- Матрица платформ/профилей; бюджеты RAM/stack/flash/bytes/frame/draw calls/
  alloc count; feature matrix (что есть на Full/MCU/web).
- Scope/non-goals: UI vs game; текст/картинка/эффекты; dynamic/static; ввод.
- Набор примитивов draw (минимальный) и правила расширения core/draw.
- Политика памяти/аллокаций per profile; frame-контракт черновик.
- Harness: fake backend, software target, golden image, метрики, CI-скелет.
- Web: отдельное решение (wasm/host/оба); пока не влияет на этапы.
- ADR/решения в этом md (или подразделах); без большой реализации.

Инструменты/проверка:

- CMake/Ninja пресеты; `ctest` baseline; build всех доступных пресетов.
- Один минимальный screen/mock на fake backend; замеры baseline.
- Проверить известные baseline-узлы (`lh_test_os`, clang-build) и записать.

Критерии готовности:

- Решения/бюджеты/scope/non-goals записаны; matrix понятна.
- Baseline сборки/тестов зафиксирован; известные failures названы.
- Harness позволяет запустить один fake-рендер и golden; метрики собираются.
- Кода UI нет; нет фиксации архитектуры, которую нельзя проверить.

Риски/решение: если scope/бюджет не определены, Stage 0 не закрываем; не
переходить в код «на веру».

### Stage 1 — Ядро: минимальные примитивы отрисовки

Цель: сделать готовым то, что UI должен рисовать, без UI-логики.

Что добавляем:

- Расширить `lh/core/draw`/target минимально: `fill_rect` уже есть; добавить
  `blend`/alpha и, если нужно в срезе, пиксельный `blit`. `translate`/`clip`/
  `unclip` есть. Без text/font/глиф-атласа.
- Пиксельный слой: `lh/core/pixel` отсутствует, реализуем/восстанавливаем
  минимум для software/fake; font не нужен в этом срезе.
- Тесты, golden, big-endian 68000, фиксированная точка там, где нужно.
- Software backend/fake; замер bytes/frame, draw calls, аллокаций.

Инструменты/проверка:

- Host-тесты draw/backend/fill/pieces; golden image; fake backend.
- `m68k-qemu` сборка/тесты; Cortex-M0/M4 сборка `lh` (когда есть toolchain).
- Метрики: bytes/frame, draw calls, аллокации; до/после.

Критерии готовности:

- Host software рисует rect/text/alpha (и image, если в срезе), golden совпадает.
- `m68k-qemu` зелёный; Cortex-сборки проходят или помечены как непроверенные.
- Нет UI-кода; нет новых примитивов без измерения/запроса.
- Формат display list/команд версионирован/совместим; риски записи.
- Метрики в бюджете или явно обоснованный выход.

Риски: смена формата команд/чанков; 68000/big-endian; память атласа/фонта;
QEMU проверяет CPU, а не железо платы.

### Stage 2 — Сцена, компоненты, ввод (пока без адаптива)

Цель: проверить модель композиции и ввод на одном экране.

Что добавляем:

- Entity ID/маски/пулы; ABI компонента; container/box/paint/hit. `text`/font —
  вне среза; label — только пиксельный/пустой элемент или отсутствует.
- Простой лейаут (fixed/relative) для среза; record/play через canvas/machine.
- Input: hit-test, hover/pressed/click/focus; dirty-флаги; frame lifecycle.
- Приложение: панель, кнопка, список без текста; свой компонент; без CSS/скролла/
  адаптива.
- Метрики/аллокации; golden; custom-component test (без правки core).

Инструменты/проверка:

- Host/fake backend: `lh_test_ui`-подобный набор; golden; input-тесты; custom component.
- `m68k-qemu`: те же тесты big-endian; память/стек.
- Метрики: heap/alloc/stack/command buffer; время кадра; 5 прогонов.

Критерии готовности:

- Хост-приложение работает; свой компонент добавляется без core-правки.
- Input/golden зелёные; frame-контракт зафиксирован; владение слоями явно.
- `m68k-qemu`: те же golden побайтово.
- Память/стек/аллокации в бюджете; нет malloc в hot path.
- Документация/public API/тесты/CHANGELOG (если публичное добавление).

Риски: ABI слишком сложный/динамика; dirty/layout desync; memory/stack на MCU. Если ABI нестабилен — упрощаем набор компонентов, не
пишем core «на всякий случай».

### Stage 3 — Лейаут и адаптивность

Цель: сделать layout реальным, а не фиксированными координатами.

Что добавляем:

- Box + размеры/ограничения: fixed/fill/min/max/aspect/content (когда есть метрики),
  padding/border/margin, alignment; перенос текста; scroll/переполнение.
- Viewport/resize, orientation, DPI/scale, safe area; инкрементальный layout по dirty.
- Без CSS-парсера; flex/grid — отдельные кирпичи, если понадобятся.
- Приложение: список/скролл/адаптивная панель; golden/metrics.

Инструменты/проверка:

- Host matrix: 320×240, 800×600, 1024×768, портрет/ландшафт, длинный текст,
  мелкий/крупный шрифт; golden; overflow/clipping/overlap-тесты.
- `m68k-qemu`; фиксированный экран MCU-профиля (например 320×240): скролл/
  перенос/переполнение; метрики layout/frame.
- Инкрементальность: замер, что dirty-поддерево не пересчитывает всё (или честно
  зафиксировать full rebuild как версию 1).

Критерии готовности:

- Адаптив на хосте и фиксированный экран MCU на одной модели.
- Нет наложений/обрезки в матрице; scroll/перенос работают; golden.
- Layout/frame в бюджете; инкрементальность измерена или осознанно отклонена.
- Без CSS/grid/flex в ядре; flex/grid — отдельные кирпичи.

Риски: content-based sizing без метрик текста; recursive layout; инкрементальность
сложнее, чем кажется; фиксированный экран MCU не даёт resize-тестов.
Если не влезает — упрощаем до box+scroll, адаптив на хосте, MCU — фиксирован.

### Stage 4 — Портативность: MCU

Цель: доказать, что ядро/сцена/layout переносятся, а не только десктоп.

Что добавляем:

- Cortex-M0/M4: без libc/malloc в core, статические пулы/arena, stack high-water,
  таймер/ввод/вывод через host-слоты; big-endian/выравнивание/фиксed типы.
- Текст/эффекты по профилю; не тащить десктопные текстуры/float.
- Feature matrix/ограничения; минимальное UI-приложение на каждой платформе.
- CI/сборка пресетов, qemu, метрики; документация.

Инструменты/проверка:

- Cortex presets (build target `lh`; позже минимальное приложение/harness).
- `m68k-qemu`; 5 прогонов; heap/stack/command buffer; golden/functional.
- Проверка отсутствия host-only символов/зависимостей в core; выравнивание;
  бюджет RAM платы.

Критерии готовности:

- Минимальное UI-приложение на Cortex (или явно обозначенный профиль/
  ограничение); golden/функциональные тесты.
- Документированные ограничения и feature matrix; нет host-only символов в core.
- Метрики в бюджете; 5/5 прогонов там, где применимо.
- Если платформа не готова — она в матрице как deferred/limited, а не «везде».

Риски: M0 и M4 — разные бюджеты; текст/картинки не влезают; стек/heap;
QEMU не заменяет железо. Упрощаем профиль/функцию, не модель.

### Stage 5 — Транспорт/REST (web остаётся позже)

Цель: закрыть границу, чтобы приложение само определяло протокол.

Что добавляем:

- Generic transport: bytes/messages, request/response/stream, таймауты, backpressure,
  версия схемы, ошибки; без UI-команд.
- App-defined REST/WS; sample app с mock/фейковым транспортом; тесты с не-UI
  протоколом; запрет зависимости transport -> scene/renderer.
- Если web-хост (HTTP/WebSocket) — как транспорт, не как UI; если wasm — отдельный
  инструментальный этап; web player пока не делаем.
- Документация границы; возможные точки расширения/урезания эндпоинтов у приложения.

Инструменты/проверка:

- Fake transport и не-UI протокол; unit/integration tests; dependency check
  (transport не включает scene/renderer).
- Sample app на host; если web-хост — отдельный пресет/запуск; без `emcc`/wasm.
- Метрики/стабильность; golden не нужен для чистого транспорта, но нужны
  тесты ошибок/таймаутов/backpressure.

Критерии готовности:

- Приложение работает с app-defined транспортом; transport тестируется на
  не-UI протоколе; UI-команд в транспорте нет.
- Версия/ошибки/таймауты/backpressure определены; безопасность — ответственность
  приложения/бэкенда, но граница описана.
- Web player не зависит от транспорта как библиотечного компонента.

Риски: попытка сделать «веб-движок»/CSS; эндпоинты/схема в ядре; безопасность.
Не делаем REST-маршруты в ядре; только generic контракт и пример приложения.

### Stage 6 — Web player отдельным приложением (после гейта)

Только после стабильного API, Stage 4/5 и решения по вебу. Web player — пример/
приложение сверху, оно может добавлять/убирать REST-эндпоинты, но не менять ядро
и не вшивать UI-команды в транспорт. Если пример не нужен/не работает — ядро
остаётся. `emcc`/wasm — отдельный инструментальный этап; HTTP/WebSocket host —
отдельный транспорт, не UI.

Критерии перехода к Stage 6:

- API/поведение стабильны, Stage 4/5 зелёные, web-решение принято.
- Есть app-defined REST/WS и sample; транспорт не знает UI.
- Web player можно добавить/убрать без правки core; эндпоинты определяет
  приложение/бэкенд.

## 6. Definition of done для всего пути

- Собирается и работает в объявленной матрице профилей; web — после явного решения,
  иначе в матрице помечен как deferred.
- Golden images и функциональные тесты: композиция, input, adaptive layout, custom
  component; второй backend/fake backend доказывает независимость.
- Метрики в бюджетах: RAM/stack/flash, bytes/frame, draw calls, alloc count; нет
  malloc в hot path; фрагментация контролируется моделью памяти.
- Транспорт не знает UI; REST определяет приложение; web player — отдельный пример.
- Документация/public API/tests/CHANGELOG/cleanup; отдельные коммиты (без коммитов
  без просьбы); CRLF/LF по `.gitattributes`; без массовых перезаписей.
- Известные ограничения/эмуляторные расхождения/открытые вопросы записаны.

## 7. Правила развития и порядок работы

- Идём этапами, не «всё сразу». Каждый этап: план -> минимальный срез -> сборка/
  тесты/golden/метрики -> решение -> обновление этого файла.
- Вертикальный срез: сначала один экран/одна фича end-to-end, потом ширина.
- API/доки/тесты для публичного добавления; без `static`; public API лучше, чем
  меньше; но не создавать API ради API.
- Замер до/после; новый примитив/схема — только если это просит измерение или
  явная потребность; оптимизация не перед срезом.
- Не начинаем web player до Stage 5/гейта; не делаем CSS/effects/3D в ранних
  этапах; не тащим UI-команды в транспорт.
- Коммиты — только по просьбе; рабочее дерево/временные файлы — отдельно.
- Соблюдаем `AGENTS.md`: кирпичи, public API/доки/тесты, без `static`, CRLF/LF,
  без массовых перезаписей; `python tools/check-layout.py` — 0 places, если применимо.
- Если бюджет/scope не выполняется: сначала упрощаем профиль/функцию/набор
  компонентов; переписываем модель только по решению и с замером.

## 8. Открытые вопросы (нужно решить до/по ходу этапов)

1. Веб: wasm/Emscripten, HTTP/WebSocket host или оба? Кто отвечает за tooling/CI?
2. Матрица: MCU какие именно (Cortex-M0/M4, память/тактовая)? Нужна ли
   консольная цель вообще (Mega Drive удалён 2026-12-14)?
3. Бюджеты: RAM/stack/flash, frame/line, целевые машины; какие метрики критичны.
4. Scope: текст/картинка/бленд в первом срезе? эффекты/тени/blur — когда?
5. Layout: нужен ли grid/flex сразу или только box + scroll? content-based sizing?
6. Компоненты: фиксированный набор/архетипы или runtime-динамика? Какой ABI для
   сторонних компонентов?
7. Память: arena/reset per frame или пулы для долгоживущего UI? Что важнее —
   фрагментация или предсказуемость?
8. Транспорт: REST/WS/stream; кто владеет схемой/версионированием; безопасность.
9. Тесты: что считаем golden/порогом; чем гонять runtime на MCU (QEMU-машина,
   плата, скриптовый раннер).
10. Ввод: какой набор (mouse/touch/keyboard/controller) и как инжектировать в
    хост/эмулятор/железо.

## 10. Грабли прошлого и контрольные точки

Что могло бы повториться и где план это держит/чего не хватает:

| Грабли прошлого | Статус в плане | Что добавить/проверять |
|---|---|---|
| Web player исполнял вшитые команды; транспорт знал UI | Stage 5/6 и правило «транспорт без UI» | Правило и dependency-тест — с Stage 0, не только Stage 5: transport не включает scene/renderer; web-специфика не в core/UI; web player отдельный |
| Попытка перенести NES/SEGA-движок в lh как есть | Есть профили/бэкенды, но нет явного правила | Старые stands — референс/замеры, а не код для переноса; платформенное — в backend/profile; core не делается NES/Genesis-специфичным; не форкать ядро под платформу |
| Mini CSS / копия LVGL / разрыв scope | Non-goals CSS/flex/grid/3D/тени/blur | Приёмка: нет CSS-синтаксиса/селекторов/каскада в ядре; box+scroll первыми; flex/grid — отдельный кирпич; если нужен новый layout-кирпич — сначала потребность и измерение, не «на всякий случай» |
| Огромный `lv_obj_t` / фрагментация памяти | Entity-ID/компоненты/пулы, но без чисел | Stage 0: бюджеты и политика arena/пулов; Stage 1: worst-case/командный буфер/stack/fragmentation; per-profile «без malloc», не абсолют для всех; замеры, а не обещания |
| Повторные старты/абстракция вместо среза | Этапы/вертикальный срез | Правило остановки: новый этап только после прохождения предыдущего; не переписывать ядро/UI «на новый дизайн» без замеров/решения; старый код — референс; один экран end-to-end |
| «Быстрее» без базовой линии | Метрики/5 прогонов/замеры | Performance gate: та же картинка/golden, базовая линия, 5 прогонов, целевая машина; один прогон/эмулятор без проверки — не доказательство; оптимизация не до среза |
| `core/draw` только `fill_rect`; смена формата команд | Stage 1; риск формата/совместимости | Нет UI, который предполагает text/image/blend, пока примитива/фейкового stub нет; версия/совместимость display list; golden/readback; 68000/big-endian |
| «Без malloc» как лозунг; API-рост (12 кирпичей vs 4) | Политика per profile, но нет API-бюджета | Stage 0: API-обзор/бюджет публичных кирпичей; не одна функция/кирпич на операцию без необходимости; public API/доки/тесты; зафиксировать, что делает публичной |
| Doxygen не установлен; известные `lh_test_os`/clang-build сбои | Baseline упомянут | Не считать док-сборку зелёной без прогона; baseline/failures фиксировать; не путать с новыми регрессиями |
| QEMU/железо путают | Тестовая матрица и решения | Матрица помечает hardware deferred; «везде» только после матрицы; QEMU — не железо платы; hardware acceptance — future |

Правила остановки/упрощения:

- Нет бюджетов/scope/API-решения — не открываем Stage 1.
- Нет примитива/контракта — не пишем UI поверх фантазии; сначала stub/тест или сокращаем срез.
- Нет golden/базовой линии/целевого замера — не заявляем «быстрее/работает везде».
- Нужен CSS/flex/grid/эффект — сначала отдельная потребность и кирпич, не расширение ядра.
- Транспорт/веб начинает знать UI или ядро — стоп, это дефект слоя, а не фича.
- Бюджет памяти/стека/кадра не выполняется — упрощаем профиль/функцию/набор компонентов; модель меняем только по решению и с замером.

## 11. Что перенесено из архива `lh-0.5.0-working.tar.gz`

Архив: 23 МБ, 3152 записи, только исходники; без `.git`, build-каталогов и
истории коммитов. Источник — рабочее дерево/снапшот, не релиз; сравнивал с текущим
репозиторием построчно.

Перенос:

- `test/src/lh/ui/slice.cpp` — host slice harness: rect/alpha/clip/translate,
  детерминизм, damage-only, alpha над прозрачным target; 4 теста; без новых
  core API, без текста/компонентов/ввода.
- `test/CMakeLists.txt` — цель `lh_test_ui_slice`.
- `test/src/lh/core/math/mat4.cpp` / `view.cpp` — тестовые правки под 68k/x87
  extended precision: `<float.h>`; тесты переименованы в
  `..._matches_the_textbook_matrix` / `..._are_the_hand_written_sums`, а
  сравнение — `EXPECT_NEAR` с относительным допуском `1e-5f * (1 + |want|)`.
  Bit-for-bit на 68k невозможен из-за extended precision; поведение core не
  меняется.
- `docs/ui-engine-plan.md` — из архива взяты факты/черновики: commit `93ebe605`
  удалил font/pixel/старый UI, frame-контракт, бюджеты/политика аллокаций,
  первый срез на 8 часов, тестовая лестница; текущий план дополнен ими.

Проверка:

- `lh_test_ui_slice` собирается и проходит: 1/1, 0.02–0.29 s на GCC 15/SysGCC.
  Clang-сборка упирается в `MDd` vs `MTd` gtest, не в код; для clang нужен
  совпадающий runtime/static-флаги.
- Текущий `build-writer`: с `PATH=/c/SysGCC/mingw64/bin:$PATH` — `ctest` 32/32;
  без него `lh_test_os` падает с `0xC0000139` (known baseline). `lh_test_math`
  и `lh_test_ui_slice` зелёные. Архивный журнал фиксирует host 32/32, m68k-qemu
  31/31 и 398 целей bare `megadrive`; это нужно перепроверить в текущем
  дереве/окружении, не переносить автоматически.
- `lh/core/font` и `lh/core/pixel` отсутствуют; первый срез — пиксель/бленд/blit,
  font — позже. Это исправлено в плане; прежняя формулировка «font/pixel есть»
  была неверной.
- WSL Ubuntu 24.04 (`/root/lh-work`, копия без build/.git): Linux host — 826
  target, `ctest` 32/32 с `xvfb-run -a`; без Xvfb 31/32 (`lh_test_os`
  window/title). `m68k-qemu` — 706 target, full `ctest` 31/31; `lh_test_math`
  7.93 s. Bare `m68k-elf` не установлен (apt обычно его нет), BlastEm установлен,
  но ROM/runtime/железо не проверены.
- BlastEm 0.6.3.4: существующий тестовый ROM `build-megadrive/bench/megadrive/ports.bin`
  (4268 байт) загружается и крутится под `xvfb-run`; нет падений. В логе только
  `Failed to set vsync to off: That operation is not supported` (Xvfb/software GL,
  безвредно) и XIO/timeout при убийстве. `blastem --help` не поддерживается — это
  GUI-приложение, без ROM/дисплея оно не имеет смысла. Это не проверка полного
  runtime/гейта/железа; для нового ROM нужен `m68k-elf`.

Не переносил: build-каталоги, `.git`, `bench/lib/benchmark` (submodule),
`lh-test-logger-daily`/генерированные логи, различия `test/lib/googletest`
(версия/EOL), пустой `src/lh/os/system/megadrive/tiles`, `tools/__pycache__`.

## 12. Журнал

- 2026-12-13: план создан; web отложен; Stage 0 — решения/harness; Stage 1 — ядро
  примитивов; Stage 2 — сцена/компоненты/ввод; Stage 3 — layout/adaptive; Stage 4 —
  портативность; Stage 5 — транспорт/REST; Stage 6 — web player отдельно.
- 2026-12-13: 68000 выбрано как первый тестовый таргет; модель не меняется,
  меняется профиль/ограничения.
- 2026-12-13: реальной консоли нет; BlastEm + host + m68k-qemu — текущая
  тестовая лестница; hardware acceptance — future, не блокирует этапы.
- 2026-12-13: план расширен инструментами, что добавляем, как проверяем и критерии
  по этапам.
- 2026-12-14: проверен `lh-0.5.0-working.tar.gz` (23 МБ/3152 записи, только
  исходники, без `.git`/build); перенесён `test/src/lh/ui/slice.cpp` и цель
  `lh_test_ui_slice`; сборка/тест 1/1 на GCC 15/SysGCC. Применены тестовые правки
  mat4/view под 68k/x87: `<float.h>`, относительный допуск `1e-5f` вместо
  bit-for-bit (на 68k extended precision), `lh_test_math` зелёный. План исправлен:
  font/pixel отсутствуют, первый срез — пиксель/бленд/blit, font позже; добавлены
  §1.1–§1.4 и журнал архива.
- 2026-12-14: WSL Ubuntu 24.04 собран/проверен (`/root/lh-work`, без build/.git).
  Linux host: 826 target, ctest 32/32 с `xvfb-run -a` (без Xvfb 31/32).
  m68k-qemu: 706 target, full ctest 31/31; `lh_test_math` 7.93 s. Bare m68k-elf
  не установлен, BlastEm есть, но ROM/runtime/железо не проверены.
- 2026-12-14: BlastEm 0.6.3.4 проверен на существующем `build-megadrive/.../ports.bin`
  (4268 байт) под `xvfb-run`: ROM грузится и работает, падений нет; лог —
  безвредное `Failed to set vsync to off` и XIO при `timeout`/убийстве.
  `blastem --help` не поддерживается (GUI-приложение). Полный runtime/golden/железо
  не проверены; новый ROM требует `m68k-elf`.
- 2026-12-14: текущий `build-writer` — с SysGCC PATH `ctest` 32/32; без него
  `lh_test_os` падает с `0xC0000139` (baseline). `lh_test_ui_slice` и
  `lh_test_math` зелёные. Архивный журнал фиксирует host 32/32, m68k 31/31 и
  398 bare-megadrive целей; это нужно перепроверить в текущем окружении,
  не считать автоматически.
- 2026-12-14: Stage 0 baseline перепроверен на текущем дереве. Host GCC Debug
  (`build-writer`, SysGCC PATH): ctest 31/32, падает только известное
  `socket_poll.reports_eof_as_readiness` (`recv` -1 вместо 0). m68k-qemu
  (WSL Ubuntu-24.04, `/root/lh-cur`, копия без build/.git): 31/31.
  Bare `megadrive` (WSL Ubuntu-22.04, marsdev m68k-elf, `build-megadrive`):
  387/387 шагов, 13 ROM. Cortex-M0/M4: `arm-none-eabi-gcc` нет ни на host,
  ни в WSL — не проверено.
- 2026-12-14: harness получил метрики (§1.3): 4 теста в `lh_test_ui_slice`
  (8/8 host и m68k-qemu): 214 B списка, 14/4 вызова backend, 0 аллокаций в play,
  6 в record. Время кадра — одноразовой пробой вне репозитория. Находка: alpha
  уже есть — `lh_draw_target_fill_rect` смешивает непрозрачность через
  `lh_draw_span_blend`; из пиксельных примитивов среза не хватает только blit,
  а первому срезу (панель/кнопки/список без текста) blit не нужен.
- 2026-12-14: по решению владельца Mega Drive удалён из lh целиком: пресет
  `megadrive`, `LH_PLATFORM`, `cmake/toolchain/m68k-elf.cmake` и
  `m68k-megadrive.cmake`, `cmake/platform/megadrive/`, `src/lh/os/system/megadrive/`,
  `lh_test_megadrive`, `bench/megadrive/`, `docs/design/megadrive.md` и две
  HTML-схемы. Профили плана — Full / MCU / web; 68000 остаётся проверкой
  big-endian через `m68k-qemu`. Записи журнала выше — история.
