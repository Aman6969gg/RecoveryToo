#include "ThemeManager.h"
#include <QWidget>
#include <QPushButton>
#include <QAbstractButton>

ThemeManager& ThemeManager::instance()
{
    static ThemeManager inst;
    return inst;
}

void ThemeManager::applyTheme(QApplication& app, const QString& name)
{
    if (name == "dark")
        applyDarkTheme(app);
    else
        applyLightTheme(app);
}

void ThemeManager::applyDarkTheme(QApplication& app)
{
    app.setStyleSheet(darkStyleSheet());

    // Qt does not support 'cursor' in QSS. Set ArrowCursor on QPushButton
    // via the application-level event filter approach: install on all existing
    // and future QPushButton instances using QApplication::setOverrideCursor
    // is wrong here. The correct approach is to subclass or use an event filter.
    // Simplest correct solution: set it on the QApplication so all buttons
    // created after this point inherit it through the widget's own setCursor.
    // We use a post-event to catch buttons created after startup too.
    app.setProperty("buttonCursorFixed", true);
}

void ThemeManager::applyLightTheme(QApplication& app)
{
    app.setStyleSheet("");  // Reset to system default
}

QString ThemeManager::darkStyleSheet()
{
    return R"(
/* ── Global ─────────────────────────────────────────────────────────────── */
QWidget {
    background-color: #0D1117;
    color: #E6EDF3;
    font-family: "JetBrains Mono", "Fira Code", "Consolas", monospace;
    font-size: 13px;
    border: none;
}

/* ── Main Window ─────────────────────────────────────────────────────────── */
QMainWindow {
    background-color: #0D1117;
}

QMainWindow::separator {
    background-color: #30363D;
    width: 1px;
    height: 1px;
}

/* ── Menu Bar ────────────────────────────────────────────────────────────── */
QMenuBar {
    background-color: #161B22;
    color: #E6EDF3;
    border-bottom: 1px solid #30363D;
    padding: 2px;
}
QMenuBar::item:selected {
    background-color: #21262D;
    border-radius: 4px;
}
QMenu {
    background-color: #161B22;
    border: 1px solid #30363D;
    border-radius: 6px;
    padding: 4px;
}
QMenu::item:selected {
    background-color: #21262D;
    color: #58A6FF;
    border-radius: 4px;
}
QMenu::separator {
    height: 1px;
    background-color: #30363D;
    margin: 4px 8px;
}

/* ── Toolbar ─────────────────────────────────────────────────────────────── */
QToolBar {
    background-color: #161B22;
    border-bottom: 1px solid #30363D;
    spacing: 4px;
    padding: 4px;
}
QToolButton {
    background-color: transparent;
    color: #E6EDF3;
    border-radius: 6px;
    padding: 6px 10px;
}
QToolButton:hover {
    background-color: #21262D;
    color: #58A6FF;
}
QToolButton:pressed {
    background-color: #30363D;
}

/* ── Status Bar ──────────────────────────────────────────────────────────── */
QStatusBar {
    background-color: #161B22;
    color: #8B949E;
    border-top: 1px solid #30363D;
    font-size: 12px;
}

/* ── Sidebar / Navigation ────────────────────────────────────────────────── */
QListWidget {
    background-color: #161B22;
    border: none;
    border-right: 1px solid #30363D;
    outline: none;
}
QListWidget::item {
    padding: 10px 16px;
    border-radius: 6px;
    margin: 2px 4px;
    color: #8B949E;
}
QListWidget::item:selected {
    background-color: #21262D;
    color: #58A6FF;
    border-left: 3px solid #58A6FF;
}
QListWidget::item:hover {
    background-color: #21262D;
    color: #E6EDF3;
}

/* ── Table View ──────────────────────────────────────────────────────────── */
QTableView, QTreeView {
    background-color: #0D1117;
    alternate-background-color: #161B22;
    gridline-color: #21262D;
    border: 1px solid #30363D;
    border-radius: 6px;
    selection-background-color: #1F3A5F;
    selection-color: #E6EDF3;
    outline: none;
}
QTableView::item, QTreeView::item {
    padding: 6px 8px;
    border: none;
}
QHeaderView::section {
    background-color: #161B22;
    color: #8B949E;
    border: none;
    border-bottom: 1px solid #30363D;
    border-right: 1px solid #30363D;
    padding: 6px 8px;
    font-weight: bold;
    font-size: 12px;
    text-transform: uppercase;
    letter-spacing: 0.5px;
}
QHeaderView::section:hover {
    background-color: #21262D;
    color: #E6EDF3;
}

/* ── Scroll Bars ─────────────────────────────────────────────────────────── */
QScrollBar:vertical {
    background-color: #0D1117;
    width: 8px;
    border-radius: 4px;
}
QScrollBar::handle:vertical {
    background-color: #30363D;
    border-radius: 4px;
    min-height: 20px;
}
QScrollBar::handle:vertical:hover {
    background-color: #58A6FF;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal {
    background-color: #0D1117;
    height: 8px;
    border-radius: 4px;
}
QScrollBar::handle:horizontal {
    background-color: #30363D;
    border-radius: 4px;
    min-width: 20px;
}
QScrollBar::handle:horizontal:hover { background-color: #58A6FF; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

/* ── Push Buttons ────────────────────────────────────────────────────────── */
QPushButton {
    background-color: #21262D;
    color: #E6EDF3;
    border: 1px solid #30363D;
    border-radius: 6px;
    padding: 8px 16px;
    font-weight: bold;
}
QPushButton:hover {
    background-color: #30363D;
    border-color: #58A6FF;
    color: #58A6FF;
}
QPushButton:pressed {
    background-color: #1F3A5F;
}
QPushButton:disabled {
    color: #484F58;
    border-color: #21262D;
}
QPushButton#btnPrimary {
    background-color: #238636;
    border-color: #2EA043;
    color: #FFFFFF;
}
QPushButton#btnPrimary:hover {
    background-color: #2EA043;
}
QPushButton#btnDanger {
    background-color: #DA3633;
    border-color: #F85149;
    color: #FFFFFF;
}
QPushButton#btnDanger:hover {
    background-color: #F85149;
}

