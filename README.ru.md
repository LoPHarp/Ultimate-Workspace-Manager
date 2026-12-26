<div align="center">

[English](README.md) · **Русский** · [Українська](README.uk.md) · [Ελληνικά](README.el.md)

<img src="media/logo.png" width="96" alt="">

# Ultimate Workspace Manager

**Одна программа вместо десятка мелких: профили для работы, учёбы и игр, чистый микрофон, страховка проектов, текст с экрана и своя нейросеть.**

![C++20](https://img.shields.io/badge/C%2B%2B20-6c6cf0?style=flat-square&labelColor=12121f)
![Qt 6 Quick](https://img.shields.io/badge/Qt_6-Quick-6c6cf0?style=flat-square&labelColor=12121f)
![libsodium](https://img.shields.io/badge/libsodium-6c6cf0?style=flat-square&labelColor=12121f)
![RNNoise](https://img.shields.io/badge/RNNoise-6c6cf0?style=flat-square&labelColor=12121f)
![Linux | Windows](https://img.shields.io/badge/Linux_|_Windows-6c6cf0?style=flat-square&labelColor=12121f)

<img src="media/ru/demo.webp" width="100%" alt="">

<a href="media/ru/demo.mp4">▶ Смотреть ролик целиком</a>

**<a href="https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest">Скачать для Linux или Windows</a>** · <a href="https://lopharp.github.io/my-site/#/works/workspace-manager">Страница проекта</a>

</div>

## Профили

Одна горячая клавиша (`Ctrl+Alt+1…9`) готовит компьютер: запускает нужное, вежливо закрывает лишнее, переключает выход звука, пресет микрофона и статус в Discord. Цвет интерфейса и фигура в центре меняются вместе с профилем.

| Пульт: все инструменты на одном экране | Звук как в студии |
| --- | --- |
| ![](media/ru/deck.webp) | ![](media/ru/sound.webp) |
| **Нейролаборатория** | **Диагностика** |
| ![](media/ru/neural.webp) | ![](media/ru/diag.webp) |

<sub>Все данные на снимках и в ролике выдуманные.</sub>

## Что внутри

| Модуль | Что делает |
| --- | --- |
| **Профили** | Запускает программы, папки и локальные серверы. Smart Kill закрывает всё вне списка профиля и не трогает системные процессы. |
| **Звук и микрофон** | Выходы, громкость каждой программы и виртуальный микрофон с шумоподавлением, гейтом, эквалайзером и компрессором. Одна кнопка настраивает его по вашему голосу. |
| **Discord-статус** | Любой текст, кнопка и таймер в Rich Presence. |
| **Блокнот поверх окон** | `Ctrl+Alt+Space` кладёт полупрозрачную заметку поверх всего. |
| **Сборщик кода** | Отмеченные файлы превращаются в один текст с деревом сверху. |
| **Буфер обмена** | Чинит текст из PDF и терминалов. Пароли в историю не попадают. |
| **Подсказка по коду** | Выделите `std::lower_bound`, регулярку или строку cron в любой программе и получите карточку о них, без интернета. |
| **Мгновенный расчёт** | Выделите `150 usd in uah`, и ответ встанет на это место. |
| **Страховка проектов** | Долго нет коммита? Копия работы уходит в скрытую ссылку Git, ваша ветка не меняется. |
| **Загрузки** | Раскладывает по правилам, сначала показывает план, умеет отменить. |
| **Карман для файлов** | Перетащите файл к краю экрана и достаньте в другой программе. |
| **CipherSort** | Сортирует списки и шифрует их, совместим с [CipherSort](https://github.com/LoPHarp/CipherSort). |
| **Текст с экрана** | Обведите часть экрана и получите текст. Торговый чат становится таблицей предложений с ценами. |
| **Обновления** | dnf, apt, pacman, zypper, flatpak, snap, npm, pipx и winget за одной кнопкой. |
| **Нейролаборатория** | Сеть, написанная с нуля, учится на глазах, другая читает цифры. Чат с локальной моделью через Ollama. |
| **Диагностика** | Процессор, память, сеть, диски и журнал того, что сделала программа. |

## Скачать и запустить

Возьмите архив для своей системы из [последнего релиза](https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest), распакуйте и запустите `start.sh` (Linux) или `WorkspaceManager.exe` (Windows). Ничего не устанавливается, Qt лежит внутри. Для Linux нужна Ubuntu 24.04, Fedora 39 или новее. Для текста с экрана поставьте Tesseract (`sudo apt install tesseract-ocr`). Интерфейс на русском, украинском и английском.

## Сборка

Fedora (нужен Qt 6.5 или новее):

```
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtshadertools-devel \
    libsodium-devel pulseaudio-libs-devel libXtst-devel rnnoise-devel tesseract
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
build/src/uwm
```

## Как устроено

- C++20 и Qt 6 Quick, без веб-движка. Фигура на главном экране нарисована шейдером.
- Горячие клавиши идут через KDE, поэтому работают и на Wayland, и на X11.
- Нейросеть, её обучение и обработка микрофона написаны для этой программы; шум убирает RNNoise.
- Списки шифруются Argon2id и XChaCha20-Poly1305 (libsodium). Внешнего аудита не было.
- Сама программа выходит в интернет только за курсом валют и списком обновлений.

## Windows

Код собирается и под Windows, [каждое изменение там собирается и проверяется](.github/workflows/windows.yml). На настоящем компьютере с Windows программой ещё не пользовались: [что проверено](docs/WINDOWS.md).

## Части и лицензии

Qt (LGPL 3), libsodium (ISC), RNNoise (BSD), языковые файлы Tesseract (Apache 2.0), шрифты Russo One, Onest, JetBrains Mono (OFL 1.1), значки Phosphor (MIT). Цифры выучены на наборе MNIST.
