# bayan — утилита поиска файлов-дубликатов

Лабораторная работа №7. Используется Boost: Program_options, Filesystem, Regex, CRC, Uuid (MD5).

## Как работает
1. Файлы разного размера не могут быть одинаковыми — группируем по размеру (диск не читается).
2. Внутри группы файлы сравниваются блок за блоком (размер блока S). Последний блок дополняется нулями.
3. Каждый блок сворачивается хэшем H. После каждого блока группа делится по хэшу;
   файлы, оставшиеся без пары, больше не читаются.
4. Один блок читается не более одного раза и только если он нужен для сравнения.
5. Дубликатов может быть больше двух — файлы выводятся группами.

## Параметры
| Параметр | Описание | По умолчанию |
|---|---|---|
| `-i, --include <dir>...` | директории для сканирования (можно несколько, обязательный) | — |
| `-e, --exclude <dir>...` | директории для исключения (можно несколько) | нет |
| `-l, --level <n>` | глубина сканирования для всех директорий, `0` — только указанная директория, `-1` — без ограничения | `-1` |
| `-m, --min-size <bytes>` | минимальный размер файла | `1` |
| `-M, --mask <mask>...` | маски имён (`*.txt`, `photo_??.jpg`), без учёта регистра | все файлы |
| `-S, --block-size <bytes>` | размер блока чтения (S) | `1024` |
| `-H, --hash <name>` | алгоритм хэширования (H): `crc32` или `md5` | `crc32` |
| `-v, --verbose` | вывести в stderr, сколько блоков и байт прочитано | выкл. |
| `-h, --help` | справка | — |

## Вывод
Полные пути файлов с одинаковым содержимым, по одному на строку. Группы разделены пустой строкой.

## Примеры
```
bayan -i /data -e /data/tmp -l 2 -M "*.txt" "*.log" -S 4096 -H md5
bayan --include ./a ./b --level 0 --verbose
```

## Сборка
Нужны компилятор C++17, CMake и Boost (program_options, filesystem, regex).

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ./build/bayan --help

Пакет: `cd build && cpack -C Release` (tar.gz на Linux/macOS, zip на Windows).

git add .
cd C:\Users\Mohammed\Downloads\bayan\bayan
$env:Path = "C:\msys64\ucrt64\bin;" + $env:Path
mkdir demo\sub -Force
[IO.File]::WriteAllText("$PWD\demo\world.txt", "Hello, World`n")
[IO.File]::WriteAllText("$PWD\demo\sub\copy.txt", "Hello, World`n")
[IO.File]::WriteAllText("$PWD\demo\cpp.txt", "Hello, C++!!`n")


.\bayan.exe --help

.\bayan.exe -i demo -S 5 -v

.\bayan.exe -i demo -l 0 -v
.\bayan.exe -i demo -e demo\sub -v
.\bayan.exe -i demo -M "*.TXT" -H md5 -v

[IO.File]::WriteAllText("$PWD\demo\cpp2.txt", "Hello, C++!!`n")
.\bayan.exe -i demo -S 5