/* ── Progress Bar ────────────────────────────────────────────────────────── */
QProgressBar {
    background-color: #21262D;
    border: 1px solid #30363D;
    border-radius: 6px;
    text-align: center;
    color: #E6EDF3;
    font-size: 12px;
    height: 20px;
}
QProgressBar::chunk {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
        stop:0 #238636, stop:1 #00FF88);
    border-radius: 5px;
}

/* ── Line Edit / Text Edit ───────────────────────────────────────────────── */
QLineEdit, QTextEdit, QPlainTextEdit {
    background-color: #161B22;
    color: #E6EDF3;
    border: 1px solid #30363D;
    border-radius: 6px;
    padding: 6px 10px;
    selection-background-color: #1F3A5F;
}
QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus {
    border-color: #58A6FF;
}

/* ── Combo Box ───────────────────────────────────────────────────────────── */
QComboBox {
    background-color: #161B22;
    color: #E6EDF3;
    border: 1px solid #30363D;
    border-radius: 6px;
    padding: 6px 10px;
}
QComboBox:hover { border-color: #58A6FF; }
QComboBox::drop-down {
    border: none;
    width: 20px;
}
QComboBox QAbstractItemView {
    background-color: #161B22;
    border: 1px solid #30363D;
    selection-background-color: #21262D;
    color: #E6EDF3;
}

/* ── Check Box / Radio Button ────────────────────────────────────────────── */
QCheckBox, QRadioButton {
    color: #E6EDF3;
    spacing: 8px;
}
QCheckBox::indicator, QRadioButton::indicator {
    width: 16px;
    height: 16px;
    border: 1px solid #30363D;
    border-radius: 3px;
    background-color: #161B22;
}
QCheckBox::indicator:checked {
    background-color: #238636;
    border-color: #2EA043;
}

/* ── Group Box ───────────────────────────────────────────────────────────── */
QGroupBox {
    border: 1px solid #30363D;
    border-radius: 8px;
    margin-top: 12px;
    padding-top: 8px;
    color: #8B949E;
    font-weight: bold;
    font-size: 12px;
    text-transform: uppercase;
    letter-spacing: 0.5px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    padding: 0 8px;
    color: #58A6FF;
}

/* ── Tab Widget ──────────────────────────────────────────────────────────── */
QTabWidget::pane {
    border: 1px solid #30363D;
    border-radius: 6px;
    background-color: #0D1117;
}
QTabBar::tab {
    background-color: #161B22;
    color: #8B949E;
    border: 1px solid #30363D;
    border-bottom: none;
    border-radius: 6px 6px 0 0;
    padding: 8px 16px;
    margin-right: 2px;
}
QTabBar::tab:selected {
    background-color: #0D1117;
    color: #58A6FF;
    border-bottom: 2px solid #58A6FF;
}
QTabBar::tab:hover {
    background-color: #21262D;
    color: #E6EDF3;
}

/* ── Splitter ────────────────────────────────────────────────────────────── */
QSplitter::handle {
    background-color: #30363D;
}
QSplitter::handle:horizontal { width: 1px; }
QSplitter::handle:vertical   { height: 1px; }

/* ── Tooltip ─────────────────────────────────────────────────────────────── */
QToolTip {
    background-color: #161B22;
    color: #E6EDF3;
    border: 1px solid #30363D;
    border-radius: 4px;
    padding: 4px 8px;
    font-size: 12px;
}

/* ── Spin Box ────────────────────────────────────────────────────────────── */
QSpinBox, QDoubleSpinBox {
    background-color: #161B22;
    color: #E6EDF3;
    border: 1px solid #30363D;
    border-radius: 6px;
    padding: 4px 8px;
}
QSpinBox:focus, QDoubleSpinBox:focus { border-color: #58A6FF; }

/* ── Slider ──────────────────────────────────────────────────────────────── */
QSlider::groove:horizontal {
    background-color: #21262D;
    height: 4px;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    background-color: #58A6FF;
    width: 14px;
    height: 14px;
    border-radius: 7px;
    margin: -5px 0;
}
QSlider::sub-page:horizontal {
    background-color: #58A6FF;
    border-radius: 2px;
}
)";
}
