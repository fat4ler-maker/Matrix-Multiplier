# Matrix Calculator Core

Библиотека плотных матриц на C++17 и консольный прототип. Реализованы сложение, вычитание, умножение на скаляр, умножение матриц, транспонирование, след и определитель для матриц до 10x10. Максимальная размерность матриц — 100x100. Пользовательский интерфейс мобильного приложения в эту практику не входит.

## Сборка

Требуется CMake 3.16+ и компилятор C++17 (Visual Studio 2019+, GCC или Clang).

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Для проверки AddressSanitizer и UndefinedBehaviorSanitizer (GCC/Clang):

```powershell
cmake -S . -B build-sanitize -DMATRIX_ENABLE_SANITIZERS=ON -DMATRIX_ENABLE_AVX2=OFF
cmake --build build-sanitize
ctest --test-dir build-sanitize --output-on-failure
```

На x64 в MSVC CMake собирает MASM AVX2-ядро; в GCC/Clang используется C++ intrinsics вариант. Обычная функция умножения выбирает ускоренный путь только при поддержке процессором и ОС, а иначе использует переносимый вариант. `MultiplySimd` требует, чтобы все размеры были кратны четырём и AVX2 был доступен.

## Консольное приложение

```text
matrix_cli <add|subtract|scale|multiply|transpose|trace|determinant> <input.txt> <output.txt> [scalar]
```

Вход начинается с числа строк и столбцов матрицы A, затем идут значения построчно. Для `add`, `subtract` и `multiply` после A указывается таким же образом матрица B. Для `scale` скаляр задаётся последним аргументом команды. Пример для умножения: `examples/multiply.txt` (ожидаемый результат в `examples/multiply.expected.txt`). Содержимое входного файла:

```text
2 3
1 2 3
4 5 6
3 2
7 8
9 10
11 12
```


Пример запуска:

```powershell
.\build\Release\matrix_cli.exe multiply input.txt result.txt
```

Результат выводится в консоль и записывается в указанный выходной файл. Формат файла и примеры операций описаны в `docs/architecture.md`.

## Тесты и производительность

`matrix_tests` выполняет 24 проверки операций, некорректных данных, determinant pivot, SIMD и умножения 100x100. `matrix_benchmark` измеряет медиану 25 повторов. Результаты этой итерации и ограничения покрытия/отладки приведены в `docs/change_report.md`; XML coverage создаётся в игнорируемом `build-sanitize/`.

## Структура

- `include/matrix/` — публичный API с Doxygen-комментариями.
- `src/` — реализация API и консольного приложения.
- `asm/` — MASM x64 AVX2 kernel и C++-обвязка/переносимый intrinsics fallback.
- `tests/` — автономные модульные тесты и CTest.
- `benchmarks/` — простое сравнение времени.
- `docs/architecture.md` — алгоритмы, формат ввода и ограничения.
- `docs/change_report.md` — отчёт о реализации, замерах и фактически выполненных проверках.
