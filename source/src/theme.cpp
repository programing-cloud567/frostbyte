#include "theme.h"

#include <QApplication>
#include <QStringList>

namespace {

QVector<ThemeColors> buildThemes()
{
    QVector<ThemeColors> list;

    {
        ThemeColors t;
        t.id = QStringLiteral("newyear");
        t.title = QStringLiteral("Новогодняя ночь");
        t.hint = QStringLiteral("золото, изумруд и лёд на чёрном");
        t.bg = QColor(0x05, 0x07, 0x0A);
        t.panel = QColor(0x08, 0x0C, 0x11);
        t.panelDeep = QColor(0x07, 0x0B, 0x10);
        t.border = QColor(0x16, 0x20, 0x2B);
        t.borderSoft = QColor(0x13, 0x1C, 0x25);
        t.gold = QColor(0xF2, 0xC1, 0x4E);
        t.emerald = QColor(0x38, 0xD3, 0x9F);
        t.ice = QColor(0x7F, 0xD4, 0xFF);
        t.crimson = QColor(0xFF, 0x54, 0x70);
        t.text = QColor(0xDC, 0xE6, 0xF2);
        t.textDim = QColor(0x85, 0x93, 0xA6);
        t.textMuted = QColor(0x5A, 0x67, 0x78);
        t.auroraA = QColor(0x17, 0x5E, 0x4A);
        t.auroraB = QColor(0x1E, 0x3A, 0x7A);
        t.auroraC = QColor(0x6A, 0x4E, 0x1B);
        list.push_back(t);
    }

    {
        ThemeColors t;
        t.id = QStringLiteral("forest");
        t.title = QStringLiteral("Изумрудный лес");
        t.hint = QStringLiteral("хвоя, мох и тёплые угли");
        t.bg = QColor(0x04, 0x0A, 0x08);
        t.panel = QColor(0x07, 0x13, 0x10);
        t.panelDeep = QColor(0x06, 0x10, 0x0D);
        t.border = QColor(0x12, 0x27, 0x1F);
        t.borderSoft = QColor(0x0F, 0x20, 0x19);
        t.gold = QColor(0xA8, 0xE0, 0x63);
        t.emerald = QColor(0x35, 0xE0, 0xA0);
        t.ice = QColor(0x7B, 0xD9, 0xB0);
        t.crimson = QColor(0xE8, 0x6A, 0x4A);
        t.text = QColor(0xD8, 0xEF, 0xE4);
        t.textDim = QColor(0x7F, 0xA3, 0x94);
        t.textMuted = QColor(0x56, 0x7A, 0x6B);
        t.auroraA = QColor(0x0F, 0x5A, 0x3C);
        t.auroraB = QColor(0x1F, 0x7A, 0x5E);
        t.auroraC = QColor(0x3A, 0x5A, 0x16);
        list.push_back(t);
    }

    {
        ThemeColors t;
        t.id = QStringLiteral("gold");
        t.title = QStringLiteral("Золотая полночь");
        t.hint = QStringLiteral("янтарь и медь на угле");
        t.bg = QColor(0x0A, 0x08, 0x05);
        t.panel = QColor(0x12, 0x0E, 0x08);
        t.panelDeep = QColor(0x10, 0x0C, 0x06);
        t.border = QColor(0x2A, 0x21, 0x14);
        t.borderSoft = QColor(0x22, 0x1A, 0x0F);
        t.gold = QColor(0xFF, 0xC8, 0x5C);
        t.emerald = QColor(0xE0, 0xA0, 0x3A);
        t.ice = QColor(0xFF, 0xE3, 0xA8);
        t.crimson = QColor(0xFF, 0x6A, 0x4D);
        t.text = QColor(0xF5, 0xE9, 0xD6);
        t.textDim = QColor(0xB7, 0xA4, 0x8A);
        t.textMuted = QColor(0x7B, 0x6C, 0x58);
        t.auroraA = QColor(0x6B, 0x3F, 0x12);
        t.auroraB = QColor(0x8A, 0x5A, 0x1C);
        t.auroraC = QColor(0x3A, 0x2A, 0x10);
        list.push_back(t);
    }

    {
        ThemeColors t;
        t.id = QStringLiteral("ice");
        t.title = QStringLiteral("Ледяная синь");
        t.hint = QStringLiteral("арктика и голубой лёд");
        t.bg = QColor(0x04, 0x07, 0x0D);
        t.panel = QColor(0x07, 0x0D, 0x16);
        t.panelDeep = QColor(0x06, 0x0B, 0x12);
        t.border = QColor(0x16, 0x28, 0x3A);
        t.borderSoft = QColor(0x12, 0x23, 0x34);
        t.gold = QColor(0xBF, 0xE4, 0xFF);
        t.emerald = QColor(0x6F, 0xD3, 0xFF);
        t.ice = QColor(0x9F, 0xE9, 0xFF);
        t.crimson = QColor(0xFF, 0x6E, 0x8A);
        t.text = QColor(0xDC, 0xEB, 0xF7);
        t.textDim = QColor(0x82, 0x99, 0xAC);
        t.textMuted = QColor(0x58, 0x70, 0x7F);
        t.auroraA = QColor(0x0C, 0x3A, 0x5A);
        t.auroraB = QColor(0x10, 0x48, 0x7A);
        t.auroraC = QColor(0x14, 0x30, 0x4F);
        list.push_back(t);
    }

    {
        ThemeColors t;
        t.id = QStringLiteral("aurora");
        t.title = QStringLiteral("Полярное сияние");
        t.hint = QStringLiteral("фиолет и бирюза");
        t.bg = QColor(0x07, 0x05, 0x0C);
        t.panel = QColor(0x0B, 0x08, 0x13);
        t.panelDeep = QColor(0x0A, 0x07, 0x10);
        t.border = QColor(0x24, 0x1C, 0x33);
        t.borderSoft = QColor(0x1D, 0x16, 0x30);
        t.gold = QColor(0xC9, 0xA7, 0xFF);
        t.emerald = QColor(0x4D, 0xE0, 0xC8);
        t.ice = QColor(0x8A, 0xA8, 0xFF);
        t.crimson = QColor(0xFF, 0x6F, 0xA5);
        t.text = QColor(0xE6, 0xDD, 0xF5);
        t.textDim = QColor(0x9C, 0x90, 0xB5);
        t.textMuted = QColor(0x6D, 0x62, 0x85);
        t.auroraA = QColor(0x3A, 0x1E, 0x6B);
        t.auroraB = QColor(0x14, 0x4A, 0x6B);
        t.auroraC = QColor(0x2A, 0x14, 0x50);
        list.push_back(t);
    }

    return list;
}

QString g_currentId = QStringLiteral("newyear");

QString apply(const QString& raw, const ThemeColors& t)
{
    QString s = raw;
    // Важно: длинные токены подставляются раньше коротких,
    // иначе @panel съест начало @panelDeep.
    const QVector<QPair<QString, QColor>> tokens = {
        { "@panelDeep", t.panelDeep },  { "@borderSoft", t.borderSoft },
        { "@textMuted", t.textMuted },  { "@textDim", t.textDim },
        { "@panel", t.panel },          { "@border", t.border },
        { "@text", t.text },            { "@emerald", t.emerald },
        { "@crimson", t.crimson },      { "@gold", t.gold },
        { "@ice", t.ice },              { "@bg", t.bg }
    };
    for (const auto& pair : tokens)
        s.replace(pair.first, pair.second.name());
    return s;
}

} // namespace

