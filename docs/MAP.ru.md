# Карта кода

Для того, кто открыл проект и хочет быстро найти нужное место.

## Четыре слоя

| Папка | Что там | Чего там нет |
| --- | --- | --- |
| `src/core` | Логика: калькулятор, нейросеть, Git-копии, звук, шифры, разбор чата | Ни окон, ни кнопок. Всё проверяется тестами |
| `src/platform` | То, что каждая система делает по-своему: звук, горячие клавиши, буфер, снимок экрана | Логики модулей |
| `src/app` | По одному классу-«контроллеру» на модуль. Связывает логику с кнопками | Рисования |
| `src/qml` | Весь вид: страницы, окна поверх экрана, кнопки, шейдеры | Логики |

Кнопка на странице вызывает метод контроллера (`App.git.snapshotNow(...)`), контроллер вызывает логику из `core`. Если что-то не работает, идите по этой цепочке: страница → контроллер → логика.

## Где какой пункт плана

| № | Пункт | Страница | Контроллер | Логика |
| --- | --- | --- | --- | --- |
| 1 | Звук и микрофон | `AudioPage.qml` | `AudioModule` | `MicDsp`, `AudioPulse` (Linux), `AudioWasapi` (Windows) |
| 2 | Профили и Smart Kill | `ProfilesPage.qml` | `ProfilesModule` | `Profile`, `Processes` |
| 3 | Сборщик кода | `CombinerPage.qml` | `CombinerModule` в `ProjectModules` | `CodeCombiner`, `scripts/combine.py` |
| 4 | Буфер обмена | `ClipboardPage.qml` | `ClipboardModule` в `TextModules` | `TextCleaner` |
| 5 | Блокнот поверх окон | `ScratchPage.qml`, `overlays/ScratchPad.qml` | `ScratchModule` | файлы `.md` в папке данных |
| 6 | Подсказка по коду | `HudPage.qml`, `overlays/HudWindow.qml` | `HudModule` | `Inspector`, `assets/data/reference.json`, `scripts/devhud.py` |
| 7 | Загрузки | `DownloadsPage.qml` | `DownloadsModule` в `FileModules` | `Downloads` |
| 8 | Текст с экрана | `OcrPage.qml`, `overlays/ScreenCrop.qml` | `OcrModule` | Tesseract, `TradeParser` |
| 9 | Мгновенный расчёт | `CalcPage.qml`, `overlays/Flash.qml` | `CalcModule` | `Calculator` |
| 10 | Страховка проектов | `GitPage.qml` | `GitModule` в `ProjectModules` | `AutoGit` |
| 11 | Карман для файлов | `PocketPage.qml`, `overlays/PocketEdge.qml` | `PocketModule` | `Pocket` |
| 13 | CipherSort | `SortPage.qml` | `SortModule` | `CipherSort`, `csort/crypto` |
| 14 | Статус Discord | `DiscordPage.qml` | `DiscordModule` в `SystemModules` | `DiscordRpc` |
| 15 | Обновления | `UpdatesPage.qml` | `UpdatesModule` | `Updates` |
| 16 | Нейросети | `NeuralPage.qml` | `NeuralModule` | `Neural`, `assets/data/digits.nn` |

Страницы лежат в `src/qml/pages`, контроллеры в `src/app`, логика в `src/core`.

## Частые правки

- **Цвета, размеры, шрифты**: `src/qml/ui/Theme.qml`. Главный цвет берётся из профиля.
- **Кристалл, сфера, звезда**: `src/qml/shaders/core.frag`. Каждая фигура лежит в своей функции.
- **Тексты**: русский текст стоит прямо в коде внутри `Theme.t("...")`, переводы в `assets/data/i18n.json`. После правки запустите `python3 tools/i18n.py`: он покажет, чего не хватает.
- **Новая запись в справочнике**: `assets/data/reference.json`.
- **Новый модуль**: класс от `Module` в `src/app`, строка в списке модулей в `App.cpp`, страница в `src/qml/pages`.
- **Горячие клавиши по умолчанию**: `actionList()` в `App.cpp`.

## Где программа хранит данные

- настройки и профили: `~/.config/uwm` (профиль = один JSON, его можно править руками);
- заметки, карман, журнал: `~/.local/share/uwm`;
- курс валют: `~/.cache/uwm`.

Переменная `UWM_HOME=/папка` переносит всё это в одно место, так удобно пробовать программу, не трогая свои данные.

## Windows

Всё, что в Windows устроено иначе, лежит в `src/platform` и под `#ifdef Q_OS_WIN` в `Processes.cpp`, `SystemModules.cpp` и `App.cpp`. Что проверено, а что нет, записано в [WINDOWS.md](WINDOWS.md). Сборку делает GitHub после каждой правки кода: вкладка Actions, внизу запуска папка с программой (Artifacts) и снимки экрана.

## Тесты

`ctest --test-dir build`. Пять программ: тексты и расчёты, файлы и Git, шифры, нейросеть и звук, система. Ещё одна проверка следит, чтобы у каждого текста был перевод.
