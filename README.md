# Система учёта посещаемости учебных занятий

Курсовая работа по дисциплине «Основы объектно-ориентированного программирования».

Графическое приложение на **C++17**: учёт студентов, занятий и отметок
о посещении, отчёты и выгрузка ведомости в Excel. Данные хранятся в **SQLite**.

![Журнал посещаемости](docs/screenshots/01_attendance.png)

## Что умеет

- **Студенты** — добавление, редактирование, удаление, поиск по ФИО, фильтр по группе.
- **Преподаватели и предметы** — отдельные списки с поиском.
- **Занятия** — дата, предмет, тема, тип (лекция / семинар / лабораторная), группа, преподаватель.
- **Посещаемость** — журнал «студенты × занятия»: клик по клетке меняет статус
  (присутствовал / отсутствовал по уважительной / по неуважительной причине), есть массовая
  отметка и режим «Архив» (только прошедшие занятия).
- **Отчёты** — по группе, по предмету и ведомость; любой отчёт выгружается в `.xlsx`,
  ведомость — в виде официального бланка с подписью группы и повёрнутыми названиями предметов.

## Скриншоты

| Создание посещаемости | Студенты |
|---|---|
| ![Создание](docs/screenshots/09_create_attendance.png) | ![Студенты](docs/screenshots/02_students.png) |

| Отчёт по группе | Ведомость |
|---|---|
| ![Группа](docs/screenshots/06_reports_group.png) | ![Ведомость](docs/screenshots/08_reports_statement.png) |

## Стек и устройство

- **Qt 6 Widgets** — интерфейс, **Qt SQL** (`QSQLITE`) — база, **CMake** — сборка.
- Предметная область: `Person` → `Student`, `Teacher`; `Lesson`, `Subject`, `AttendanceRecord`.
- Паттерны: `DatabaseManager` (Singleton), `IEntityFactory` (Factory Method),
  `IReportStrategy` (Strategy), `IDataStorage` (абстракция хранения: CSV и SQLite).
- Код разделён на `include/` (заголовки) и `src/` (реализация); ядро не зависит от Qt,
  интерфейс вынесен в отдельный слой `gui/`.

## Сборка

Нужны компилятор с C++17, CMake 3.21+ и Qt 6 (Widgets, Sql). В проекте использован MSYS2:

```powershell
C:\msys64\usr\bin\pacman.exe -S --needed mingw-w64-x86_64-qt6-base mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
```

```powershell
# графическая версия
.\build_gui.bat

# или вручную
cmake -S . -B build-gui -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/msys64/mingw64
cmake --build build-gui
```

Чтобы `attendance_gui.exe` запускался без MSYS2 в `PATH`:

```powershell
cmake --build build-gui --target deploy_gui
```

## Тесты

Автотесты на **Qt Test** лежат в `tests/` и собираются вместе с проектом. Они покрывают
бэкенд: домен и валидаторы, `DatabaseManager`, отчёты, хранение в CSV и SQLite,
`SaveScheduler`, сборку ведомости и `.xlsx`, а также вспомогательные функции GUI.
Проверяются обычные, граничные и ошибочные случаи: неверный ввод, дубликаты, битые
файлы, ошибки SQLite и откат транзакций.

```powershell
ctest --test-dir build-gui --output-on-failure
```

## Документация (Doxygen)

Заголовки в `include/` размечены Doxygen-комментариями, а `Doxyfile` собирает
HTML-документацию со всеми классами, методами и графами наследования.

```powershell
# один раз: Doxygen и Graphviz для диаграмм классов
C:\msys64\usr\bin\pacman.exe -S --needed mingw-w64-x86_64-doxygen mingw-w64-x86_64-graphviz

# сборка документации
.\docs.bat
# или
doxygen Doxyfile
# или через CMake
cmake --build build-gui --target docs
```

Готовая документация открывается в браузере: `docs/doxygen/html/index.html`.

## Запуск

```powershell
# графическая версия с базой data\attendance.db
build-gui\attendance_gui.exe

# своя база
build-gui\attendance_gui.exe --database data\group.db

# импорт старых CSV при первом запуске
build-gui\attendance_gui.exe --database data\new.db --csv-dir data\demo
```

## Структура

```text
include/, src/     ядро, домен, фабрики, хранение, отчёты, интерфейс
data/              база attendance.db и демонстрационные CSV
docs/screenshots   снимки интерфейса для README
```

## Правила расчёта

- Процент посещаемости = присутствия / всего занятий.
- Занятие без отметки в отчётах считается пропуском по неуважительной причине.
- В ведомость в колонку «кол-во пропусков» идут только неуважительные пропуски.
