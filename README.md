<p align="center">
  <img src="doc/pros-screen.svg" width="100%" alt="Загрузка ПРОС 02.03 на Электронике МС 0585">
</p>

# Xhomer для Электроники МС 0585

Форк [CeRiAl/Xhomer](https://github.com/CeRiAl/Xhomer) с поддержкой загрузочного ПЗУ Электроники МС 0585, клавиатуры МС 7004 и русским меню. Профиль PC105 позволяет печатать в ПРОС на обычной клавиатуре ПК в раскладках QWERTY и ЙЦУКЕН.

[Установка, подготовка диска и настройка клавиатуры](doc/mc7004-ru.md) · [Конфигурация](xhomer.cfg) · [Исходное описание Xhomer](README.upstream)

![Главное меню, настройки МС 7004 и сведения о программе](doc/xhomer-menu-ru.png)

## Сборка в Kubuntu с X11

```sh
sudo apt install git build-essential libx11-dev python3 xz-utils
git clone https://github.com/bigvax/xhomer-mc0585.git
cd xhomer-mc0585
make -j"$(nproc)" USE_CURSES=N USE_SDL=N
sh tests/mc7004.sh
```

## ПРОС 2.03 с играми

[Скачать оба образа диска одним архивом](https://github.com/bigvax/xhomer-mc0585/raw/refs/heads/sdlhomer/images/pros-2.03-games.tar.xz) · [SHA-256](images/SHA256SUMS)

Архив и [ПЗУ МС 0585](roms/mc0585.rom) уже есть в клоне. В `xhomer.cfg` выбран этот образ ПЗУ. Из корня проекта выполните

```sh
sha256sum -c images/SHA256SUMS &&
mkdir -p DISKS PRODISKS &&
tar -xJkf images/pros-2.03-games.tar.xz -C DISKS dw0-yo.rd &&
./xhomer
```

Команда извлекает только копию с ё, Ё и №. Она подходит для штатного `xhomer.cfg`. Ключ `-k` защищает существующий диск от перезаписи. В дальнейшем запускайте `./xhomer` без повторной распаковки.

В архиве также есть исходный образ `pros-2.03-10m-pc.rd`. [Выбор образа и настройка клавиатуры](doc/mc7004-ru.md#2-подготовка-пзу-и-диска).

## Управление в X11

| Клавиши | Действие |
|---|---|
| Ctrl+Esc | Меню эмулятора и настройки МС 7004 |
| Правый Ctrl | Переключение РУС/ЛАТ |
| Scroll Lock | Показать или скрыть схему клавиатуры |

Настройки в меню действуют до перезапуска. Постоянные значения задаются в `xhomer.cfg`. Если существует `~/.xhomerrc`, эмулятор читает его первым.

## Авторы и лицензии

Автор Xhomer — Tarik Isani. Эмулятор использует ядро PDP-11 из SIMH. Адаптацию под МС 0585 и перевод на русский язык выполнил Максим Живлюк.

[Лицензия Xhomer](LICENSE) · [COPYING](COPYING) · [Условия SIMH](SIMH)