const QVector<ThemeColors>& theme::all()
{
    static const QVector<ThemeColors> themes = buildThemes();
    return themes;
}

const ThemeColors& theme::byId(const QString& id)
{
    for (const ThemeColors& t : all()) {
        if (t.id == id)
            return t;
    }
    return all().first();
}

const ThemeColors& theme::current()
{
    return byId(g_currentId);
}

void theme::setCurrent(const QString& id)
{
    g_currentId = byId(id).id;
}

QString theme::styleSheet()
{
    const ThemeColors& t = current();

    static const char* raw = R"QSS(
* {
    font-family: "Segoe UI Variable Text", "Segoe UI", "Inter", sans-serif;
    font-size: 13px;
    color: @text;
    outline: none;
}
QWidget { background: transparent; }

QLabel#BarIcon { color: @ice; font-size: 15px; }
QLabel#BarTitle {
    color: @gold;
    font-size: 11px;
    font-weight: 800;
    letter-spacing: 4px;
}
QLabel#BarSuffix {
    color: @textMuted;
    font-size: 11px;
    letter-spacing: 1px;
}
QPushButton#WinBtn, QPushButton#WinClose {
    background: transparent;
    border: none;
    border-radius: 6px;
    color: @textDim;
    font-size: 13px;
    font-weight: 700;
    padding: 0;
}
QPushButton#WinBtn:hover { background: @panel; color: @gold; }
QPushButton#WinBtn:pressed { background: @panelDeep; }
QPushButton#WinClose:hover { background: @crimson; color: @bg; }
QPushButton#WinClose:pressed { background: @crimson; color: @bg; }

QLabel#Title {    color: @gold;
    font-size: 36px;
    font-weight: 800;
    letter-spacing: 10px;
}
QLabel#TitleFrost {
    color: @ice;
    font-size: 30px;
}
QLabel#Subtitle {
    color: @textDim;
    font-size: 11px;
    font-weight: 600;
    letter-spacing: 3px;
}
QLabel#StatValue {
    color: @gold;
    font-size: 15px;
    font-weight: 700;
}
QLabel#StatHint {
    color: @textMuted;
    font-size: 10px;
    font-weight: 600;
    letter-spacing: 2px;
}
QLabel#StatusBar {
    color: @textDim;
    font-size: 12px;
    letter-spacing: 1px;
}

