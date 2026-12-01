#pragma once

#include <QWidget>
#include <QVector>
#include <QStringList>
#include <QTimer>

// Лампочки движков: по одной на каждый поднятый движок.
// Наведение показывает, за что движок отвечает.
class LampBar : public QWidget
{
    Q_OBJECT
public:
    explicit LampBar(int count, QWidget* parent = nullptr);

    void setCount(int count);
    void setNames(const QStringList& titles, const QStringList& roles);
    void pulse(int index);
    void setReadyCount(int ready);

    QSize sizeHint() const override { return QSize(m_lamps.size() * 18 + 10, 26); }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void step();
    int lampAt(const QPoint& pos) const;

    struct Lamp {
        qreal glow = 0.0;
        qreal phase = 0.0;
    };

    QVector<Lamp> m_lamps;
    QStringList m_titles;
    QStringList m_roles;
    int m_ready = 0;
    int m_hover = -1;
    QTimer m_timer;
    double m_time = 0.0;
};
