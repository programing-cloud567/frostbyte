#pragma once

#include <QColor>
#include <QString>
#include <QVector>

struct ThemeColors {
    QString id;
    QString title;
    QString hint;

    QColor bg;
    QColor panel;
    QColor panelDeep;
    QColor border;
    QColor borderSoft;
    QColor gold;
    QColor emerald;
    QColor ice;
    QColor crimson;
    QColor text;
    QColor textDim;
    QColor textMuted;

    // Цвета полярного сияния: A — основной, B — холодный, C — тёплый.
    QColor auroraA;
    QColor auroraB;
    QColor auroraC;
};

namespace theme {

const QVector<ThemeColors>& all();
const ThemeColors& byId(const QString& id);
const ThemeColors& current();
void setCurrent(const QString& id);

QString styleSheet();
QString dialogStyleSheet();

} // namespace theme