QFrame#Panel {
    background: @panel;
    border: 1px solid @border;
    border-radius: 16px;
}
QFrame#PanelSoft {
    background: @panelDeep;
    border: 1px solid @borderSoft;
    border-radius: 14px;
}

QLineEdit#Search {
    background: @panelDeep;
    border: 1px solid @border;
    border-radius: 10px;
    padding: 10px 14px 10px 34px;
    color: @text;
    font-size: 13px;
    selection-background-color: @gold;
}
QLineEdit#Search:focus { border: 1px solid @gold; }

QPushButton#Ghost {
    background: @panelDeep;
    border: 1px solid @border;
    border-radius: 10px;
    padding: 9px 16px;
    color: @textDim;
    font-size: 12px;
    font-weight: 600;
}
QPushButton#Ghost:hover {
    border-color: @gold;
    color: @gold;
}
QPushButton#Ghost:pressed { background: @bg; }
QPushButton#Ghost:disabled { color: @textMuted; border-color: @borderSoft; }

QPushButton#Gear {
    background: @panel;
    border: 1px solid @border;
    border-radius: 21px;
    color: @textDim;
    font-size: 20px;
    padding-bottom: 2px;
}
QPushButton#Gear:hover {
    border-color: @gold;
    color: @gold;
}
QPushButton#Gear:pressed { background: @panelDeep; }

QPushButton#Soft {
    background: @panelDeep;
    border: 1px solid @ice;
    border-radius: 14px;
    color: @ice;
    font-size: 13px;
    font-weight: 700;
    letter-spacing: 2px;
    padding: 0 26px;
}
QPushButton#Soft:hover { border-color: @emerald; color: @emerald; }
QPushButton#Soft:pressed { background: @bg; }
QPushButton#Soft:disabled { color: @textMuted; border-color: @borderSoft; background: @bg; }

QPushButton#Hard {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
        stop:0 @gold, stop:0.55 @emerald, stop:1 @crimson);
    border: none;
    border-radius: 14px;
    color: @bg;
    font-size: 13px;
    font-weight: 800;
    letter-spacing: 2px;
    padding: 0 26px;
}
QPushButton#Hard:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
        stop:0 @ice, stop:0.55 @gold, stop:1 @crimson);
}
QPushButton#Hard:pressed { background: @gold; }
QPushButton#Hard:disabled {
    background: @panel;
    color: @textMuted;
}

QPushButton#Kill {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
        stop:0 @crimson, stop:1 #6E1630);
    border: none;
    border-radius: 14px;
    color: #FFF1F4;
    font-size: 13px;
    font-weight: 800;
    letter-spacing: 3px;
    padding: 0 24px;
}
QPushButton#Kill:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
        stop:0 #FF7A8E, stop:1 #A3304C);
}
QPushButton#Kill:pressed {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
        stop:0 #C33A55, stop:1 #4E0F22);
}
QPushButton#Kill:disabled {
    background: @panel;
    color: @textMuted;
}

QTableWidget {
    background: @panelDeep;
    border: none;
    border-radius: 12px;
    color: @text;
    gridline-color: transparent;
    selection-background-color: @panel;
    selection-color: @gold;
    alternate-background-color: @bg;
}
QTableWidget::item {
    padding: 6px 8px;
    border: none;
}
QTableWidget::item:selected { background: @panel; }

QHeaderView { background: transparent; }
QHeaderView::section {
    background: @panelDeep;
    color: @textMuted;
    border: none;
    border-bottom: 1px solid @border;
    padding: 10px 8px;
    font-size: 10px;
    font-weight: 700;
    letter-spacing: 1px;
}

QTableWidget::indicator {
    width: 16px;
    height: 16px;
    border-radius: 4px;
    border: 1px solid @border;
    background: @bg;
}
QTableWidget::indicator:hover { border-color: @gold; }
QTableWidget::indicator:checked {
    background: @gold;
    border: 1px solid @gold;
}

QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 4px 2px 4px 2px;
}
QScrollBar::handle:vertical {
    background: @border;
    border-radius: 5px;
    min-height: 40px;
}
QScrollBar::handle:vertical:hover { background: @gold; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px 4px 2px 4px;
}
QScrollBar::handle:horizontal {
    background: @border;
    border-radius: 5px;
    min-width: 40px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

QTextEdit#Log {
    background: @bg;
    border: none;
    border-radius: 12px;
    color: @textDim;
    font-family: "Cascadia Mono", "Consolas", monospace;
    font-size: 11px;
    padding: 8px 10px;
    selection-background-color: @gold;
}

