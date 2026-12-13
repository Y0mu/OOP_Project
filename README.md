# Система учёта посещаемости учебных занятий

Курсовая работа по дисциплине «Основы объектно-ориентированного программирования».

Приложение на C++17 с графическим интерфейсом **Qt 6 Widgets** и базой данных **SQLite**.
Интерфейс повторяет логику вузовской системы учёта посещаемости: журнал с зелёной
шапкой, цветные отметки, форма создания посещаемости и импорт с расписания.

![Журнал посещаемости](docs/screenshots/01_attendance.png)

## Содержание

- [Возможности](#возможности)
- [Скриншоты](#скриншоты)
- [Архитектура](#архитектура)
- [База данных SQLite](#база-данных-sqlite)
- [ООП и паттерны](#ооп-и-паттерны)
- [Структура проекта](#структура-проекта)
- [Сборка](#сборка)
- [Запуск](#запуск)
- [Работа с интерфейсом](#работа-с-интерфейсом)
- [Консольная версия](#консольная-версия)
- [Бизнес-правила](#бизнес-правила)
- [Ограничения и развитие](#ограничения-и-развитие)

## Возможности

**Студенты**

- добавление, редактирование, удаление, просмотр списка;
- поля: ФИО, номер группы, ID;
- поиск по ФИО и группе, фильтр по группе.

**Преподаватели**

- добавление, редактирование, удаление, просмотр;
- поля: ФИО, кафедра, должность.

**Предметы**

- отдельное окно со списком предметов;
- добавление, редактирование, удаление, поиск;
- при создании занятия предмет выбирается из выпадающего списка.

**Занятия**

- добавление, редактирование, удаление;
- поля: дата, предмет, тема (необязательно), тип (лекция / семинар / лабораторная),
  группа, преподаватель;
- фильтры по группе и поиск по предмету/теме.

**Посещаемость**

- журнал «студенты × занятия» как в вузовской системе;
- статусы: «Присутствовал», «Отсутствовал по уважительной причине»,
  «Отсутствовал по неуважительной причине», «Не отмечен»;
- клик по ячейке циклически меняет статус, правый клик открывает меню;
- массовая отметка «Отметить всех присутствующими»;
- режим «Архив» — только прошедшие занятия;
- каждое изменение сразу сохраняется в SQLite.

**Создание посещаемости**

- форма «Создание посещаемости занятий»: предмет, группа, тип, преподаватель,
  дата, тема;
- «Импорт с расписания занятий» — серия занятий по дню недели, дате начала
  и количеству недель.

**Отчёты**

- сводка по студенту: всего занятий, присутствия, пропуски, процент посещаемости;
- сводка по группе за период: таблица по студентам и итоги;
- сводка по занятию: кто пришёл, кто отсутствовал и по какой причине;
- сводка по предмету: пропуски (уваж./неуваж.), посещения и процент
  по каждому студенту выбранной группы;
- ведомость: группа и период, по каждому предмету «занятий / пропущено»
  (уважительные пропуски не считаются), итог и процент;
- ведомость выгружается в Excel в виде официального бланка: сверху
  «Результаты освоения дисциплин. За период …», блок группы, повёрнутые
  названия предметов, под каждым предметом «кол-во пропусков» и «Оценка»,
  тонкие линии внутри таблицы и толстая рамка по краю;
- неотмеченное занятие в отчётах считается пропуском по неуважительной
  причине;
- экспорт любого отчёта в Excel (.xlsx): заголовки, ширина столбцов
  и числа как числа, файл открывается без предупреждений;

**Хранение**

- SQLite через модуль Qt SQL (`QSQLITE`);
- схема с внешними ключами, CHECK-ограничениями и индексами;
- транзакции при сохранении;
- автоматический импорт старых CSV-файлов при первом запуске.

## Скриншоты

| Журнал посещаемости | Создание посещаемости |
|---|---|
| ![Журнал](docs/screenshots/01_attendance.png) | ![Создание](docs/screenshots/09_create_attendance.png) |

| Студенты | Предметы |
|---|---|
| ![Студенты](docs/screenshots/02_students.png) | ![Предметы](docs/screenshots/04_subjects.png) |

| Занятия | Отчёт по группе |
|---|---|
| ![Занятия](docs/screenshots/05_lessons.png) | ![Группа](docs/screenshots/07_reports_group.png) |

| Отчёт по занятию | Отчёт по предмету |
|---|---|
| ![Занятие](docs/screenshots/08_reports_lesson.png) | ![Предмет](docs/screenshots/10_reports_subject.png) |

| Ведомость посещаемости |
|---|
| ![Ведомость](docs/screenshots/11_reports_statement.png) |

## Архитектура

Проект разделён на три слоя. Ядро не зависит от Qt и интерфейса, поэтому одна и та же
доменная модель используется и консольной, и графической версией.

```text
┌──────────────────────────────┐   ┌───────────────────────────────┐
│  Qt GUI (attendance_gui)     │   │  CLI (attendance)             │
│  MainWindow, страницы,       │   │  ConsoleApplication,          │
│  сетка журнала, отчёты       │   │  DemoScenario                 │
└───────────────┬──────────────┘   └───────────────┬───────────────┘
                │                                  │
                └──────────────┬───────────────────┘
                               ▼
                ┌──────────────────────────────┐
                │  DatabaseManager (Singleton) │
                │  коллекции, бизнес-правила,  │
                │  отчёты, сохранение          │
                └───────┬──────────────┬───────┘
                        │              │
             IEntityFactory        IDataStorage
                        │              │
        EducationalEntityFactory   ┌───┴────────────────┐
                                   │                    │
                            CsvDataStorage     SqliteDataStorage
                                                (Qt SQL)
```

### Классы предметной области

```text
                     Person  <<abstract>>
                ┌──────────────────────────┐
                │ - id_ : int              │
                │ - fullName_ : string     │
                ├──────────────────────────┤
                │ + getId()                │
                │ + getFullName()          │
                │ + setFullName()          │
                │ + getRole() = 0          │
                │ + getRoleRu() = 0        │
                │ + printInfo()            │
                └───────────┬──────────────┘
                            │
             ┌──────────────┴──────────────┐
             │                             │
         Student                        Teacher
   ┌──────────────────┐          ┌──────────────────┐
   │ - groupNumber_   │          │ - department_    │
   │                  │          │ - position_      │
   └──────────────────┘          └──────────────────┘

        Lesson                        AttendanceRecord
┌──────────────────────────┐    ┌─────────────────────────────┐
│ - id_ : int              │    │ - studentId_ : int          │
│ - date_ : string         │    │ - lessonId_ : int           │
│ - discipline_ : string   │    │ - status_ : AttendanceStatus│
│ - topic_ : string        │    └─────────────────────────────┘
│ - groupNumber_ : string  │
│ - type_ : LessonType     │
│ - teacherId_ : int       │
└──────────────────────────┘
```

### Слой интерфейса Qt

| Класс | Назначение |
|---|---|
| `MainWindow` | боковая навигация, стек страниц, счётчики, снимки страниц |
| `AttendancePage` | фильтры, журнал, массовая отметка, режим «Архив» |
| `AttendanceGridWidget` | отрисовка журнала через `QPainter`, обработка кликов |
| `CreateAttendanceDialog` | форма создания посещаемости |
| `ScheduleImportDialog` | серия занятий по недельному расписанию |
| `StudentsPage`, `TeachersPage`, `SubjectsPage`, `LessonsPage` | таблицы и CRUD-диалоги |
| `ReportsPage` | пять вкладок отчётов и экспорт в Excel |
| `StatementSheet` | бланк ведомости для выгрузки в Excel |

Все страницы работают через `DatabaseManager` и не обращаются к SQL напрямую.
После каждой операции вызывается `DatabaseManager::save()`, поэтому данные
не теряются при закрытии программы.

## База данных SQLite

Файл по умолчанию: `data/attendance.db`. Драйвер — `QSQLITE` из модуля Qt SQL.

### Схема

```sql
CREATE TABLE teachers (
    id          INTEGER PRIMARY KEY,
    full_name   TEXT NOT NULL,
    department  TEXT NOT NULL,
    position    TEXT NOT NULL
);

CREATE TABLE students (
    id           INTEGER PRIMARY KEY,
    full_name    TEXT NOT NULL,
    group_number TEXT NOT NULL,
    CHECK (length(trim(full_name)) > 0),
    CHECK (length(trim(group_number)) > 0)
);

CREATE TABLE subjects (
    id   INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    CHECK (length(trim(name)) > 0)
);

CREATE TABLE lessons (
    id           INTEGER PRIMARY KEY,
    date         TEXT NOT NULL,
    discipline   TEXT NOT NULL,
    topic        TEXT NOT NULL,
    type         TEXT NOT NULL
                 CHECK (type IN ('lecture', 'seminar', 'laboratory')),
    group_number TEXT NOT NULL,
    teacher_id   INTEGER NOT NULL REFERENCES teachers(id)
);

CREATE TABLE attendance (
    student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE CASCADE,
    lesson_id  INTEGER NOT NULL REFERENCES lessons(id)  ON DELETE CASCADE,
    status     TEXT NOT NULL
               CHECK (status IN ('present', 'absent_excused', 'absent_unexcused')),
    PRIMARY KEY (student_id, lesson_id)
);
```

Индексы: `idx_students_group`, `idx_lessons_group`, `idx_lessons_teacher`,
`idx_attendance_lesson`, `idx_subjects_name` (уникальный индекс по названию
предмета).

### Что демонстрирует работа с СУБД

- **Параметризованные запросы** (`prepare` + `bindValue`) — защита от SQL-инъекций.
- **Транзакция** при сохранении: при ошибке выполняется `rollback`, и база
  не остаётся в частично обновлённом состоянии.
- **Внешние ключи** (`PRAGMA foreign_keys = ON`) и `ON DELETE CASCADE`.
- **Составной первичный ключ** не позволяет поставить две отметки одному
  студенту на одно занятие.
- **CHECK-ограничения** дублируют проверку типов и статусов на уровне СУБД.
- **Индексы** ускоряют выборки по группе, дате и преподавателю.
- **Проверка целостности при загрузке**: `DatabaseManager::load()` проверяет
  ссылки, дубликаты и соответствие групп.

### Первый запуск и импорт CSV

Если `data/attendance.db` отсутствует, но в каталоге `data` (или указанном
через `--csv-dir`) есть CSV-файлы консольной версии, они автоматически
импортируются в SQLite. Дальше приложение работает только с базой.

В репозитории база не хранится: файл `data/attendance.db` создаётся при
первом запуске и заполняется вашими данными. Демонстрационные CSV лежат в
`data/demo`, их можно импортировать при первом старте:

```powershell
.\build-gui\attendance_gui.exe --database data\attendance.db --csv-dir data\demo
```

На скриншотах в `docs/screenshots` показаны именно демонстрационные данные.

### Расписание с сайта НГУ

Расписание 2 курса ИИР берётся с `table.nsu.ru`. Скрипт разбирает страницы
групп (`/group/<номер>`) и сохраняет в базу:

- предметы — полные названия из атрибута `title` карточки пары;
- преподавателей — ФИО со страницы `/teacher/<id>`;
- занятия — дата, предмет, тип и преподаватель (тема не заполняется).

Учитывается чётность недели: пары с пометкой «Чётная»/«Нечётная» попадают
только в соответствующую неделю, остальные — в каждую.

## ООП и паттерны

### Инкапсуляция

Все поля доменных классов `private`. Доступ — через геттеры и сеттеры.
Сеттеры вызывают валидаторы и выбрасывают `ValidationException`:

- ФИО — длина, допустимые символы, наличие буквы;
- номер группы — длина и допустимые символы;
- дата — формат `YYYY-MM-DD`, существование дня, високосный год;
- ID — положительное число;
- тип занятия и статус — только допустимые значения.

Идентификаторы неизменяемы, чтобы не ломать ключи `std::map` и SQLite.

### Наследование

`Person` хранит общие поля `id_`, `fullName_` и виртуальный интерфейс.
`Student` добавляет группу, `Teacher` — кафедру и должность. Общая валидация
и базовый вывод не дублируются.

### Полиморфизм

В `Person` объявлены чисто виртуальные `getRole()`, `getRoleRu()` и
виртуальный `printInfo()`. В демо-сценарии объекты хранятся в
`std::vector<std::shared_ptr<Person>>`, и вызов `printInfo()` выбирает
реализацию по фактическому типу.

### Singleton — `DatabaseManager`

Закрытый конструктор, статический `getInstance()`, Meyers singleton.
Единая точка доступа к коллекциям и бизнес-операциям.

### Factory Method — `IEntityFactory`

`EducationalEntityFactory::createStudent/createTeacher/createLesson`
инкапсулируют создание и валидацию объектов. `DatabaseManager` не вызывает
конструкторы напрямую.

### Strategy — отчёты

`IReportStrategy::generate()` с реализациями `StudentReportStrategy`,
`GroupReportStrategy`, `LessonReportStrategy`. Консольная версия строит
текстовые отчёты через эти стратегии. Графическая версия использует те же
агрегаты (`ReportUtils`) и рисует таблицы.

### Абстракция хранения

`IDataStorage` задаёт `exists/load/save`. `CsvDataStorage` и
`SqliteDataStorage` — взаимозаменяемые реализации. Благодаря этому:

- консольная версия работает с CSV без зависимости от Qt;
- графическая версия работает с SQLite;
- старые CSV-данные импортируются в базу;
- при необходимости можно добавить PostgreSQL (`QPSQL`) или JSON.

## Структура проекта

```text
include/
  core/        Exceptions, TextUtils, DateUtils, Validators
  domain/      Person, Student, Teacher, Subject, Lesson, AttendanceRecord, Enums
  factory/     IEntityFactory, EducationalEntityFactory
  storage/     DatabaseSnapshot, IDataStorage, CsvDataStorage, SqliteDataStorage
  database/    DatabaseManager
  report/      ReportStrategy, ReportUtils, ReportStrategies
  ui/          ConsoleApplication, DemoScenario
  gui/         MainWindow, страницы, сетка, диалоги, тема, виджеты
src/
  ...          реализации
  main.cpp     консольная точка входа
  gui/main_gui.cpp  графическая точка входа
docs/
  screenshots/ снимки интерфейса
data/
  attendance.db  база SQLite
  demo/*.csv     демонстрационные CSV
CMakeLists.txt
build.bat        сборка консольной версии через g++
build_gui.bat    сборка через CMake (CLI + GUI)
```

## Сборка

### Требования

- Компилятор с поддержкой C++17 (GCC 11+ или MSVC 2019+);
- CMake 3.21+;
- Qt 6 с модулями Widgets и Sql.

В этом проекте использован MSYS2/MinGW-w64:

```powershell
C:\msys64\usr\bin\pacman.exe -S --needed `
  mingw-w64-x86_64-qt6-base `
  mingw-w64-x86_64-cmake `
  mingw-w64-x86_64-ninja
```

### Сборка GUI и CLI

```powershell
cmake -S . -B build-gui -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH=C:/msys64/mingw64

cmake --build build-gui
```

Или просто:

```powershell
.\build_gui.bat
```

Результат:

```text
build-gui\attendance.exe       консольная версия
build-gui\attendance_gui.exe   графическая версия
```

### Сборка только консольной версии

```powershell
.\build.bat
```

или вручную:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude `
    src\main.cpp src\core\TextUtils.cpp src\core\DateUtils.cpp `
    src\core\Validators.cpp src\domain\Enums.cpp src\domain\Person.cpp `
    src\domain\Student.cpp src\domain\Teacher.cpp src\domain\Lesson.cpp `
    src\domain\AttendanceRecord.cpp src\factory\EducationalEntityFactory.cpp `
    src\storage\CsvDataStorage.cpp src\database\DatabaseManager.cpp `
    src\report\ReportUtils.cpp src\report\ReportStrategies.cpp `
    src\ui\ConsoleApplication.cpp src\ui\DemoScenario.cpp `
    -o build\attendance.exe
```

### Копирование библиотек Qt

Чтобы `attendance_gui.exe` запускался без MSYS2 в `PATH`:

```powershell
cmake --build build-gui --target deploy_gui
```

или вручную:

```powershell
C:\msys64\mingw64\bin\windeployqt.exe build-gui\attendance_gui.exe
```

## Запуск

```powershell
# Графическая версия, база data\attendance.db
build-gui\attendance_gui.exe

# Своя база
build-gui\attendance_gui.exe --database data\group.db

# Импорт CSV при первом запуске
build-gui\attendance_gui.exe --database data\new.db --csv-dir data\demo

# Сохранить снимки страниц и выйти (используется для проверки интерфейса)
build-gui\attendance_gui.exe --screenshot docs\screenshots

# Справка
build-gui\attendance_gui.exe --help
```

## Работа с интерфейсом

### Посещаемость занятий

1. Выберите группу и предмет (или «Все предметы»).
2. Нажмите на цветной квадрат, чтобы сменить статус:
   не отмечен → присутствовал → отсутствовал (неуваж.) →
   отсутствовал (уваж.) → не отмечен.
3. Правый клик открывает меню с явным выбором статуса и снятием отметки.
4. Кнопка «Архив» показывает только занятия до сегодняшнего дня.
5. «Отметить всех присутствующими» заполняет пустые ячейки.

### Создание посещаемости

1. Нажмите «Создать посещаемость».
2. Заполните предмет, группу, тип, преподавателя, дату и тему.
   Тему можно оставить пустой — занятие всё равно создастся.
3. «Отправить» — занятие появится в журнале, фильтр переключится на него.
4. «Импорт с расписания занятий» создаёт серию занятий:
   день недели, дата начала, количество недель.

### Отчёты

- «По студенту» — выбор студента и периода, карточки статистики и таблица занятий.
- «По группе» — таблица по студентам с процентами и итогами.
- «По занятию» — список студентов и статусов, данные о предмете и преподавателе.
- «По предмету» — предмет и группа: посещения и пропуски по каждому студенту.
- «Ведомость» — группа и период: таблица по предметам, только неуважительные
  пропуски, итог по студенту и процент посещаемости.
- «Экспорт в Excel» на вкладке «Ведомость» сохраняет бланк ведомости:
  заголовок с периодом, блок группы, повёрнутые названия предметов,
  под каждым предметом «кол-во пропусков» и «Оценка», рамки как в бланке.
- «Экспорт в Excel» сохраняет текущую таблицу в .xlsx с шириной столбцов.

## Консольная версия

Полностью сохранена и использует CSV-файлы:

```powershell
build-gui\attendance.exe
build-gui\attendance.exe --demo
build-gui\attendance.exe --data-dir data\demo
```

Формат CSV:

```csv
# students.csv
id;full_name;group_number
1;Смирнов Алексей Игоревич;БИ-21

# teachers.csv
id;full_name;department;position

# subjects.csv
id;name
1;Основы ООП

# lessons.csv
id;date;discipline;topic;type;group_number;teacher_id

# attendance.csv
student_id;lesson_id;status
```

Типы: `lecture`, `seminar`, `laboratory`.
Статусы: `present`, `absent_excused`, `absent_unexcused`.

## Бизнес-правила

- Отметку можно поставить только студенту той группы, для которой проводится занятие.
- Повторная отметка обновляет статус, а не создаёт дубликат.
- При удалении студента удаляются его отметки.
- При удалении занятия удаляются отметки по нему.
- Преподавателя, назначенного на занятие, удалить нельзя.
- Предмет нельзя удалить, если он используется в занятии.
- При переименовании предмета названия обновляются в существующих занятиях.
- При изменении группы студента или занятия проверяется, что существующие
  отметки остаются корректными.
- При загрузке проверяется ссылочная целостность.
- Процент посещаемости = `присутствовал / всего занятий × 100 %`;
  неотмеченные занятия входят в общее количество.
- Тема занятия может быть пустой; в таблицах она показывается как «—».

## Ограничения и развитие

- Сохранение выполняется целым снимком в транзакции. Для курсового объёма
  данных это быстро и просто; при росте базы стоит перейти на инкрементальные
  `INSERT/UPDATE/DELETE` или слой репозиториев.
- Аутентификации нет: приложение рассчитано на одного пользователя.
- Модель занятия содержит дату, но не время; при необходимости поле `time`
  добавляется в `Lesson`, CSV и SQLite-схему.
- Благодаря `IDataStorage` и наличию драйвера `QPSQL` в Qt проект можно
  перевести на PostgreSQL заменой одной реализации хранилища.
