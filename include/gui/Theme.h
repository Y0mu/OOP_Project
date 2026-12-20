#pragma once

#include <QString>

namespace attendance::gui::theme {

// Цвета клеток журнала посещаемости.
inline const char* present() { return "#3FA34D"; }           // зелёный — присутствовал
inline const char* absentExcused() { return "#D99A00"; }     // оранжевый — уважительная причина
inline const char* absentUnexcused() { return "#D64545"; }   // красный — неуважительная причина
inline const char* notMarked() { return "#FFFFFF"; }         // белый — отметки нет

// Общая таблица стилей приложения. Оформление плоское, без градиентов.
inline QString styleSheet() {
    return QStringLiteral(R"qss(
* { font-family: "Segoe UI"; }
QWidget { color: #2C3238; font-size: 13px; }
QMainWindow, QDialog, QWidget#Page { background: #F5F6F7; }
QLabel#Title { font-size: 20px; font-weight: 600; }
QPushButton { background: #FFFFFF; border: 1px solid #CBD2D8; padding: 6px 14px; }
QPushButton:hover { background: #F0F2F4; }
QPushButton#Primary { background: #5CB800; border: 1px solid #5CB800; color: #FFFFFF; font-weight: 600; }
QPushButton#Primary:hover { background: #52A600; }
QPushButton#Nav { text-align: left; padding: 10px 16px; border: none; border-radius: 0; background: transparent; }
QPushButton#Nav:hover { background: #ECEFF1; }
QPushButton#Nav:checked { background: #EFF8E3; font-weight: 600; }
QLineEdit, QComboBox, QDateEdit, QTableWidget { background: #FFFFFF; border: 1px solid #CBD2D8; }
QComboBox QAbstractItemView { background: #FFFFFF; selection-background-color: #EFF8E3; selection-color: #2C3238; }
QTableWidget { gridline-color: #E5E8EB; alternate-background-color: #F7F8F9; selection-background-color: #EFF8E3; selection-color: #2C3238; }
QHeaderView { background: #F0F2F4; }
QHeaderView::section { background: #F0F2F4; color: #5B646C; border: none; border-bottom: 1px solid #CBD2D8; padding: 6px; font-weight: 600; }
QTableCornerButton::section { background: #F0F2F4; border: none; }
)qss");
}

} // namespace attendance::gui::theme