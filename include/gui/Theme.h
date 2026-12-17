#pragma once

#include <QString>

/// @brief Цвета и стили всего интерфейса.
///
/// Оформление похоже на университетскую систему: зелёный акцент,
/// светлые карточки и цвета статусов.
namespace attendance::gui::theme {

/// @brief Основной зелёный акцент.
inline const char* primary() { return "#5CB800"; }
/// @brief Акцент при наведении мыши.
inline const char* primaryHover() { return "#52A600"; }
/// @brief Акцент при нажатии мыши.
inline const char* primaryPressed() { return "#478F00"; }
/// @brief Светло-зелёный фон выделенных элементов.
inline const char* primarySoft() { return "#EFF8E3"; }

/// @brief Фон страницы.
inline const char* pageBackground() { return "#F3F5F6"; }
/// @brief Фон карточки.
inline const char* cardBackground() { return "#FFFFFF"; }
/// @brief Фон боковой панели.
inline const char* sidebarBackground() { return "#FFFFFF"; }
/// @brief Обычный цвет рамки.
inline const char* border() { return "#E2E6E9"; }
/// @brief Цвет рамки при наведении.
inline const char* borderStrong() { return "#CBD2D8"; }

/// @brief Основной цвет текста.
inline const char* text() { return "#2C3238"; }
/// @brief Второстепенный цвет текста.
inline const char* textMuted() { return "#7B848C"; }
/// @brief Цвет текста на зелёном акценте.
inline const char* textOnPrimary() { return "#FFFFFF"; }

/// @brief Цвет присутствующего студента.
inline const char* present() { return "#56B949"; }
/// @brief Цвет пропуска по неуважительной причине.
inline const char* absentUnexcused() { return "#E5484D"; }
/// @brief Цвет пропуска по уважительной причине.
inline const char* absentExcused() { return "#F5A623"; }
/// @brief Цвет клетки без отметки.
inline const char* notMarked() { return "#E4E7EA"; }
/// @brief Рамка клетки без отметки.
inline const char* notMarkedBorder() { return "#C6CCD2"; }

/// @brief Возвращает таблицу стилей QSS для всего приложения.
inline QString styleSheet() {
    return QStringLiteral(R"qss(
* {
    font-family: "Segoe UI";
}

QWidget {
    color: %1;
    font-size: 13px;
}

QMainWindow, QWidget#PageRoot {
    background: %2;
}

QFrame#Card {
    background: %3;
    border: 1px solid %4;
    border-radius: 0;
}

QFrame#Sidebar {
    background: %5;
    border-right: 1px solid %4;
}

QLabel#AppTitle {
    font-size: 16px;
    font-weight: 600;
    color: %1;
}

QLabel#AppSubtitle {
    font-size: 11px;
    color: %6;
}

QLabel#Breadcrumb {
    font-size: 12px;
    color: %6;
}

QLabel#PageTitle {
    font-size: 22px;
    font-weight: 600;
    color: %1;
}

QLabel#SectionTitle {
    font-size: 14px;
    font-weight: 600;
    color: %1;
}

QLabel#Muted {
    color: %6;
}

QLabel#StatValue {
    font-size: 20px;
    font-weight: 600;
    color: %1;
}

QLabel#StatCaption {
    font-size: 11px;
    color: %6;
}

QPushButton {
    background: %3;
    border: 1px solid %4;
    border-radius: 0;
    padding: 7px 16px;
    color: %1;
}

QPushButton:hover {
    border-color: %7;
    background: #FAFBFC;
}

QPushButton:pressed {
    background: #F0F2F4;
}

QPushButton:disabled {
    color: #AEB6BD;
    background: #F7F8F9;
}

QPushButton#Primary {
    background: %8;
    border: 1px solid %8;
    color: %9;
    font-weight: 600;
}

QPushButton#Primary:hover {
    background: %10;
    border-color: %10;
}

QPushButton#Primary:pressed {
    background: %11;
    border-color: %11;
}

QPushButton#Ghost {
    background: %3;
    border: 1px solid %8;
    color: #4E9600;
    font-weight: 600;
}

QPushButton#Ghost:hover {
    background: %12;
}

QPushButton#Ghost:checked {
    background: %12;
    border-color: %11;
}

