const THEORY = [
{
id:'t1', tag:'Старт', title:'Проект за 60 секунд',
html:`
<p class="lead"><b>«Система учёта посещаемости учебных занятий»</b> — настольное приложение на <b>C++17</b>. Интерфейс — <b>Qt 6 Widgets</b>, данные хранятся в <b>SQLite</b> (модуль Qt Sql, драйвер QSQLITE). Пользователь ведёт справочники (студенты, преподаватели, предметы, занятия), отмечает посещаемость в журнале, смотрит отчёт по группе и выгружает его в Excel (<span class="ic">.xlsx</span>).</p>
<h4>Короткий ответ «что это за проект»</h4>
<p>Мы сделали CRUD-приложение для учёта посещаемости: четыре справочника, журнал «студенты × занятия», один отчёт по посещаемости группы и собственный экспорт в <span class="ic">.xlsx</span>. Код разделён на слои, используются паттерны Singleton и Strategy, четыре признака ООП видны в модели, хранилище и отчёте.</p>

<h4>Стек и инструменты</h4>
<div class="grid g3">
  <div class="card" style="padding:12px 14px;box-shadow:none"><b>C++17</b><br><span class="small muted">стандарт языка, <span class="ic">std::function</span>, шаблоны, <span class="ic">auto</span>, structured bindings</span></div>
  <div class="card" style="padding:12px 14px;box-shadow:none"><b>Qt 6 Widgets</b><br><span class="small muted">окна, кнопки, таблицы, диалоги, сигналы и слоты</span></div>
  <div class="card" style="padding:12px 14px;box-shadow:none"><b>SQLite (Qt Sql)</b><br><span class="small muted">файл <span class="ic">data/attendance.db</span>, запросы через <span class="ic">QSqlQuery</span></span></div>
  <div class="card" style="padding:12px 14px;box-shadow:none"><b>CMake + Ninja</b><br><span class="small muted">сборка через <span class="ic">build_gui.bat</span>, компилятор MSYS2 MinGW-w64</span></div>
  <div class="card" style="padding:12px 14px;box-shadow:none"><b>Google Test</b><br><span class="small muted">автотесты <span class="ic">test_core</span>, <span class="ic">test_database</span>, <span class="ic">test_export</span></span></div>
  <div class="card" style="padding:12px 14px;box-shadow:none"><b>Doxygen + PlantUML</b><br><span class="small muted">документация и UML-диаграмма классов</span></div>
</div>

<h4>Четыре слоя (папки проекта)</h4>
<div class="arch">
  <div class="arch-layer"><span class="tag" style="color:#2f6feb">GUI · src/gui</span><h5>Интерфейс</h5><p><b>MainWindow</b>, <b>AttendancePage</b>, <b>CrudPage</b>, <b>ReportPage</b>, <b>Forms</b>, <b>ComboSearch</b>, <b>Theme</b>, <b>Xlsx</b>. Только показывает данные и реагирует на действия.</p></div>
  <div class="arch-layer"><span class="tag" style="color:#6d4bd8">REPORT · src/report</span><h5>Бизнес-логика отчёта</h5><p><b>IReportStrategy</b>, <b>GroupReportStrategy</b>, <b>buildGroupReport</b>, <b>AttendanceStats</b>, <b>GroupReport</b>. Считает проценты, не знает про виджеты.</p></div>
  <div class="arch-layer"><span class="tag" style="color:#c98a00">DATABASE · src/database</span><h5>Хранилище (Singleton)</h5><p><b>Database</b>: данные в памяти + SQLite. <b>open / load / persist</b>, CRUD-методы, валидация, <b>lastError</b>. Единственный, кто пишет SQL.</p></div>
  <div class="arch-layer"><span class="tag" style="color:#3fa34d">DOMAIN · src/domain</span><h5>Модель предметной области</h5><p><b>Person</b> → <b>Student</b>, <b>Teacher</b>; <b>Subject</b>, <b>Lesson</b>; <b>enum class</b> <b>LessonType</b>, <b>AttendanceStatus</b> и функции преобразования в строки.</p></div>
  <div class="arch-arrow">⬇ Стрелки зависимостей направлены вниз: GUI вызывает report и Database, Database использует domain. Обратных связей нет.</div>
</div>

<h4>Главная идея хранения</h4>
<div class="callout info"><b>Источник истины — память.</b> При старте <span class="ic">Database::open()</span> читает SQLite в векторы и <span class="ic">QMap</span> (<span class="ic">load()</span>). Любое изменение сначала меняет данные в памяти, затем <span class="ic">persist()</span> в транзакции полностью перезаписывает таблицы в SQLite. После этого <span class="ic">MainWindow::refreshAll()</span> перерисовывает страницы.</div>
<div class="flow">
  <span class="f-step">main()</span><span class="f-arr">→</span>
  <span class="f-step">Database::instance().open(path)</span><span class="f-arr">→</span>
  <span class="f-step">load(): SQLite → память</span><span class="f-arr">→</span>
  <span class="f-step">MainWindow</span><span class="f-arr">→</span>
  <span class="f-step">действие пользователя</span><span class="f-arr">→</span>
  <span class="f-step">метод Database</span><span class="f-arr">→</span>
  <span class="f-step">persist(): память → SQLite</span><span class="f-arr">→</span>
  <span class="f-step">refreshAll()</span>
</div>

<div class="say"><b>Как сказать преподу:</b> «Проект построен по слоям. Модель предметной области не зависит от интерфейса, доступ к данным идёт только через класс Database (Singleton), который держит данные в памяти и после каждого изменения сохраняет их в SQLite. Логика отчёта вынесена в отдельный слой и оформлена паттерном Стратегия, а интерфейс только вызывает эти классы и показывает результат».</div>
<div class="btnrow"><button class="btn btn-sm" data-goto-sandbox="attendance">🖱️ Посмотреть, как это работает в тренажёре кнопок</button></div>
<p class="hint-note">Файлов в проекте немного: 11 заголовков в <span class="ic">include/</span>, 9 файлов реализации в <span class="ic">src/</span> и 3 файла тестов. Всего около 2000 строк вместе с тестами.</p>
`
},
{
id:'t2', tag:'Ядро', title:'4 признака ООП — где именно в коде',
html:`
<p class="lead">На защите почти наверняка попросят назвать четыре признака ООП и показать их в своём коде. Вот формулировки и конкретные места, которые можно открыть и показать.</p>

<div class="pillar check-enc">
<h4>1. Инкапсуляция — «данные и методы вместе, внутренности спрятаны»</h4>
<p>Объединение состояния и поведения в одном классе плюс ограничение доступа к внутреннему устройству. Внешний код взаимодействует только через публичный интерфейс.</p>
<ul>
  <li><b>Database</b> (<span class="ic">Database.h</span>): все данные — <span class="ic">private</span>: <span class="ic">students_</span>, <span class="ic">teachers_</span>, <span class="ic">subjects_</span>, <span class="ic">lessons_</span>, <span class="ic">attendance_</span>, <span class="ic">error_</span>. Наружу — методы (<span class="ic">addStudent</span>, <span class="ic">setAttendance</span>, <span class="ic">hasAttendance</span>, <span class="ic">lastError</span>) и <b>const-геттеры</b>, возвращающие <b>константные ссылки</b> — снаружи вектор изменить нельзя.</li>
  <li>Там же: конструктор <b>private</b>, копирование запрещено: <span class="ic">Database(const Database&amp;) = delete; Database&amp; operator=(const Database&amp;) = delete;</span>.</li>
  <li><b>CrudPage</b> прячет <span class="ic">table_</span>, <span class="ic">ids_</span>, <span class="ic">selectedId()</span>. Наружу — <span class="ic">setRows()</span> и три <span class="ic">std::function</span>-колбэка (<span class="ic">onAdd</span>, <span class="ic">onEdit</span>, <span class="ic">onRemove</span>). MainWindow не знает, как устроена таблица внутри.</li>
  <li><b>ZipWriter</b> в <span class="ic">Xlsx.cpp</span>: прячет <span class="ic">QFile file_</span> и <span class="ic">entries_</span>, наружу — <span class="ic">isOpen()</span>, <span class="ic">addFile()</span>, <span class="ic">finish()</span>. Вспомогательные <span class="ic">crc32</span>, <span class="ic">put16</span>, <span class="ic">put32</span>, <span class="ic">escapeXml</span> лежат в анонимном <span class="ic">namespace</span> — видны только внутри файла.</li>
  <li><b>AttendancePage</b>: <span class="ic">students_</span> и <span class="ic">lessons_</span> — приватный кэш для отрисовки таблицы; <span class="ic">paintCell</span> и <span class="ic">onCellClicked</span> — private.</li>
</ul>
<div class="say"><b>Формулировка:</b> «Инкапсуляция — это сокрытие реализации за публичным интерфейсом. Например, класс Database хранит свои контейнеры в private-полях и не даёт их менять снаружи, а копирование объекта вообще запрещено, чтобы единственный экземпляр нельзя было размножить».</div>
</div>

<div class="pillar check-inh">
<h4>2. Наследование — «дочерний класс получает поля родителя и расширяет их»</h4>
<ul>
  <li><b>Student : Person</b> — наследует <span class="ic">id</span> и <span class="ic">fullName</span>, добавляет <span class="ic">group</span>.</li>
  <li><b>Teacher : Person</b> — наследует <span class="ic">id</span> и <span class="ic">fullName</span>, добавляет <span class="ic">department</span> и <span class="ic">position</span>.</li>
  <li><b>GroupReportStrategy : public IReportStrategy</b> — реализует абстрактный интерфейс, переопределяет <span class="ic">generate(...) const override</span>.</li>
  <li>Наследование от Qt: <span class="ic">MainWindow : QMainWindow</span>; <span class="ic">AttendancePage</span>, <span class="ic">CrudPage</span>, <span class="ic">ReportPage</span> : <span class="ic">QWidget</span>. Это даёт готовое окно/виджет, отрисовку, обработку событий и сигналы.</li>
</ul>
<div class="callout ok"><b>Зачем Person?</b> Чтобы не дублировать общие поля <span class="ic">id</span> и <span class="ic">fullName</span> в Student и Teacher. Отношение «студент — это человек», «преподаватель — это человек» (is-a). Множественного наследования в проекте нет.</div>
<div class="say"><b>Формулировка:</b> «Наследование использовано в доменной модели: Student и Teacher — наследники Person — и при реализации интерфейса стратегии. Также все страницы наследуются от QWidget, а главное окно — от QMainWindow, чтобы встроиться в Qt».</div>
</div>

<div class="pillar check-pol">
<h4>3. Полиморфизм — «один интерфейс — разное поведение»</h4>
<p>В проекте есть оба вида полиморфизма.</p>
<p><b>Динамический (время выполнения) — виртуальные функции.</b> В <span class="ic">GroupReport.h</span>:</p>
<pre class="code"><span class="k">class</span> <span class="t">IReportStrategy</span> {
<span class="k">public</span>:
    virtual ~IReportStrategy() = default;
    virtual GroupReport generate(<span class="k">const</span> Database&amp; database,
                                 <span class="k">const</span> QString&amp; group) <span class="k">const</span> = 0;
};</pre>
<ul>
  <li><span class="ic">= 0</span> — чисто виртуальная функция, <span class="ic">IReportStrategy</span> — абстрактный класс, его объект создать нельзя.</li>
  <li><span class="ic">ReportPage</span> хранит <span class="ic">std::unique_ptr&lt;IReportStrategy&gt; strategy_</span> (в конструкторе <span class="ic">std::make_unique&lt;GroupReportStrategy&gt;()</span>) и вызывает <span class="ic">strategy_-&gt;generate(database_, group)</span>. Какой именно <span class="ic">generate</span> выполнить, решается во время выполнения по реальному типу объекта.</li>
  <li>Чтобы добавить новый отчёт, достаточно написать новый класс-стратегию и подставить его в <span class="ic">ReportPage</span> — код страницы не меняется.</li>
  <li><span class="ic">virtual ~IReportStrategy()</span> нужен, чтобы удаление через указатель на базовый класс (<span class="ic">unique_ptr</span>) вызвало деструктор наследника. <span class="ic">override</span> заставляет компилятор проверить совпадение подписи.</li>
</ul>
<p><b>Статический (время компиляции) — перегрузка и шаблоны.</b></p>
<ul>
  <li>Перегрузки функций: <span class="ic">toString(LessonType)</span> и <span class="ic">toString(AttendanceStatus)</span>, <span class="ic">toRussian(...)</span> для обоих перечислений.</li>
  <li>Шаблонные функции в <span class="ic">Database.cpp</span>: <span class="ic">nextId&lt;T&gt;</span>, <span class="ic">findById&lt;T&gt;</span> (две перегрузки: с const и без), <span class="ic">saveRows&lt;T, Binder&gt;</span> — один код для разных типов.</li>
  <li>В Qt — <span class="ic">qobject_cast&lt;QComboBox*&gt;</span> (динамическое приведение типа) и вызовы через сигналы/слоты.</li>
</ul>
<div class="say"><b>Формулировка:</b> «Динамический полиморфизм — стратегия отчёта: ReportPage работает с указателем на абстрактный IReportStrategy и вызывает виртуальный generate. Статический — перегрузки toString/toRussian и шаблонные функции nextId и findById».</div>
</div>

<div class="pillar check-abs">
<h4>4. Абстракция — «выделяем существенное, скрываем конкретику»</h4>
<p>Абстракция отвечает на вопрос <b>«что»</b>, а инкапсуляция — на вопрос <b>«как это спрятано»</b>.</p>
<ul>
  <li><b>IReportStrategy</b> — абстракция «построить отчёт по группе»: есть только имя операции и результат, без алгоритма.</li>
  <li><b>Database</b> — абстракция хранилища. Интерфейс вызывает <span class="ic">database_.addStudent(...)</span> и не знает о <span class="ic">QSqlQuery</span>, SQL, транзакциях. Весь SQL заперт в <span class="ic">Database.cpp</span>.</li>
  <li>Доменные сущности <b>Student</b>, <b>Teacher</b>, <b>Subject</b>, <b>Lesson</b> — абстракции реальных объектов; <b>enum class AttendanceStatus</b> — абстракция трёх состояний вместо «сырых» строк.</li>
  <li><b>runForm</b> — абстракция «любой диалог ввода»: вызывающий описывает поля структурой <b>FormField</b>, а не создаёт виджеты вручную. <b>CrudPage</b> — одна абстрактная страница справочника, используемая 4 раза с разными названиями, колонками и колбэками.</li>
  <li><b>GroupReport / AttendanceStats</b> — абстрактный результат отчёта, не привязанный к таблице на экране.</li>
</ul>
<div class="say"><b>Формулировка:</b> «Абстракция — это когда мы работаем с понятием, а не с деталями. Например, ReportPage не знает, как считается отчёт, — он вызывает IReportStrategy::generate; графа интерфейса не знает, как устроена база, — она пользуется методами Database».</div>
</div>

<div class="callout warn"><b>Не перепутайте на защите:</b> наследование — это механизм (is-a), полиморфизм — это возможность вызывать переопределённый метод через базовый интерфейс, инкапсуляция — сокрытие состояния, абстракция — модель без лишних деталей. Все четыре опираются друг на друга, но это разные вещи.</div>
`
},
{
id:'t3', tag:'Ядро', title:'Паттерны проектирования в проекте',
html:`
<p class="lead">Пять паттернов можно показать прямо в коде. Остальные вещи в проекте — идиомы C++ и Qt (RAII, колбэки, композиция), о них тоже полезно знать.</p>

<h4><span class="badge b-green">Singleton</span> Одиночка — класс Database</h4>
<p>Гарантирует, что у класса есть ровно один экземпляр, и даёт к нему глобальную точку доступа.</p>
<pre class="code"><span class="comment">// Database.h</span>
<span class="k">static</span> Database&amp; instance();
Database(<span class="k">const</span> Database&amp;) = <span class="k">delete</span>;
Database&amp; operator=(<span class="k">const</span> Database&amp;) = <span class="k">delete</span>;
<span class="k">private</span>:
    Database() = <span class="k">default</span>;

<span class="comment">// Database.cpp — Meyers singleton</span>
Database&amp; Database::instance() {
    <span class="k">static</span> Database database;
    <span class="k">return</span> database;
}</pre>
<ul>
  <li>Локальная статическая переменная создаётся <b>при первом вызове</b> и живёт до конца программы. С C++11 её инициализация потокобезопасна.</li>
  <li>Конструктор закрыт, копирование удалено — второй объект создать нельзя.</li>
  <li>Зачем: одно хранилище в памяти, к которому обращаются MainWindow, AttendancePage и ReportPage. В тестах один и тот же экземпляр переоткрывается через <span class="ic">open()</span> с временным файлом.</li>
</ul>

<h4><span class="badge b-violet">Strategy</span> Стратегия — отчёт</h4>
<ul>
  <li><b>Стратегия (интерфейс):</b> <span class="ic">IReportStrategy</span> с чисто виртуальным <span class="ic">generate(database, group)</span>.</li>
  <li><b>Конкретная стратегия:</b> <span class="ic">GroupReportStrategy</span> — вызывает <span class="ic">buildGroupReport</span>.</li>
  <li><b>Контекст:</b> <span class="ic">ReportPage</span>, поле <span class="ic">std::unique_ptr&lt;IReportStrategy&gt; strategy_</span>.</li>
  <li>Клиент не зависит от алгоритма: сегодня это «посещаемость всех студентов группы», завтра можно добавить «отчёт по предмету» или «отчёт по студенту» — ReportPage не изменится.</li>
</ul>

<h4><span class="badge b-blue">Facade / Repository</span> Фасад — класс Database</h4>
<p><span class="ic">Database</span> даёт простой интерфейс (<span class="ic">addStudent</span>, <span class="ic">setAttendance</span>, <span class="ic">groups</span>, <span class="ic">student(id)</span>…) к сложной подсистеме Qt Sql: <span class="ic">QSqlDatabase</span>, <span class="ic">QSqlQuery</span>, подготовленные запросы, транзакции, <span class="ic">PRAGMA foreign_keys</span>, миграция таблицы. Интерфейс не знает ни одного SQL-запроса. По назначению это ещё и репозиторий — единая точка доступа к коллекциям доменных объектов.</p>

<h4><span class="badge b-amber">Observer</span> Наблюдатель — сигналы и слоты Qt</h4>
<pre class="code">connect(createLessonButton, &amp;QPushButton::clicked, <span class="k">this</span>, [<span class="k">this</span>]() {
    <span class="k">if</span> (onCreateLesson) onCreateLesson();
});
connect(table_, &amp;QTableWidget::cellClicked, <span class="k">this</span>, &amp;AttendancePage::onCellClicked);
connect(groupBox_, &amp;QComboBox::currentIndexChanged, <span class="k">this</span>, [<span class="k">this</span>](<span class="k">int</span>) { refresh(); });</pre>
<p>Кнопка (издатель) не знает, кто её слушает; она лишь испускает сигнал <span class="ic">clicked</span>. Слушатели подписываются через <span class="ic">connect</span>. Используются сигналы <span class="ic">clicked</span>, <span class="ic">currentIndexChanged</span>, <span class="ic">cellClicked</span>, <span class="ic">doubleClicked</span>, <span class="ic">editingFinished</span>, <span class="ic">activated</span>, <span class="ic">accepted/rejected</span>.</p>

<h4><span class="badge b-gray">Command</span> Команда (упрощённо) — колбэки CrudPage</h4>
<p><span class="ic">CrudPage</span> — переиспользуемая страница: она не знает, что делать при нажатии кнопок, а хранит <span class="ic">std::function&lt;void()&gt; onAdd</span>, <span class="ic">std::function&lt;void(int)&gt; onEdit</span>, <span class="ic">onRemove</span>. <span class="ic">MainWindow</span> в <span class="ic">connectCrudPages()</span> назначает туда лямбды-команды. Действие инкапсулировано в объекте-функции и подставляется извне.</p>

<h4><span class="badge b-green">RAII</span> Ресурс живёт, пока жив объект</h4>
<p>Это не классический паттерн GoF, а важная идиома C++: захват ресурса в конструкторе и освобождение в деструкторе.</p>
<ul>
  <li><span class="ic">QSignalBlocker</span> в <span class="ic">AttendancePage::refresh()</span>, <span class="ic">showGroup()</span>, <span class="ic">updateTable()</span>: блокирует сигналы <span class="ic">QComboBox</span>/<span class="ic">QTableWidget</span> на время перезаполнения и сам разблокирует их в деструкторе — даже при выходе по <span class="ic">return</span>.</li>
  <li><span class="ic">std::unique_ptr&lt;IReportStrategy&gt;</span> владеет стратегией; <span class="ic">QFile</span> в <span class="ic">ZipWriter</span> закрывается в деструкторе; <span class="ic">QDialog dialog</span> создаётся на стеке.</li>
</ul>

<h4>Дополнительно: идиомы и принципы</h4>
<ul>
  <li><b>Non-copyable</b>: запрет копирования Database через <span class="ic">= delete</span>.</li>
  <li><b>Композиция вместо наследования</b>: MainWindow <i>содержит</i> страницы в <span class="ic">QStackedWidget</span>, ReportPage <i>содержит</i> стратегию. Наследование — только для настоящих is-a связей.</li>
  <li><b>Слоистая архитектура</b>: domain → database → report → gui, зависимости направлены вниз.</li>
  <li><b>Value-объекты / DTO</b>: <span class="ic">FormField</span>, <span class="ic">GroupReport</span>, <span class="ic">GroupReportRow</span>, <span class="ic">AttendanceStats</span> — простые структуры для передачи данных между слоями.</li>
  <li><b>Шаблонные функции</b> <span class="ic">nextId</span>, <span class="ic">findById</span>, <span class="ic">saveRows</span> — обобщённое программирование.</li>
</ul>
<div class="say"><b>Как сказать преподу:</b> «Основные паттерны — Singleton для хранилища и Strategy для отчёта. Плюс Database выполняет роль фасада над SQLite, а сигналы-слоты Qt — это классический Наблюдатель. Внутри используется RAII: QSignalBlocker и unique_ptr».</div>
`
},
{
id:'t4', tag:'GUI', title:'Каждая кнопка: что происходит по шагам',
html:`
<p class="lead">Это краткая карта. Самую наглядную версию с живыми кликами и цепочками вызовов смотри в разделе <b>«Тренажёр кнопок»</b>.</p>

<h4>Боковое меню (6 кнопок)</h4>
<p>Кнопки создаются в цикле в конструкторе <span class="ic">MainWindow</span>: <span class="ic">QPushButton("Посещаемость")</span> … <span class="ic">QPushButton("Отчёт")</span>, <span class="ic">setObjectName("Nav")</span>, <span class="ic">setCheckable(true)</span>. Порядок кнопок совпадает с порядком страниц в <span class="ic">QStackedWidget</span>: Посещаемость → Студенты → Преподаватели → Предметы → Занятия → Отчёт.</p>
<pre class="code">connect(button, &amp;QPushButton::clicked, <span class="k">this</span>, [<span class="k">this</span>, index]() {
    refreshAll();                      <span class="comment">// 1. перечитать данные во все страницы</span>
    stack_-&gt;setCurrentIndex(index);    <span class="comment">// 2. показать нужную страницу</span>
    <span class="k">for</span> (<span class="k">int</span> other = 0; other &lt; navButtons_.size(); ++other)
        navButtons_[other]-&gt;setChecked(other == index); <span class="comment">// 3. подсветить кнопку</span>
});</pre>
<div class="btnrow"><button class="btn btn-sm" data-goto-sandbox="attendance">🖱️ Показать в тренажёре</button></div>

<h4>Кнопка «Создать занятие» (страница «Посещаемость»)</h4>
<ol>
  <li>Сигнал <span class="ic">clicked</span> → лямбда <span class="ic">if (onCreateLesson) onCreateLesson();</span></li>
  <li><span class="ic">onCreateLesson</span> назначен в MainWindow: <span class="ic">[this]() { addLesson(true); }</span>.</li>
  <li><span class="ic">MainWindow::addLesson(true)</span> проверяет, что есть предметы, преподаватели и группы (иначе <span class="ic">QMessageBox::information</span> «Недостаточно данных»).</li>
  <li><span class="ic">lessonFields(database_, nullptr)</span> создаёт 6 полей <span class="ic">FormField</span>: Дата, Предмет, Тема, Тип, Группа, Преподаватель.</li>
  <li><span class="ic">runForm(this, "Новое занятие", f)</span> показывает модальный <span class="ic">QDialog</span>. Отмена → выход.</li>
  <li><span class="ic">lessonTypeFromString(f[3].value)</span> превращает строку в <span class="ic">LessonType</span>.</li>
  <li><span class="ic">database_.addLesson(...)</span>: проверка даты/полей/преподавателя → добавление в вектор → <span class="ic">persist()</span>.</li>
  <li>Если занятие добавилось и <span class="ic">fromAttendance == true</span> — <span class="ic">attendance_-&gt;showGroup(последняя_группа)</span>: журнал переключается на группу нового занятия, фильтр предмета сбрасывается на «Все предметы».</li>
  <li><span class="ic">refreshAll()</span> — обновляются все страницы.</li>
</ol>

<h4>Фильтры журнала: «Группа» и «Предмет»</h4>
<ul>
  <li><b>Группа</b>: <span class="ic">currentIndexChanged</span> → <span class="ic">refresh()</span>. Он запоминает текущие группу и предмет через <span class="ic">comboValue</span>, под <span class="ic">QSignalBlocker</span> перезаполняет список групп из <span class="ic">database_.groups()</span>, затем перезаполняет список предметов (только встречающиеся у этой группы + «Все предметы»), восстанавливает выбор и вызывает <span class="ic">updateTable()</span>.</li>
  <li><b>Предмет</b>: <span class="ic">currentIndexChanged</span> → <span class="ic">updateTable()</span> — пересобирает матрицу «студенты × занятия» без полного refresh.</li>
</ul>

<h4>Клик по клетке журнала</h4>
<p><span class="ic">QTableWidget::cellClicked(row, column)</span> → <span class="ic">AttendancePage::onCellClicked(row, column)</span>. Столбец 0 — имена студентов, поэтому при <span class="ic">column &lt; 1</span> метод сразу выходит. Далее цикл статусов:</p>
<div class="flow">
  <span class="f-step" style="background:#fff">Пусто</span><span class="f-arr">→</span>
  <span class="f-step" style="background:#3fa34d;color:#fff">✓ Присутствовал</span><span class="f-arr">→</span>
  <span class="f-step" style="background:#d64545;color:#fff">Н Неуважительная</span><span class="f-arr">→</span>
  <span class="f-step" style="background:#d99a00;color:#fff">У Уважительная</span><span class="f-arr">→</span>
  <span class="f-step" style="background:#fff">Пусто (removeAttendance)</span>
</div>
<p class="small">Каждый переход вызывает <span class="ic">Database::setAttendance</span> или <span class="ic">removeAttendance</span> (оба делают <span class="ic">persist()</span>), затем <span class="ic">paintCell(row, column)</span> перекрашивает клетку и <span class="ic">updateSummary()</span> обновляет строку «Студентов: … Занятий: … Отмечено: …».</p>
<div class="btnrow"><button class="btn btn-sm" data-goto-sandbox="attendance">🖱️ Попробовать клики по клеткам</button></div>

<h4>Страница справочника (CrudPage): «Добавить», «Изменить», «Удалить», двойной клик</h4>
<ul>
  <li><b>«Добавить»</b> → <span class="ic">onAdd()</span> из MainWindow → поля формы → <span class="ic">runForm</span> → <span class="ic">database_.addСтудент/Teacher/Subject(...)</span> → <span class="ic">apply(ok)</span>. Если <span class="ic">ok == false</span>, показывается <span class="ic">QMessageBox::warning("Ошибка", database_.lastError())</span>.</li>
  <li><b>«Изменить»</b> и <b>двойной клик по строке</b> работают одинаково: обёртка <span class="ic">request</span> проверяет <span class="ic">selectedId()</span>; если строка не выбрана — <span class="ic">QMessageBox::information("Выберите строку в таблице.")</span>. Иначе <span class="ic">onEdit(id)</span> находит запись, заполняет форму её значениями, после сохранения вызывает <span class="ic">update...()</span>.</li>
  <li><b>«Удалить»</b> → <span class="ic">request(onRemove)</span> → <span class="ic">confirm("Удалить …?")</span> (<span class="ic">QMessageBox::question == Yes</span>) → <span class="ic">remove...()</span>. У студента и занятия предупреждение содержит «Все его отметки будут удалены».</li>
  <li><b>Выбор строки</b>: таблица в режиме <span class="ic">SelectRows + SingleSelection</span>; <span class="ic">selectedId()</span> берёт <span class="ic">table_-&gt;currentRow()</span> и возвращает <span class="ic">ids_[row]</span> — настоящий id записи, а не номер строки.</li>
</ul>
<div class="btnrow"><button class="btn btn-sm" data-goto-sandbox="students">🖱️ Потренировать CRUD-кнопки</button></div>

<h4>Страница «Отчёт»</h4>
<ul>
  <li><b>Список «Группа»</b>: <span class="ic">currentIndexChanged</span> → <span class="ic">buildReport()</span> → <span class="ic">strategy_-&gt;generate(database_, group)</span> → <span class="ic">buildGroupReport</span>. Таблица и сводка перерисовываются.</li>
  <li><b>«Экспорт в Excel»</b>: <span class="ic">exportXlsx()</span> → <span class="ic">exportTableXlsx(this, table_, "report_&lt;группа&gt;.xlsx")</span> → <span class="ic">QFileDialog::getSaveFileName</span> → <span class="ic">saveTableXlsx</span> → <span class="ic">ZipWriter</span> пишет 6 XML-файлов → сообщение «Отчёт сохранён: путь».</li>
</ul>
<div class="btnrow"><button class="btn btn-sm" data-goto-sandbox="report">🖱️ Посмотреть отчёт и экспорт</button></div>

<h4>Диалог формы: «Сохранить» / «Отмена»</h4>
<p><span class="ic">QDialogButtonBox(Save | Cancel)</span>: кнопкам заданы русские тексты «Сохранить» и «Отмена». Сигнал <span class="ic">accepted</span> подключён к <span class="ic">QDialog::accept</span>, <span class="ic">rejected</span> — к <span class="ic">reject</span>. <span class="ic">dialog.exec()</span> возвращает результат: если не <span class="ic">Accepted</span>, <span class="ic">runForm</span> возвращает <span class="ic">false</span>; иначе собирает значения обратно в <span class="ic">fields[i].value</span> (у списков — через <span class="ic">comboValue</span>, у текстовых полей — <span class="ic">text().trimmed()</span>) и возвращает <span class="ic">true</span>.</p>
`
},
{
id:'t5', tag:'GUI', title:'Журнал посещаемости: статусы, цвета, сортировка',
html:`
<p class="lead"><b>AttendancePage</b> — это матрица: строки — студенты выбранной группы, столбцы — занятия этой группы (отфильтрованные по предмету), ячейки — отметки.</p>
<h4>Как строится таблица (<span class="ic">updateTable()</span>)</h4>
<ul>
  <li>Из <span class="ic">database_.students()</span> берутся студенты, у которых <span class="ic">student.group == group</span>.</li>
  <li>Из <span class="ic">database_.lessons()</span> — занятия этой группы; если выбран предмет, остаются только <span class="ic">lesson.discipline == subject</span>.</li>
  <li>Занятия сортируются <span class="ic">std::sort</span> по дате, при равных датах — по <span class="ic">id</span>. Даты хранятся как строки <span class="ic">YYYY-MM-DD</span>, поэтому строковое сравнение совпадает с хронологическим.</li>
  <li>Если группы нет (<span class="ic">group.isEmpty()</span>) — 0 строк и 0 столбцов, сводка «Нет данных».</li>
  <li>Столбцов <span class="ic">lessons_.size() + 1</span>: нулевой — «Студент» (ширина 260), остальные по 120. Заголовок занятия — 3 строки: <span class="ic">dd.MM.yyyy</span>, предмет, тип по-русски.</li>
  <li>Таблица только для чтения: <span class="ic">NoEditTriggers</span>, <span class="ic">NoSelection</span>; вертикальные заголовки скрыты, высота строки 32, шапка 62.</li>
</ul>

<h4>Статусы и цвета (файл Theme.h)</h4>
<div class="tbl-wrap"><table class="tbl">
<tr><th>Состояние</th><th>Текст</th><th>Цвет фона</th><th>Подсказка (tooltip)</th><th>Значение в БД</th></tr>
<tr><td>Не отмечен (ключа нет в <span class="ic">attendance_</span>)</td><td>пусто</td><td><code>#FFFFFF</code></td><td>«Не отмечен»</td><td>записи нет</td></tr>
<tr><td>Присутствовал</td><td>✓</td><td><code>#3FA34D</code> (зелёный)</td><td>«Присутствовал»</td><td><span class="ic">present</span></td></tr>
<tr><td>Неуважительная причина</td><td>Н</td><td><code>#D64545</code> (красный)</td><td>«Отсутствовал (неуважительная причина)»</td><td><span class="ic">absent_unexcused</span></td></tr>
<tr><td>Уважительная причина</td><td>У</td><td><code>#D99A00</code> (янтарный)</td><td>«Отсутствовал (уважительная причина)»</td><td><span class="ic">absent_excused</span></td></tr>
</table></div>

<h4>Порядок переключения при клике</h4>
<div class="callout info">Пусто → <b>Present (✓)</b> → <b>AbsentUnexcused (Н)</b> → <b>AbsentExcused (У)</b> → пусто. Именно в таком порядке написаны ветки <span class="ic">switch</span> в <span class="ic">onCellClicked</span> — не по алфавиту и не «по смыслу», а как в коде. Если запомнить: <b>зелёный → красный → жёлтый → пусто</b>.</div>
<p>Почему так: первый клик по пустой клетке ставит «присутствовал» (самый частый случай), дальнейшие клики перебирают остальные варианты, а последний — снимает отметку через <span class="ic">removeAttendance</span>.</p>
<p>При каждом клике <span class="ic">paintCell</span> заново берёт статус из базы и настраивает <span class="ic">QTableWidgetItem</span>: текст, фон, цвет текста (белый), tooltip, выравнивание по центру.</p>

<h4>Сводка</h4>
<p><span class="ic">updateSummary()</span> двойным циклом проходит студентов и занятия и считает <span class="ic">marked</span> — сколько пар (студент, занятие) есть в <span class="ic">attendance_</span>. Выводит: <b>«Студентов: N   Занятий: M   Отмечено: K»</b>.</p>

<h4>Мелкие, но важные детали</h4>
<ul>
  <li>Таблица — это <span class="ic">QTableWidget</span>, то есть данные хранятся в самих ячейках (<span class="ic">QTableWidgetItem</span>), а не в отдельной модели, как в <span class="ic">QTableView</span>.</li>
  <li><span class="ic">students_</span> и <span class="ic">lessons_</span> — копии-кэши в <span class="ic">AttendancePage</span>, чтобы при клике по индексам <span class="ic">row/column</span> понимать, какой это студент и занятие. Формула: <span class="ic">lessons_[column - 1]</span>.</li>
  <li><span class="ic">QSignalBlocker blocker(table_)</span> в <span class="ic">updateTable</span> защищает от лишних сигналов при <span class="ic">clear()</span> и перезаполнении.</li>
</ul>
`
},
{
id:'t6', tag:'Данные', title:'Database и SQLite: схема, open, load, persist',
html:`
<p class="lead"><b>Database</b> — сердце проекта: Singleton, который хранит все данные в памяти и синхронизирует их с файлом SQLite.</p>

<h4>Контейнеры в памяти</h4>
<pre class="code">QVector&lt;Student&gt; students_;
QVector&lt;Teacher&gt; teachers_;
QVector&lt;Subject&gt; subjects_;
QVector&lt;Lesson&gt; lessons_;
QMap&lt;QPair&lt;int, int&gt;, AttendanceStatus&gt; attendance_; <span class="comment">// ключ: (studentId, lessonId)</span>
QString error_;                                       <span class="comment">// текст последней ошибки</span></pre>
<div class="callout info"><b>Ключевая мысль:</b> отсутствие ключа в <span class="ic">attendance_</span> и означает «не отмечен». Поэтому <span class="ic">hasAttendance</span> — это <span class="ic">attendance_.contains({studentId, lessonId})</span>. Метод <span class="ic">attendanceStatus</span> возвращает <span class="ic">attendance_.value(key, AttendanceStatus::Present)</span>, но все вызывающие сначала проверяют <span class="ic">hasAttendance</span>.</div>

<h4>Схема SQLite (5 таблиц + 3 индекса)</h4>
<div class="tbl-wrap"><table class="tbl">
<tr><th>Таблица</th><th>Столбцы</th><th>Смысл</th></tr>
<tr><td><b>students</b></td><td><code>id PK, full_name TEXT NOT NULL, group_number TEXT NOT NULL</code></td><td>Студенты. Столбец называется <span class="ic">group_number</span>, потому что <span class="ic">group</span> — ключевое слово SQL</td></tr>
<tr><td><b>teachers</b></td><td><code>id PK, full_name, department, position</code></td><td>Преподаватели</td></tr>
<tr><td><b>subjects</b></td><td><code>id PK, name</code></td><td>Справочник предметов</td></tr>
<tr><td><b>lessons</b></td><td><code>id PK, date, discipline, topic, type, group_number, teacher_id → teachers(id) ON DELETE SET NULL</code></td><td>Занятия. <span class="ic">discipline</span> хранит название предмета, а не id</td></tr>
<tr><td><b>attendance</b></td><td><code>student_id → students(id) ON DELETE CASCADE, lesson_id → lessons(id) ON DELETE CASCADE, status, PRIMARY KEY (student_id, lesson_id)</code></td><td>Отметки. Составной первичный ключ не даёт поставить две отметки одному студенту на одно занятие</td></tr>
</table></div>
<p class="small">Индексы: <span class="ic">idx_students_group(group_number)</span>, <span class="ic">idx_lessons_group(group_number, date)</span>, <span class="ic">idx_attendance_lesson(lesson_id)</span>. Все таблицы создаются через <span class="ic">CREATE TABLE IF NOT EXISTS</span>.</p>

<h4>open(path) — по шагам</h4>
<ol>
  <li>Если соединение с именем <span class="ic">"attendance"</span> уже есть — закрыть и удалить его (<span class="ic">QSqlDatabase::removeDatabase</span>). Это нужно тестам, которые переоткрывают базу.</li>
  <li>Создать каталог для файла (<span class="ic">QDir().mkpath</span>), если нужно.</li>
  <li><span class="ic">QSqlDatabase::addDatabase("QSQLITE", "attendance")</span>, задать имя файла, <span class="ic">open()</span>. Ошибка → <span class="ic">fail("Не удалось открыть базу данных: …")</span>.</li>
  <li><span class="ic">PRAGMA foreign_keys = ON</span> — включаем контроль внешних ключей.</li>
  <li>Выполнить все операторы из массива <span class="ic">kSchema</span> (таблицы и индексы).</li>
  <li><b>Миграция старой базы:</b> если в старой таблице <span class="ic">lessons</span> столбец <span class="ic">teacher_id</span> был <span class="ic">NOT NULL</span> (проверяется через <span class="ic">PRAGMA table_info(lessons)</span>), таблица пересобирается: создаётся <span class="ic">lessons_new</span> с <span class="ic">ON DELETE SET NULL</span>, данные копируются, старая таблица удаляется, новая переименовывается. Всё в транзакции.</li>
  <li><span class="ic">return load();</span> — загрузить данные в память.</li>
</ol>

<h4>load() — SQLite → память</h4>
<p>Сначала очищает все контейнеры. Затем пятью <span class="ic">SELECT ... ORDER BY id</span> читает таблицы. Строки <span class="ic">type</span> и <span class="ic">status</span> разбираются через <span class="ic">lessonTypeFromString</span> / <span class="ic">attendanceStatusFromString</span> в <span class="ic">try/catch (const std::invalid_argument&amp;)</span>: если в файле повреждённое значение, возвращается ошибка «Повреждён тип занятия (ID=…)» или «Повреждён статус посещаемости».</p>

<h4>persist() — память → SQLite</h4>
<ol>
  <li>Взять соединение <span class="ic">"attendance"</span>; если не открыто — <span class="ic">fail("База данных не открыта.")</span>.</li>
  <li><span class="ic">database.transaction()</span>.</li>
  <li><span class="ic">DELETE FROM</span> для таблиц в порядке <span class="ic">attendance, lessons, students, teachers, subjects</span>.</li>
  <li>Заново вставить все данные из памяти подготовленными запросами <span class="ic">INSERT INTO … VALUES (?, ?)</span>. Для занятий: если <span class="ic">teacherId &gt; 0</span> — число, иначе <span class="ic">NULL</span> (типизированный <span class="ic">QVariant</span>).</li>
  <li><span class="ic">database.commit()</span>. При любой ошибке <span class="ic">failSql</span> делает <span class="ic">rollback()</span>, записывает текст ошибки и возвращает <span class="ic">false</span>.</li>
</ol>
<div class="callout ok"><b>Почему «удалить всё и вставить заново»?</b> Данных мало (учебный проект), поэтому полная перезапись в одной транзакции проще и надёжнее, чем точечные UPDATE/DELETE: не нужно отслеживать изменённые записи, а транзакция гарантирует, что при сбое база останется прежней. <span class="ic">persist()</span> вызывается в конце каждого изменяющего метода: <span class="ic">add*</span>, <span class="ic">update*</span>, <span class="ic">remove*</span>, <span class="ic">setAttendance</span>, <span class="ic">removeAttendance</span>.</div>

<h4>Правила и проверки (что и когда запрещено)</h4>
<div class="tbl-wrap"><table class="tbl">
<tr><th>Действие</th><th>Проверка / поведение</th><th>Текст ошибки</th></tr>
<tr><td><span class="ic">addStudent</span> / <span class="ic">updateStudent</span></td><td>ФИО и группа не пустые после <span class="ic">trimmed()</span></td><td>«Заполните ФИО и группу.»</td></tr>
<tr><td><span class="ic">removeStudent</span></td><td>Удаляет студента и все его отметки из <span class="ic">attendance_</span></td><td>«Студент не найден.»</td></tr>
<tr><td><span class="ic">addTeacher</span> / <span class="ic">updateTeacher</span></td><td>ФИО не пустое</td><td>«ФИО не может быть пустым.»</td></tr>
<tr><td><span class="ic">removeTeacher</span></td><td><b>Блокируется</b>, если есть занятие с <span class="ic">lesson.teacherId == id</span> и <span class="ic">lesson.date &gt;= сегодня</span>. Если можно — прошлые занятия сохраняются, но <span class="ic">teacherId = 0</span> («— не назначен» / «—» в таблице)</td><td>«Нельзя удалить преподавателя: у него запланированы занятия на текущую или будущую дату.»</td></tr>
<tr><td><span class="ic">addSubject</span> / <span class="ic">updateSubject</span></td><td>Название не пустое и уникально без учёта регистра (<span class="ic">compare(..., Qt::CaseInsensitive)</span>). При переименовании <span class="ic">updateSubject</span> обновляет <span class="ic">discipline</span> во всех занятиях со старым названием</td><td>«Название предмета не может быть пустым.», «Такой предмет уже существует.»</td></tr>
<tr><td><span class="ic">removeSubject</span></td><td>Нельзя удалить, если предмет встречается в занятиях</td><td>«Нельзя удалить предмет, который используется в занятиях.»</td></tr>
<tr><td><span class="ic">addLesson</span></td><td>Дата корректна в формате <span class="ic">yyyy-MM-dd</span> (<span class="ic">QDate::fromString(...).isValid()</span>), предмет и группа не пустые, преподаватель существует</td><td>«Проверьте дату (ГГГГ-ММ-ДД), предмет и группу.», «Преподаватель не найден.»</td></tr>
<tr><td><span class="ic">updateLesson</span></td><td>То же, но <span class="ic">teacherId == 0</span> разрешён (занятие без преподавателя)</td><td>—</td></tr>
<tr><td><span class="ic">removeLesson</span></td><td>Удаляет занятие и все отметки на него (<span class="ic">record.key().second == id</span>)</td><td>«Занятие не найдено.»</td></tr>
<tr><td><span class="ic">setAttendance</span></td><td>Студент и занятие существуют и учатся/относятся к одной группе</td><td>«Студент или занятие не найдены.», «Студент учится в другой группе.»</td></tr>
</table></div>
<p class="small">После любого изменения данные в памяти могут остаться изменёнными, даже если <span class="ic">persist()</span> вернул <span class="ic">false</span> (например, не открыта БД). Для обычной работы это не проблема, но стоит знать: <span class="ic">fail()</span> только записывает текст в <span class="ic">error_</span> и возвращает <span class="ic">false</span>.</p>

<h4>Вспомогательные вещи в Database.cpp</h4>
<ul>
  <li><span class="ic">nextId&lt;T&gt;(items)</span> — максимальный <span class="ic">id + 1</span>, начиная с 1. Удалённые id не переиспользуются, пока есть записи с большим id.</li>
  <li><span class="ic">findById&lt;T&gt;</span> — линейный поиск по вектору, две перегрузки: <span class="ic">T*</span> и <span class="ic">const T*</span>.</li>
  <li><span class="ic">trimmed(text)</span> — обрезает пробелы; <span class="ic">QString</span> <span class="ic">null</span> превращает в пустую строку.</li>
  <li><span class="ic">groups()</span> — уникальные группы студентов, отсортированные, <span class="ic">QStringList</span>. Именно из него строятся выпадающие списки групп.</li>
  <li><span class="ic">saveRows&lt;T, Binder&gt;</span> — шаблон, который готовит запрос и для каждого элемента вызывает лямбду-привязку параметров.</li>
  <li><span class="ic">fail(message)</span> — сохраняет ошибку в <span class="ic">error_</span> и возвращает <span class="ic">false</span>; интерфейс читает её через <span class="ic">lastError()</span>.</li>
</ul>
`
},
{
id:'t7', tag:'Логика', title:'Отчёт по группе и паттерн «Стратегия»',
html:`
<p class="lead">Отчёт — единственный, но зато «правильно спроектированный»: алгоритм спрятан за интерфейсом <b>IReportStrategy</b>.</p>
<h4>Структуры результата</h4>
<pre class="code"><span class="k">struct</span> <span class="t">AttendanceStats</span> {
    <span class="k">int</span> lessons = 0;   <span class="comment">// всего занятий группы у студента</span>
    <span class="k">int</span> present = 0;   <span class="comment">// присутствовал</span>
    <span class="k">int</span> excused = 0;   <span class="comment">// уважительная причина</span>
    <span class="k">int</span> unexcused = 0; <span class="comment">// неуважительная причина</span>
    <span class="k">double</span> percent() <span class="k">const</span>;
};
<span class="k">struct</span> <span class="t">GroupReportRow</span> { Student student; AttendanceStats stats; };
<span class="k">struct</span> <span class="t">GroupReport</span> {
    QString group;
    QVector&lt;Lesson&gt; lessons;      <span class="comment">// занятия группы, отсортированные по дате</span>
    QVector&lt;GroupReportRow&gt; rows;  <span class="comment">// строки по студентам</span>
    AttendanceStats total;         <span class="comment">// суммарные итоги по группе</span>
};</pre>

<h4>Алгоритм buildGroupReport(database, group)</h4>
<ol>
  <li>Собрать все занятия группы <span class="ic">lesson.group == group</span> и отсортировать по дате, потом по <span class="ic">id</span>.</li>
  <li>Для каждого студента группы (<span class="ic">student.group == group</span>) создать строку и пройти по всем занятиям группы:
    <ul>
      <li><span class="ic">++stats.lessons</span>;</li>
      <li>если отметки нет (<span class="ic">!database.hasAttendance</span>) → <b><span class="ic">++stats.unexcused</span></b> — занятие без отметки считается неуважительным пропуском;</li>
      <li>иначе <span class="ic">switch</span> по статусу: <span class="ic">Present</span> → <span class="ic">present++</span>, <span class="ic">AbsentExcused</span> → <span class="ic">excused++</span>, <span class="ic">AbsentUnexcused</span> → <span class="ic">unexcused++</span>.</li>
    </ul></li>
  <li>Начальные значения «общие» (<span class="ic">total.lessons += row.stats.lessons</span> и т. д.).</li>
  <li>Отсортировать строки по ФИО: <span class="ic">a.student.fullName &lt; b.student.fullName</span>.</li>
</ol>

<h4>Формула процента</h4>
<pre class="code"><span class="k">double</span> AttendanceStats::percent() <span class="k">const</span> {
    <span class="k">return</span> lessons == 0 ? 0.0 : 100.0 * present / lessons;
}</pre>
<div class="callout warn"><b>Важно:</b> процент посещаемости = <b>присутствия / всего занятий группы × 100</b>. В числителе только <span class="ic">present</span>, поэтому уважительный пропуск уменьшает процент так же, как и неуважительный, — он лишь не попадает в счётчик «Неуваж.» и отображается в отдельном столбце. Деление на ноль защищено условием <span class="ic">lessons == 0 → 0.0</span>.</div>

<h4>Что показывает ReportPage</h4>
<ul>
  <li>Столбцы: <b>№, ФИО, Занятий, Присутствовал, Уваж., Неуваж., Посещаемость</b> (число с <span class="ic">QString::number(value, 'f', 2) + " %"</span>).</li>
  <li>Цвет процента: если <span class="ic">&lt; 60.0</span> — красный <code>#D64545</code>, иначе зелёный <code>#3FA34D</code>.</li>
  <li>Сводка: <b>«Студентов: N   Занятий: M   Посещаемость: X.XX %»</b> по <span class="ic">report.total</span>.</li>
  <li>Если групп нет — «Нет групп». <span class="ic">refresh()</span> сохраняет выбранную ранее группу через <span class="ic">comboValue</span> и <span class="ic">QSignalBlocker</span>.</li>
</ul>

<h4>Где здесь паттерн Стратегия</h4>
<div class="tbl-wrap"><table class="tbl">
<tr><th>Роль</th><th>Класс</th><th>Что делает</th></tr>
<tr><td>Strategy (интерфейс)</td><td><span class="ic">IReportStrategy</span></td><td>виртуальный деструктор + чисто виртуальный <span class="ic">generate(database, group) const</span></td></tr>
<tr><td>ConcreteStrategy</td><td><span class="ic">GroupReportStrategy</span></td><td><span class="ic">generate</span> вызывает <span class="ic">buildGroupReport</span></td></tr>
<tr><td>Context</td><td><span class="ic">ReportPage</span></td><td>хранит <span class="ic">unique_ptr&lt;IReportStrategy&gt; strategy_</span>, созданный как <span class="ic">make_unique&lt;GroupReportStrategy&gt;()</span></td></tr>
</table></div>
<p>Вызов <span class="ic">strategy_-&gt;generate(database_, group)</span> в <span class="ic">buildReport()</span> — это и есть динамический полиморфизм: <span class="ic">ReportPage</span> не знает конкретный класс стратегии.</p>
`
},
{
id:'t8', tag:'Логика', title:'Экспорт в Excel (.xlsx) без сторонних библиотек',
html:`
<p class="lead">Файл <span class="ic">Xlsx.cpp</span> сам формирует книгу Excel: <b>.xlsx — это ZIP-архив с XML-файлами</b>. Внешних библиотек вроде QXlsx в проекте нет.</p>

<h4>Какие файлы пишет saveTableXlsx</h4>
<ol>
  <li><span class="ic">[Content_Types].xml</span> — типы содержимого пакета;</li>
  <li><span class="ic">_rels/.rels</span> — связь корня с <span class="ic">xl/workbook.xml</span>;</li>
  <li><span class="ic">xl/workbook.xml</span> — книга с одним листом «Отчёт»;</li>
  <li><span class="ic">xl/_rels/workbook.xml.rels</span> — связи книги с листом и стилями;</li>
  <li><span class="ic">xl/styles.xml</span> — два шрифта (обычный и жирный) и два стиля ячеек: <span class="ic">s=0</span> обычный, <span class="ic">s=1</span> жирный (для шапки);</li>
  <li><span class="ic">xl/worksheets/sheet1.xml</span> — сам лист с данными.</li>
</ol>

<h4>ZipWriter: как устроен архив</h4>
<ul>
  <li>Формат ZIP: для каждого файла пишется <b>local file header</b> (сигнатура <span class="ic">0x04034b50</span>), затем имя и данные; в конце — <b>central directory</b> (<span class="ic">0x02014b50</span>) и <b>end of central directory</b> (<span class="ic">0x06054b50</span>).</li>
  <li>Данные сохраняются <b>без сжатия</b> (метод <span class="ic">0</span>, stored): не нужна библиотека zlib, а файл всё равно открывается Excel.</li>
  <li>Для каждой записи считается <b>CRC-32</b> функцией <span class="ic">crc32</span>: таблица из 256 значений строится один раз через полином <span class="ic">0xEDB88320</span>, затем контрольная сумма считается побайтно.</li>
  <li><span class="ic">put16</span>/<span class="ic">put32</span> записывают числа в little-endian.</li>
  <li><span class="ic">finish()</span> дописывает центральный каталог и проверяет <span class="ic">file_.error() == QFileDevice::NoError</span>.</li>
</ul>

<h4>buildSheetXml(table): таблица → XML</h4>
<ul>
  <li><b>Ширины столбцов:</b> <span class="ic">&lt;col width="…"&gt;</span> из <span class="ic">table.columnWidth(col) / 7.5</span>, ограничено <span class="ic">std::clamp(…, 8.0, 60.0)</span>.</li>
  <li><b>Строки:</b> нулевая строка XML — заголовки из <span class="ic">horizontalHeaderItem</span>, остальные — из <span class="ic">item(row-1, col)</span>. Пустые ячейки пропускаются.</li>
  <li><b>Координаты:</b> <span class="ic">columnName(col)</span> переводит номер в буквы A…Z, AA… (основание 26), затем номер строки.</li>
  <li><b>Числа:</b> <span class="ic">looksNumeric(text)</span> — только цифры, точка и минус, и есть хотя бы одна цифра; для строк данных (не заголовка) пишется <span class="ic">&lt;v&gt;123&lt;/v&gt;</span> — Excel увидит число.</li>
  <li><b>Строки:</b> <span class="ic">inlineStr</span> с <span class="ic">xml:space="preserve"</span>; символы <span class="ic">&amp; &lt; &gt; " '</span> экранируются <span class="ic">escapeXml</span>.</li>
</ul>

<h4>exportTableXlsx: выбор файла и сообщения</h4>
<ol>
  <li><span class="ic">QFileDialog::getSaveFileName(parent, "Экспорт отчёта в Excel", "report_&lt;группа&gt;.xlsx", "Файлы Excel (*.xlsx)")</span>.</li>
  <li>Пользователь нажал «Отмена» (пустая строка) → тихий выход.</li>
  <li><span class="ic">saveTableXlsx</span> вернул <span class="ic">false</span> → <span class="ic">QMessageBox::warning</span> «Не удалось сохранить отчёт.».</li>
  <li>Успех → <span class="ic">QMessageBox::information</span> «Экспорт завершён», текст «Отчёт сохранён:\n&lt;путь&gt;».</li>
</ol>
<div class="say"><b>Как сказать преподу:</b> «Формат xlsx — это zip-архив из XML. Я написал минимальный ZipWriter: он пишет local headers, central directory и считает CRC-32, а данные хранит без сжатия. Лист собирается из заголовков таблицы и ячеек, числа пишутся как числовые, строки — как inlineStr с экранированием XML».</div>
`
},
{
id:'t9', tag:'GUI', title:'Вспомогательные механизмы: форма, поиск в списках, CrudPage',
html:`
<h4>runForm и FormField — одна форма для всего</h4>
<pre class="code"><span class="k">struct</span> <span class="t">FormField</span> {
    QString label;        <span class="comment">// подпись слева</span>
    QString value;        <span class="comment">// начальное значение / результат</span>
    QStringList options;  <span class="comment">// тексты вариантов; пусто → поле ввода</span>
    QStringList values;   <span class="comment">// itemData вариантов (по умолчанию = options)</span>
};
<span class="k">bool</span> runForm(QWidget* parent, <span class="k">const</span> QString&amp; title, QVector&lt;FormField&gt;&amp; fields);</pre>
<ul>
  <li>Модальный <span class="ic">QDialog</span> с <span class="ic">QFormLayout</span>. Для каждого поля: <span class="ic">options</span> пусто → <span class="ic">QLineEdit</span>; иначе <span class="ic">QComboBox</span>, заполненный парами «текст / itemData», и к нему применяется <span class="ic">makeComboSearchable</span>. Текущий пункт ищется по <span class="ic">findData(field.value)</span>.</li>
  <li>Поля хранятся в <span class="ic">QVector&lt;QWidget*&gt; inputs</span> — тот же порядок, что и <span class="ic">fields</span>.</li>
  <li>После <span class="ic">dialog.exec() == QDialog::Accepted</span> значения возвращаются в <span class="ic">fields[i].value</span>: у combo — <span class="ic">comboValue</span> (значение <span class="ic">itemData</span>), у текстового поля — <span class="ic">text().trimmed()</span>. Отмена → <span class="ic">false</span>.</li>
  <li>Преподаватель в занятии хранится как строка id в <span class="ic">itemData</span>, поэтому потом вызывается <span class="ic">f[5].value.toInt()</span>. Тип занятия — значения <span class="ic">lecture/seminar/laboratory</span>, затем <span class="ic">lessonTypeFromString</span>.</li>
  <li>Если у занятия <span class="ic">teacherId == 0</span>, в список преподавателей добавляется пункт «— не назначен» со значением <span class="ic">0</span>.</li>
</ul>

<h4>ComboSearch.h — поиск в выпадающих списках</h4>
<ul>
  <li><span class="ic">makeComboSearchable(combo, visibleRows = 6)</span>: делает список редактируемым (<span class="ic">setEditable(true)</span>, <span class="ic">NoInsert</span>), ставит подсказку «Поиск...», создаёт <span class="ic">QCompleter</span> на модели combo с <span class="ic">CaseInsensitive</span>, <span class="ic">MatchContains</span>, <span class="ic">PopupCompletion</span>. На <span class="ic">completer::activated</span> и <span class="ic">lineEdit::editingFinished</span> вешается приведение текста к каноническому пункту.</li>
  <li><span class="ic">resolveComboIndex(combo)</span>: пустой текст → текущий индекс; точное совпадение (<span class="ic">MatchFixedString</span>) → его индекс; иначе ищет единственное частичное совпадение (<span class="ic">contains</span>, без учёта регистра). Если подходят несколько — возвращает <b>-1</b> (неоднозначно).</li>
  <li><span class="ic">commitComboText</span> — фиксирует найденный пункт как выбранный; <span class="ic">comboValue</span> — возвращает <span class="ic">itemData</span> выбранного (или подходящего по тексту) пункта.</li>
  <li>Поэтому в коде везде <span class="ic">comboValue(groupBox_)</span>, а не <span class="ic">currentText()</span>: пользователь мог напечатать часть названия.</li>
</ul>

<h4>CrudPage — одна страница на четыре справочника</h4>
<ul>
  <li>Конструктор: <span class="ic">title</span>, <span class="ic">columns</span>; шапка, кнопки «Добавить» (objectName <span class="ic">Primary</span>), «Изменить», «Удалить»; справа счётчик «Всего: N»; таблица: строки-выбор <span class="ic">SelectRows</span>, <span class="ic">SingleSelection</span>, <span class="ic">NoEditTriggers</span>, чередование цветов строк; первый столбец («№») фиксированной ширины 50 и по центру, остальные растягиваются (<span class="ic">QHeaderView::Stretch</span>).</li>
  <li><span class="ic">setRows(rows, ids)</span> сохраняет <span class="ic">ids_</span> и заполняет ячейки <span class="ic">QTableWidgetItem</span>; если в строке меньше значений, чем колонок, — пустой текст.</li>
  <li><span class="ic">selectedId()</span>: <span class="ic">row = table_-&gt;currentRow()</span>; корректный индекс → <span class="ic">ids_[row]</span>, иначе 0.</li>
  <li>Обёртка <span class="ic">request</span> типа <span class="ic">std::function&lt;void(const std::function&lt;void(int)&gt;&amp;)&gt;</span> проверяет, выбрана ли строка, и вызывает переданное действие.</li>
  <li>Сигнал <span class="ic">doubleClicked</span> таблицы подключён к тому же <span class="ic">request(onEdit)</span> — двойной клик = «Изменить».</li>
</ul>

<h4>QSignalBlocker и сигналы</h4>
<p>Когда программа сама перезаполняет <span class="ic">QComboBox</span> (<span class="ic">clear()</span> + <span class="ic">addItem()</span>) или <span class="ic">QTableWidget</span>, те испускают <span class="ic">currentIndexChanged</span>/<span class="ic">cellClicked</span>. Чтобы обработчики не запускались рекурсивно и не делали лишнюю работу, на время используется <span class="ic">QSignalBlocker</span> — RAII-объект, который блокирует сигналы в конструкторе и разблокирует в деструкторе. В <span class="ic">refresh()</span> он создаётся отдельными блоками <span class="ic">{ … }</span> для <span class="ic">groupBox_</span> и <span class="ic">subjectBox_</span>.</p>

<h4>MainWindow::refreshAll() — как обновляются все страницы</h4>
<ul>
  <li><span class="ic">attendance_-&gt;refresh()</span> и <span class="ic">report_-&gt;refresh()</span> сами перечитывают данные.</li>
  <li>Для каждого <span class="ic">CrudPage</span> MainWindow строит <span class="ic">rows</span> и <span class="ic">ids</span> и вызывает <span class="ic">setRows</span>. Номер в первом столбце — <span class="ic">rows.size() + 1</span> (просто порядковый номер), а настоящий id кладётся в <span class="ic">ids</span>.</li>
  <li>Лямбда <span class="ic">fill(int id, const QStringList&amp; row)</span> захватывает <span class="ic">rows</span> и <span class="ic">ids</span> по ссылке, чтобы не повторять <span class="ic">append</span>.</li>
  <li>В таблице занятий преподаватель показывается по id: <span class="ic">teacher ? teacher-&gt;fullName : "—"</span>, тип — через <span class="ic">toRussian(l.type)</span>.</li>
</ul>

<h4>Мелочи C++ и Qt, о которых могут спросить</h4>
<ul>
  <li><span class="ic">QStringLiteral</span> — создаёт строку во время компиляции, без лишних аллокаций.</li>
  <li><span class="ic">namespace attendance</span> и вложенный <span class="ic">attendance::gui</span> — пространства имён группируют код и избегают конфликтов.</li>
  <li>Анонимный <span class="ic">namespace { … }</span> в .cpp — внутреннее связывание: имена видны только в этом файле.</li>
  <li><span class="ic">noexcept</span> у геттеров — функция не бросает исключений.</li>
  <li><span class="ic">mutable</span>/<span class="ic">const</span>: <span class="ic">percent() const</span>, <span class="ic">generate(...) const</span>, <span class="ic">const Student* student(int) const</span>.</li>
  <li><span class="ic">qOverload&lt;const QString&amp;&gt;(&amp;QCompleter::activated)</span> — выбрать нужную перегрузку сигнала.</li>
</ul>
`
},
{
id:'t10', tag:'Проверка', title:'Сборка, тесты, документация — чем подтвердить работу',
html:`
<h4>Сборка и запуск</h4>
<ul>
  <li><span class="ic">.\build_gui.bat</span> — сборка GUI и тестов (CMake + Ninja, MSYS2 MinGW-w64, Qt 6), копирование DLL Qt и runtime MinGW в <span class="ic">build-gui</span>.</li>
  <li><span class="ic">.\run_gui.bat</span> или <span class="ic">build-gui\attendance_gui.exe</span>; своя база: <span class="ic">attendance_gui.exe --database data\group.db</span>; <span class="ic">--help</span>/<span class="ic">-h</span> печатает использование.</li>
  <li>База по умолчанию — <span class="ic">data/attendance.db</span> относительно рабочего каталога.</li>
  <li>Цели CMake: <span class="ic">attendance_core</span> (статическая библиотека: domain + database + report), <span class="ic">attendance_gui</span> (приложение), тесты; <span class="ic">moc</span> не используется — <span class="ic">Q_OBJECT</span> в классах нет, поэтому нет и автогенерации метаобъектов.</li>
</ul>
<h4>Точка входа main.cpp</h4>
<ol>
  <li><span class="ic">QApplication</span>, имя приложения, стиль <span class="ic">Fusion</span>, шрифт Segoe UI 9.</li>
  <li>Светлая тема: <span class="ic">QPalette</span> + при Qt 6.8+ <span class="ic">styleHints()-&gt;setColorScheme(Qt::ColorScheme::Light)</span> — в комментарии сказано, что тёмная палитра Fusion на Windows красила таблицы в фиолетовый/чёрный.</li>
  <li>Стили из <span class="ic">theme::styleSheet()</span> (селекторы по <span class="ic">objectName</span>: <span class="ic">#Title</span>, <span class="ic">#Primary</span>, <span class="ic">#Nav</span>, <span class="ic">#Nav:checked</span> и т. д.).</li>
  <li>Разбор аргументов <span class="ic">--database</span>, <span class="ic">--help</span>.</li>
  <li><span class="ic">Database::instance().open(databasePath)</span>; при ошибке — <span class="ic">QMessageBox::critical</span> с <span class="ic">lastError()</span> и <span class="ic">return 1</span>.</li>
  <li>Создаётся <span class="ic">MainWindow window(database)</span>, <span class="ic">show()</span>, <span class="ic">application.exec()</span> — цикл обработки событий.</li>
</ol>
<h4>Автотесты Google Test</h4>
<div class="tbl-wrap"><table class="tbl">
<tr><th>Файл</th><th>Тесты</th><th>Что проверяют</th></tr>
<tr><td><span class="ic">test_core.cpp</span></td><td><span class="ic">TEST(EnumTest, RoundTrip)</span>, <span class="ic">RejectsUnknown</span>, <span class="ic">TEST_F(CoreTest, EmptyGroupReport)</span>, <span class="ic">ReportCountsAttendance</span></td><td>преобразование enum ↔ строка (включая « LECTURE » и синонимы lab/excused/unexcused), исключение на неизвестных значениях, пустой отчёт, подсчёт посещаемости и правило «нет отметки → неуважительный пропуск»</td></tr>
<tr><td><span class="ic">test_database.cpp</span></td><td><span class="ic">TEST_F(DatabaseTest, …)</span>: ValidatesInput, CrudAndPersistence, AttendanceRules, CascadeDelete, TeacherWithPlannedLessonCannotBeRemoved</td><td>валидация, сохранение и повторная загрузка, правила отметок, каскадное удаление отметок, запрет удаления преподавателя с будущим занятием</td></tr>
<tr><td><span class="ic">test_export.cpp</span></td><td><span class="ic">TEST(ExportTest, SavesXlsxPackage)</span></td><td>сохранение .xlsx-пакета</td></tr>
</table></div>
<ul>
  <li>Фикстура <span class="ic">CoreTest</span>/<span class="ic">DatabaseTest</span>: <span class="ic">SetUp()</span> создаёт <span class="ic">QTemporaryDir</span> и открывает временную базу через <span class="ic">Database::instance().open(…)</span> — поэтому Singleton переоткрывается в каждом тесте.</li>
  <li>Макросы: <span class="ic">TEST</span>, <span class="ic">TEST_F</span>, <span class="ic">ASSERT_TRUE</span>/<span class="ic">ASSERT_EQ</span>, <span class="ic">EXPECT_*</span>, <span class="ic">EXPECT_THROW</span>, <span class="ic">EXPECT_DOUBLE_EQ</span>.</li>
  <li>Запуск: <span class="ic">$env:PATH = "D:\msys64\mingw64\bin;$env:PATH"; ctest --test-dir build-gui --output-on-failure</span>.</li>
</ul>
<h4>Документация</h4>
<ul>
  <li>Комментарии Doxygen (<span class="ic">\file</span>, <span class="ic">\brief</span>, <span class="ic">\param</span>, <span class="ic">\return</span>, <span class="ic">\throw</span>) прямо в заголовках; <span class="ic">.\docs.bat</span> → <span class="ic">docs/doxygen/html/index.html</span>.</li>
  <li>UML-диаграмма классов: <span class="ic">docs/AttendanceSystemClasses.puml</span> (+ png и svg). На ней видно: <span class="ic">Person &lt;|-- Student/Teacher</span>, <span class="ic">IReportStrategy &lt;|-- GroupReportStrategy</span>, композиции MainWindow со страницами и Database с сущностями, стереотип <span class="ic">&lt;&lt;Singleton&gt;&gt;</span> у Database.</li>
</ul>
<div class="callout info"><b>Что сказать про сложность:</b> «Самое нетривиальное — синхронизация памяти и SQLite (persist в транзакции), миграция старой схемы, экспорт xlsx вручную через ZIP + XML, поиск в выпадающих списках через QCompleter и аккуратная работа с сигналами через QSignalBlocker».</div>
`
}
];
