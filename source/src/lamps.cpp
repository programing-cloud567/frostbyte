#include "lamps.h"

#include <QHelpEvent>
#include <QPainter>
#include <QRadialGradient>
#include <QToolTip>
#include <QtMath>

#include "theme.h"

LampBar::LampBar(int count, QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_NoSystemBackground, true);
    setMouseTracking(true);
    setCount(count);

    connect(&m_timer, &QTimer::timeout, this, &LampBar::step);
    m_timer.start(45);
}

void LampBar::setCount(int count)
{
    m_lamps.clear();
    m_lamps.resize(qMax(1, count));
    for (int i = 0; i < m_lamps.size(); ++i)
        m_lamps[i].phase = i * 0.7;
    updateGeometry();
    update();
}

void LampBar::setNames(const QStringList& titles, const QStringList& roles)
{
    m_titles = titles;
    m_roles = roles;
}

void LampBar::setReadyCount(int ready)
{
    m_ready = ready;
    update();
}

void LampBar::pulse(int index)
{
    if (index < 0 || index >= m_lamps.size())
        return;
    m_lamps[index].glow = 1.0;
    update();
}

void LampBar::step()
{
    m_time += 0.045;
    bool changed = false;
    for (Lamp& lamp : m_lamps) {
        if (lamp.glow > 0.01) {
            lamp.glow *= 0.90;
            changed = true;
        } else if (lamp.glow != 0.0) {
            lamp.glow = 0.0;
            changed = true;
        }
    }
    if (changed)
        update();
}

int LampBar::lampAt(const QPoint& pos) const
{
    const int index = static_cast<int>((pos.x() - 8.0) / 18.0);
    if (index < 0 || index >= m_lamps.size())
        return -1;
    return index;
}

bool LampBar::event(QEvent* event)
{
    if (event->type() == QEvent::ToolTip) {
        auto* help = static_cast<QHelpEvent*>(event);
        const int index = lampAt(help->pos());
        if (index >= 0) {
            const QString title = index < m_titles.size() ? m_titles[index]
                                                          : QStringLiteral("движок %1").arg(index + 1);
            const QString role = index < m_roles.size() ? m_roles[index] : QString();
            const QString text = QStringLiteral("№%1 · %2\n%3").arg(index + 1).arg(title, role);
            QToolTip::showText(help->globalPos(), text, this);
            return true;
        }
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    if (event->type() == QEvent::MouseMove) {
        const auto* me = static_cast<QMouseEvent*>(event);
        const int index = lampAt(me->pos());
        if (index != m_hover) {
            m_hover = index;
            update();
        }
    }
    return QWidget::event(event);
}

void LampBar::leaveEvent(QEvent* event)
{
    Q_UNUSED(event)
    m_hover = -1;
    update();
}

void LampBar::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const ThemeColors& t = theme::current();
    const qreal spacing = 18.0;
    const qreal cy = height() / 2.0;

    for (int i = 0; i < m_lamps.size(); ++i) {
        const Lamp& lamp = m_lamps[i];
        const qreal cx = 8.0 + i * spacing;
        const bool ready = i < m_ready;
        const bool hovered = (i == m_hover);

        QColor base = ready ? t.gold : t.border;
        const qreal breathe = ready ? 0.35 + 0.25 * (0.5 + 0.5 * qSin(m_time * 1.8 + lamp.phase)) : 0.12;
        const qreal intensity = qBound(0.0, breathe + lamp.glow * 0.9, 1.0);

        QRadialGradient halo(QPointF(cx, cy), hovered ? 13.0 : 9.0);
        QColor inner = base;
        inner.setAlphaF(0.55 * intensity + (hovered ? 0.15 : 0.0));
        QColor outer = base;
        outer.setAlphaF(0.0);
        halo.setColorAt(0.0, inner);
        halo.setColorAt(1.0, outer);
        painter.setPen(Qt::NoPen);
        painter.setBrush(halo);
        const qreal haloR = hovered ? 13.0 : 9.0;
        painter.drawEllipse(QPointF(cx, cy), haloR, haloR);

        QColor core = base;
        core.setAlphaF(ready ? 0.55 + 0.45 * intensity : 0.30);
        painter.setBrush(core);
        const qreal r = 2.6 + 1.2 * lamp.glow + (hovered ? 0.8 : 0.0);
        painter.drawEllipse(QPointF(cx, cy), r, r);
    }
}