QCheckBox { color: @textDim; font-size: 12px; spacing: 8px; }
QCheckBox::indicator {
    width: 15px; height: 15px; border-radius: 4px;
    border: 1px solid @border; background: @bg;
}
QCheckBox::indicator:checked { background: @emerald; border-color: @emerald; }

QToolTip {
    background: @panel;
    color: @text;
    border: 1px solid @border;
    padding: 6px 8px;
}
)QSS";

    return apply(QString::fromUtf8(raw), t);
}

QString theme::dialogStyleSheet()
{
    const ThemeColors& t = current();

    static const char* raw = R"QSS(
QDialog#SettingsDialog {
    background: @bg;
}
QDialog { background: @bg; }
QMessageBox { background: @bg; }
QMessageBox QLabel { color: @text; font-size: 13px; }
QMessageBox QPushButton {
    background: @panelDeep;
    border: 1px solid @border;
    border-radius: 8px;
    color: @text;
    padding: 7px 20px;
    min-width: 92px;
}
QMessageBox QPushButton:hover { border-color: @gold; color: @gold; }
QWidget#DialogSurface { background: @bg; }
QLabel#DialogTitle {
    color: @gold;
    font-size: 20px;
    font-weight: 800;
    letter-spacing: 3px;
}
QLabel#DialogHint {
    color: @textMuted;
    font-size: 11px;
    letter-spacing: 1px;
}
QLabel#SectionHint {
    color: @textMuted;
    font-size: 11px;
}
QTabWidget::pane {
    border: 1px solid @border;
    border-radius: 14px;
    background: @panel;
    top: -1px;
}
QTabBar::tab {
    background: transparent;
    color: @textDim;
    padding: 9px 18px;
    margin-right: 6px;
    border: 1px solid transparent;
    border-radius: 10px;
    font-size: 12px;
    font-weight: 600;
}
QTabBar::tab:selected {
    color: @gold;
    border-color: @gold;
    background: @panelDeep;
}
QTabBar::tab:hover { color: @text; }

QPushButton#ThemeCard {
    background: @panelDeep;
    border: 1px solid @border;
    border-radius: 12px;
    padding: 10px;
    text-align: left;
    color: @textDim;
    font-size: 12px;
    font-weight: 600;
}
QPushButton#ThemeCard:hover { border-color: @gold; color: @text; }
QPushButton#ThemeCard:checked {
    border: 1px solid @gold;
    background: @panel;
    color: @gold;
}

QPushButton#Primary {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 @gold, stop:1 @crimson);
    border: none;
    border-radius: 10px;
    color: @bg;
    font-weight: 800;
    padding: 9px 22px;
}
QPushButton#Secondary {
    background: @panelDeep;
    border: 1px solid @border;
    border-radius: 10px;
    color: @textDim;
    padding: 9px 18px;
}
QPushButton#Secondary:hover { border-color: @gold; color: @gold; }

QTableWidget#EngineTable {
    background: @panelDeep;
    border: 1px solid @borderSoft;
    border-radius: 10px;
    color: @text;
    gridline-color: transparent;
    selection-background-color: @panel;
    selection-color: @gold;
}
QTableWidget#EngineTable::item { padding: 4px 6px; }
QHeaderView::section {
    background: @panelDeep;
    color: @textMuted;
    border: none;
    border-bottom: 1px solid @border;
    padding: 8px 6px;
    font-size: 10px;
    font-weight: 700;
}

QSpinBox {
    background: @panelDeep;
    border: 1px solid @border;
    border-radius: 8px;
    color: @text;
    padding: 6px 8px;
    min-width: 64px;
}
QSpinBox:focus { border-color: @gold; }
QSpinBox::up-button, QSpinBox::down-button { width: 16px; background: transparent; border: none; }
QSpinBox::up-arrow { image: none; border-left: 4px solid transparent; border-right: 4px solid transparent; border-bottom: 5px solid @textDim; }
QSpinBox::down-arrow { image: none; border-left: 4px solid transparent; border-right: 4px solid transparent; border-top: 5px solid @textDim; }

QComboBox {
    background: @panelDeep;
    border: 1px solid @border;
    border-radius: 8px;
    color: @text;
    padding: 6px 10px;
}
QComboBox:focus { border-color: @gold; }
QComboBox QAbstractItemView {
    background: @panel;
    border: 1px solid @border;
    color: @text;
    selection-background-color: @panelDeep;
    selection-color: @gold;
}

QCheckBox { color: @textDim; font-size: 12px; spacing: 9px; }
QCheckBox::indicator {
    width: 16px; height: 16px; border-radius: 4px;
    border: 1px solid @border; background: @bg;
}
QCheckBox::indicator:checked { background: @emerald; border-color: @emerald; }
)QSS";

    return apply(QString::fromUtf8(raw), t);
}
