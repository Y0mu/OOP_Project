# Система учёта посещаемости учебных занятий

Курсовая работа по дисциплине «Основы объектно-ориентированного программирования».

Графическое приложение на **C++17** (Qt 6 Widgets, SQLite): студенты, преподаватели,
предметы, занятия, журнал посещаемости и один отчёт по группе с выгрузкой в Excel.

## Что умеет

- **Посещаемость** — журнал «студенты × занятия» для выбранной группы и предмета.
  Кнопка «Создать занятие» добавляет новый столбец в журнал. Клик по клетке меняет
  статус: присутствовал → неуважительная причина → уважительная причина → не отмечен.
- **Студенты, преподаватели, предметы, занятия** — простые справочники с добавлением,
  изменением и удалением. Преподавателя можно удалить, только если у него нет занятий
  на текущую или будущую дату; прошедшие занятия сохраняются без преподавателя.
- **Отчёт** — один отчёт: пользователь выбирает группу и видит посещаемость всех её
  студентов (занятия, присутствия, уважительные и неуважительные пропуски, процент).
  Отчёт выгружается в `.xlsx`.

Правила расчёта: процент посещаемости = присутствия / всего занятий группы;
занятие без отметки считается пропуском по неуважительной причине.

## UML-диаграмма классов

UML-диаграмма классов нарисована в PlantUML (ортогональные связи, без диагоналей):
исходник [docs/AttendanceSystemClasses.puml](docs/AttendanceSystemClasses.puml),
картинки [docs/AttendanceSystemClasses.png](docs/AttendanceSystemClasses.png) и
[docs/AttendanceSystemClasses.svg](docs/AttendanceSystemClasses.svg). Диаграмма
вставляется на главную страницу документации
[docs/doxygen/html/index.html](docs/doxygen/html/index.html) (раздел «UML-диаграмма классов»).

## Устройство

Код компактный (около 2000 строк вместе с тестами), без лишних слоёв и градиентов
в оформлении:

- `include/domain`, `src/domain` — доменные классы (`Person` → `Student`, `Teacher`,
  `Subject`, `Lesson`, перечисления).
- `include/database`, `src/database` — `Database` (Singleton): данные в памяти и
  сохранение в SQLite после каждого изменения.
- `include/report`, `src/report` — построение единственного отчёта по группе.
- `include/gui`, `src/gui` — интерфейс: `MainWindow`, страницы, общая форма ввода
  и минимальная запись `.xlsx`.

## Сборка

Нужны компилятор с C++17, CMake 3.21+ и Qt 6 (Core, Sql, Widgets). Используется
MSYS2 MinGW-w64. На этой машине зависимости установлены в `D:\msys64`:

```powershell
D:\msys64\usr\bin\pacman.exe -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-qt6-base mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-doxygen mingw-w64-x86_64-gtest mingw-w64-ucrt-x86_64-graphviz
```

```powershell
# собрать GUI и тесты, скопировать Qt DLL и runtime MinGW рядом с exe
.\build_gui.bat
```

Проект собирается напрямую, без `subst` и виртуальных дисков (`moc` не используется).
Цель `deploy_gui` копирует в `build-gui` библиотеки Qt, плагины (`platforms`,
`sqldrivers`, ...) и runtime MinGW.

## Тесты

Автотесты на **Google Test** лежат в `tests/` (`test_core`, `test_database`,
`test_export`) и собираются вместе с проектом. Используются `TEST`, `TEST_F`
(фикстуры с `SetUp`), `EXPECT_*` / `ASSERT_*`, а также `gtest_discover_tests` в CMake.
Если пакет GTest не установлен, CMake скачивает его через `FetchContent`.

```powershell
$env:PATH = "D:\msys64\mingw64\bin;$env:PATH"
ctest --test-dir build-gui --output-on-failure
```

### Покрытие тестами

Измерено `gcov` (сборка Debug с `--coverage`, запуск всех тестов):

| Файл | Покрытие строк |
|---|---|
| `src/database/Database.cpp` | 87.19 % (354 из 406 строк) |
| `src/domain/Domain.cpp` | 87.88 % (29 из 33) |
| `src/report/GroupReport.cpp` | 91.43 % (32 из 35) |
| `src/gui/Xlsx.cpp` | 88.33 % (106 из 120) |

**Итого по тестируемым модулям (ядро + экспорт): 521 из 594 исполняемых строк ≈ 87.7 %.**

Покрытие ветвлений: `Database.cpp` — 48.02 % (412 из 860), `Domain.cpp` — 71.00 %,
`GroupReport.cpp` — 67.39 %, `Xlsx.cpp` — 54.74 %.

GUI-файлы (`MainWindow.cpp`, `AttendancePage.cpp`, `CrudPage.cpp`, `ReportPage.cpp`,
`Forms.cpp`, `main.cpp` — около 790 строк) автотестами не покрываются: тесты работают
без дисплея и не создают виджеты, интерфейс проверяется вручную. С учётом всего
`src/` (1513 строк) общее покрытие — около 34 %.

Чтобы повторить замер:

```powershell
$env:PATH = "D:\msys64\mingw64\bin;$env:PATH"
cmake -S . -B build-cov -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH="D:/msys64/mingw64" -DCMAKE_CXX_FLAGS="--coverage -O0" -DCMAKE_EXE_LINKER_FLAGS="--coverage"
cmake --build build-cov
build-cov\tests\test_core.exe
build-cov\tests\test_database.exe
build-cov\tests\test_export.exe
```

Затем к файлам `.gcda` в `build-cov` применить `gcov -b` (на Windows с путём с
кириллицей задать `GCOV_PREFIX` на ASCII-каталог).

## Документация (Doxygen)

```powershell
.\docs.bat
# готовый отчёт: docs/doxygen/html/index.html
```

## Запуск

Запускать из корня проекта (путь к базе `data\attendance.db` относительный):

```powershell
.\run_gui.bat
# или
build-gui\attendance_gui.exe
# своя база
build-gui\attendance_gui.exe --database data\group.db
```
