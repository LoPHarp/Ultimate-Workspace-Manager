<div align="center">

[English](README.md) · [Русский](README.ru.md) · **Українська** · [Ελληνικά](README.el.md)

<img src="media/logo.png" width="96" alt="">

# Ultimate Workspace Manager

**Одна програма замість десятка дрібних: профілі для роботи, навчання та ігор, чистий мікрофон, страхування проєктів, текст з екрана та власна нейромережа.**

![C++20](https://img.shields.io/badge/C%2B%2B20-6c6cf0?style=flat-square&labelColor=12121f)
![Qt 6 Quick](https://img.shields.io/badge/Qt_6-Quick-6c6cf0?style=flat-square&labelColor=12121f)
![libsodium](https://img.shields.io/badge/libsodium-6c6cf0?style=flat-square&labelColor=12121f)
![RNNoise](https://img.shields.io/badge/RNNoise-6c6cf0?style=flat-square&labelColor=12121f)
![Linux | Windows](https://img.shields.io/badge/Linux_|_Windows-6c6cf0?style=flat-square&labelColor=12121f)

<img src="media/uk/demo.webp" width="100%" alt="">

<a href="media/uk/demo.mp4">▶ Дивитися ролик повністю</a>

**<a href="https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest">Завантажити для Linux або Windows</a>** · <a href="https://lopharp.github.io/my-site/uk/#/works/workspace-manager">Сторінка проєкту</a>

</div>

## Профілі

Одна гаряча клавіша (`Ctrl+Alt+1…9`) готує комп’ютер: запускає потрібне, ввічливо закриває зайве, перемикає вихід звуку, пресет мікрофона та статус у Discord. Колір інтерфейсу й фігура в центрі змінюються разом із профілем.

| Пульт: усі інструменти на одному екрані | Звук як у студії |
| --- | --- |
| ![](media/uk/deck.webp) | ![](media/uk/sound.webp) |
| **Нейролабораторія** | **Діагностика** |
| ![](media/uk/neural.webp) | ![](media/uk/diag.webp) |

<sub>Усі дані на знімках і в ролику вигадані.</sub>

## Що всередині

| Модуль | Що робить |
| --- | --- |
| **Профілі** | Запускає програми, теки та локальні сервери. Smart Kill закриває все поза списком профілю й не чіпає системні процеси. |
| **Звук і мікрофон** | Виходи, гучність кожної програми та віртуальний мікрофон із шумозаглушенням, гейтом, еквалайзером і компресором. Одна кнопка налаштовує його за вашим голосом. |
| **Discord-статус** | Будь-який текст, кнопка й таймер у Rich Presence. |
| **Нотатник поверх вікон** | `Ctrl+Alt+Space` кладе напівпрозору нотатку поверх усього. |
| **Збирач коду** | Позначені файли стають одним текстом із деревом угорі. |
| **Буфер обміну** | Лагодить текст із PDF і терміналів. Паролі в історію не потрапляють. |
| **Підказка по коду** | Виділіть `std::lower_bound`, регулярний вираз чи рядок cron у будь-якій програмі й отримайте картку про них, без інтернету. |
| **Миттєвий розрахунок** | Виділіть `150 usd in uah`, і відповідь стане на це місце. |
| **Страхування проєктів** | Довго немає коміту? Копія роботи йде в приховане посилання Git, ваша гілка не змінюється. |
| **Завантаження** | Розкладає за правилами, спершу показує план, уміє скасувати. |
| **Кишеня для файлів** | Перетягніть файл до краю екрана й дістаньте в іншій програмі. |
| **CipherSort** | Сортує списки та шифрує їх, сумісний із [CipherSort](https://github.com/LoPHarp/CipherSort). |
| **Текст з екрана** | Обведіть частину екрана й отримайте текст. Торговий чат стає таблицею пропозицій із цінами. |
| **Оновлення** | dnf, apt, pacman, zypper, flatpak, snap, npm, pipx і winget за однією кнопкою. |
| **Нейролабораторія** | Мережа, написана з нуля, вчиться на очах, інша читає цифри. Чат із локальною моделлю через Ollama. |
| **Діагностика** | Процесор, пам’ять, мережа, диски та журнал того, що зробила програма. |

## Завантажити й запустити

Візьміть архів для своєї системи з [останнього релізу](https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest), розпакуйте й запустіть `start.sh` (Linux) або `WorkspaceManager.exe` (Windows). Нічого не встановлюється, Qt лежить усередині. Для Linux потрібна Ubuntu 24.04, Fedora 39 або новіша. Для тексту з екрана поставте Tesseract (`sudo apt install tesseract-ocr`). Інтерфейс російською, українською та англійською.

## Збирання

Fedora (потрібен Qt 6.5 або новіший):

```
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtshadertools-devel \
    libsodium-devel pulseaudio-libs-devel libXtst-devel rnnoise-devel tesseract
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
build/src/uwm
```

## Як це влаштовано

- C++20 і Qt 6 Quick, без веб-рушія. Фігуру на головному екрані намальовано шейдером.
- Гарячі клавіші йдуть через KDE, тому працюють і на Wayland, і на X11.
- Нейромережу, її навчання та обробку мікрофона написано для цієї програми; шум прибирає RNNoise.
- Списки шифруються Argon2id і XChaCha20-Poly1305 (libsodium). Зовнішнього аудиту не було.
- Сама програма виходить в інтернет лише по курс валют і список оновлень.

## Windows

Код збирається й під Windows, [кожну зміну там збирають і перевіряють](.github/workflows/windows.yml). На справжньому комп’ютері з Windows програмою ще не користувалися: [що перевірено](docs/WINDOWS.md).

## Частини та ліцензії

Qt (LGPL 3), libsodium (ISC), RNNoise (BSD), мовні файли Tesseract (Apache 2.0), шрифти Russo One, Onest, JetBrains Mono (OFL 1.1), значки Phosphor (MIT). Цифри вивчені на наборі MNIST.