QPushButton#NavButton {
    text-align: left;
    padding: 10px 14px;
    border: none;
    border-left: 3px solid transparent;
    border-radius: 0;
    background: transparent;
    color: %1;
    font-size: 13px;
}

QPushButton#NavButton:hover {
    background: #F6F8F9;
}

QPushButton#NavButton:checked {
    background: %12;
    border-left: 3px solid %8;
    color: #3F7E00;
    font-weight: 600;
}

QLineEdit, QComboBox, QDateEdit, QSpinBox {
    background: %3;
    border: 1px solid %4;
    border-radius: 0;
    padding: 6px 10px;
    selection-background-color: %12;
    selection-color: %1;
}

QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QSpinBox:focus {
    border-color: %8;
}

QLineEdit:disabled, QComboBox:disabled, QDateEdit:disabled, QSpinBox:disabled {
    background: #F7F8F9;
    color: #AEB6BD;
}

QComboBox::drop-down {
    border: none;
    width: 22px;
}

QComboBox QAbstractItemView {
    background: %3;
    border: 1px solid %4;
    color: %1;
    selection-background-color: %12;
    selection-color: %1;
    outline: none;
}

QTableWidget {
    background: %3;
    border: none;
    gridline-color: #EEF1F3;
    selection-background-color: %12;
    selection-color: %1;
    alternate-background-color: #F8F9FA;
}

QTableWidget::item {
    padding: 6px 8px;
}

QHeaderView::section {
    background: #F7F9FA;
    color: %6;
    border: none;
    border-bottom: 1px solid %4;
    padding: 8px;
    font-weight: 600;
    font-size: 12px;
}

QScrollArea {
    border: none;
    background: transparent;
}

QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}

QScrollBar::handle:vertical {
    background: #CFD5DA;
    border-radius: 0;
    min-height: 30px;
}

QScrollBar::handle:vertical:hover {
    background: #B6BEC5;
}

QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px;
}

QScrollBar::handle:horizontal {
    background: #CFD5DA;
    border-radius: 0;
    min-width: 30px;
}

QScrollBar::add-line, QScrollBar::sub-line {
    width: 0;
    height: 0;
}

QTabWidget::pane {
    border: 1px solid %4;
    border-radius: 0;
    background: %3;
    top: -1px;
}

QTabBar::tab {
    background: transparent;
    padding: 8px 18px;
    border: none;
    border-bottom: 2px solid transparent;
    color: %6;
}

QTabBar::tab:selected {
    color: #3F7E00;
    border-bottom: 2px solid %8;
    font-weight: 600;
}

QToolTip {
    background: #2C3238;
    color: #FFFFFF;
    border: none;
    padding: 6px 8px;
}

QMenu {
    background: #FFFFFF;
    border: 1px solid #E2E6E9;
    padding: 4px;
    color: #2C3238;
}

QMenu::item {
    padding: 7px 26px 7px 14px;
    color: #2C3238;
}

QMenu::item:selected {
    background: #EFF8E3;
    color: #2C3238;
}

QMenu::separator {
    height: 1px;
    background: #E2E6E9;
    margin: 4px 8px;
}

QCalendarWidget QWidget#qt_calendar_navigationbar {
    background: #F7F9FA;
}

QCalendarWidget QToolButton {
    color: #2C3238;
    background: transparent;
    border: none;
    padding: 4px;
}

QCalendarWidget QToolButton:hover {
    background: #EFF8E3;
}

QCalendarWidget QAbstractItemView:enabled {
    background: #FFFFFF;
    color: #2C3238;
    selection-background-color: #5CB800;
    selection-color: #FFFFFF;
    outline: none;
}

QCalendarWidget QAbstractItemView:disabled {
    color: #AEB6BD;
}

QCalendarWidget QMenu {
    background: #FFFFFF;
    color: #2C3238;
}

QCalendarWidget QSpinBox {
    background: #FFFFFF;
    color: #2C3238;
}
)qss")
        .arg(text())
        .arg(pageBackground())
        .arg(cardBackground())
        .arg(border())
        .arg(sidebarBackground())
        .arg(textMuted())
        .arg(borderStrong())
        .arg(primary())
        .arg(textOnPrimary())
        .arg(primaryHover())
        .arg(primaryPressed())
        .arg(primarySoft());
}

} // namespace attendance::gui::theme
