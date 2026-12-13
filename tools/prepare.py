#!/usr/bin/env python3
"""Создать отдельную копию диска ПРОС 2.03 с символами ё, Ё и №."""
import argparse
import hashlib
import struct
from pathlib import Path

FONT_HASH = "731e3fc44855881f3e7d10281fbae6d98e6d2fe296b68d027319db125ef7986d"


def extend(data):
    def patch(offset, old, new):
        if len(old) != len(new) or data[offset:offset + len(old)] != old:
            raise ValueError(f"Несовпадение данных по адресу 0x{offset:X}.")

        data[offset:offset + len(old)] = new

    if len(data) != 10027008 or data[1038:1047] != b"BIGVOLUME":
        raise ValueError("Ожидается образ BIGVOLUME размером 10 027 008 байт.")
    if hashlib.sha256(data[0x17480:0x18B30]).hexdigest() != FONT_HASH:
        raise ValueError("Шрифт POS.SYS уже изменён или версия системы отличается.")

    # Активная раскладка в SETUP.DAT и таблица МС 7004 в KBTTAB.DAT.
    for table in (0x962, 0x15B4):
        if (data[table:table + 8] != bytes.fromhex("2b 3b 3b ff 21 31 31 ff") or
                data[table + 248:table + 252] != bytes.fromhex("df bf bf ff")):
            raise ValueError("Не найдена таблица клавиатуры МС 7004.")
        patch(table + 4 * (201 - 191), bytes([255]) * 4, bytes.fromhex("ac ad ad ff"))
        patch(table + 4 * (207 - 191), bytes([255]) * 4, bytes.fromhex("ae ae ae ff"))

    # Три свободные позиции в таблице вывода POS.SYS и два растровых шрифта.
    patch(0x17493, bytes(3), bytes((110, 111, 112)))
    glyphs = [
        [0, 20, 0, 28, 34, 62, 2, 28, 0, 0],
        [20, 0, 62, 2, 30, 2, 2, 62, 0, 0],
        [0, 106, 110, 106, 10, 106, 10, 10, 0, 0],
    ]
    for j, glyph in enumerate(glyphs):
        patch(0x18ADC + 10 * j, bytes(10), bytes(glyph))
        if j == 2:
            rows = [0, 0x222, 0x526, 0x52A, 0x22A, 0x32, 0x732, 0x22, 0, 0]
        else:
            rows = [sum(2 << (2 * k) for k in range(5) if v & (2 << k)) for v in glyph]
        patch(0x17DA8 + 20 * j, bytes(20), struct.pack("<10H", *rows))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="исходный образ ПРОС 2.03")
    parser.add_argument("output", type=Path, help="новый файл с поддержкой ё, Ё и №")
    args = parser.parse_args()
    try:
        data = bytearray(args.source.read_bytes())
        extend(data)
        with args.output.open("xb") as f:
            f.write(data)
        if args.output.read_bytes() != data:
            raise OSError("Ошибка проверки копии.")
    except FileExistsError:
        parser.error(f"Файл {args.output} уже существует. Перезапись отключена.")
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(args.output, hashlib.sha256(data).hexdigest())


if __name__ == "__main__":
    main()
