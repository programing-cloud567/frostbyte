#include "titlebar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPushButton>

#include "theme.h"

TitleBar::TitleBar(QWidget* parent)
    : QWidget(parent)
{
    setFixedHeight(38);
    setObjectName(QStringLiteral("TitleBar"));

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 0, 8, 0);
    layout->setSpacing(8);

    m_icon = new QLabel(QStringLiteral("❄"));
    m_icon->setObjectName(QStringLiteral("BarIcon"));
    m_icon->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    m_title = new QLabel(QStringLiteral("FROSTBYTE"));
    m_title->setObjectName(QStringLiteral("BarTitle"));
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    m_suffix = new QLabel(QStringLiteral("новогодний диспетчер процессов"));
    m_suffix->setObjectName(QStringLiteral("BarSuffix"));
    m_suffix->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    auto* minimize = new QPushButton(QStringLiteral("–"));
    minimize->setObjectName(QStringLiteral("WinBtn"));
    minimize->setCursor(Qt::PointingHandCursor);
    minimize->setFixedSize(38, 26);
    minimize->setToolTip(QStringLiteral("Свернуть"));

    auto* maximize = new QPushButton(QStringLiteral("□"));
    maximize->setObjectName(QStringLiteral("WinBtn"));
    maximize->setCursor(Qt::PointingHandCursor);
    maximize->setFixedSize(38, 26);
    maximize->setToolTip(QStringLiteral("Развернуть"));

    auto* close = new QPushButton(QStringLiteral("✕"));
    close->setObjectName(QStringLiteral("WinClose"));
    close->setCursor(Qt::PointingHandCursor);
    close->setFixedSize(38, 26);
    close->setToolTip(QStringLiteral("Закрыть"));

    m_minimize = minimize;
    m_maximize = maximize;
    m_close = close;

    layout->addWidget(m_icon);
    layout->addWidget(m_title);
    layout->addWidget(m_suffix);
    layout->addStretch(1);
    layout->addWidget(minimize);
    layout->addWidget(maximize);
    layout->addWidget(close);

    connect(minimize, &QPushButton::clicked, this, &TitleBar::minimizeRequested);
    connect(maximize, &QPushButton::clicked, this, &TitleBar::maximizeRequested);
    connect(close, &QPushButton::clicked, this, &TitleBar::closeRequested);
}

void TitleBar::setMaximized(bool on)
{
    m_maximize->setText(on ? QStringLiteral("❐") : QStringLiteral("□"));
    m_maximize->setToolTip(on ? QStringLiteral("Восстановить") : QStringLiteral("Развернуть"));
}

bool TitleBar::isInteractiveAt(const QPoint& pos) const
{
    return childAt(pos) != nullptr;
}

void TitleBar::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const ThemeColors& t = theme::current();
    const qreal y = height() - 1.0;

    // Мягкое затемнение сверху, чтобы название читалось поверх сияния и снега.
    QLinearGradient wash(0, 0, 0, height());
    QColor top = t.bg;
    top.setAlpha(205);
    QColor bottom = t.bg;
    bottom.setAlpha(0);
    wash.setColorAt(0.0, top);
    wash.setColorAt(0.7, bottom);
    wash.setColorAt(1.0, bottom);
    painter.fillRect(rect(), wash);

    QLinearGradient line(0, 0, width(), 0);
    QColor accent = t.gold;
    accent.setAlpha(140);
    QColor soft = t.border;
    soft.setAlpha(120);
    QColor none = t.border;
    none.setAlpha(0);

    line.setColorAt(0.0, none);
    line.setColorAt(0.12, accent);
    line.setColorAt(0.55, soft);
    line.setColorAt(1.0, none);

    painter.setPen(QPen(QBrush(line), 1.0));
    painter.drawLine(QPointF(0, y), QPointF(width(), y));
}
