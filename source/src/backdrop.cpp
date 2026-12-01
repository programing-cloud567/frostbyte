#include "backdrop.h"

#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QRadialGradient>
#include <QLinearGradient>
#include <QtMath>
#include <QRandomGenerator>

#include "theme.h"

namespace {

qreal rand01()
{
    return QRandomGenerator::global()->generateDouble();
}

} // namespace

Backdrop::Backdrop(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setFocusPolicy(Qt::NoFocus);

    tryEnableD3D();
    buildSprites();

    connect(&m_timer, &QTimer::timeout, this, &Backdrop::tick);
    m_timer.start(33);
}

void Backdrop::tryEnableD3D()
{
#ifdef FROSTBYTE_D3D11
    if (m_useD3D)
        return;
    if (m_aurora.init()) {
        m_useD3D = true;
        m_renderer = QStringLiteral("DirectX 11");
        m_shortRenderer = QStringLiteral("DIRECTX 11");
    } else {
        m_useD3D = false;
        m_d3dError = m_aurora.lastError();
        m_renderer = QStringLiteral("Qt (raster) · D3D11: %1").arg(m_d3dError);
        m_shortRenderer = QStringLiteral("QT RASTER");
    }
#endif
}

void Backdrop::applySettings(const AppSettings& settings)
{
    m_snow = settings.snowEnabled;
    m_density = settings.snowDensity;

    if (settings.animateBackground != m_animate) {
        m_animate = settings.animateBackground;
        if (m_animate) m_timer.start(33);
        else m_timer.stop();
    }

#ifdef FROSTBYTE_D3D11
    if (settings.useD3D11) {
        tryEnableD3D();
    } else if (m_useD3D) {
        m_aurora.shutdown();
        m_useD3D = false;
        m_auroraImage = QImage();
        m_renderer = QStringLiteral("Qt (raster)");
        m_shortRenderer = QStringLiteral("QT RASTER");
    }
#else
    Q_UNUSED(settings)
#endif

    rebuild(width(), height());
    update();
}

void Backdrop::setTopInset(qreal inset)
{
    m_topInset = inset;
    update();
}

// Порывы ветра: сумма медленных волн даёт «дыхание» метели.
qreal Backdrop::windAt(qreal t) const
{
    return 16.0 + 13.0 * qSin(t * 0.23) + 7.0 * qSin(t * 0.61 + 1.7) + 4.0 * qSin(t * 1.31 + 0.4);
}

// Спрайты снежинок: мягкое ядро и плавный ореол вместо жёсткого кружка.
// Чем ближе план, тем шире размытие — получается глубина резкости.
void Backdrop::buildSprites()
{
    m_sprites.clear();
    const int size = 128;

    for (int level = 0; level < 4; ++level) {
        QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);

        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const qreal core = 0.46 - level * 0.07;
        const qreal mid = core + (1.0 - core) * 0.45;

        QRadialGradient gradient(QPointF(size / 2.0, size / 2.0), size / 2.0);
        gradient.setColorAt(0.0, QColor(255, 255, 255, 255));
        gradient.setColorAt(core, QColor(248, 252, 255, 236));
        gradient.setColorAt(mid, QColor(236, 246, 255, 96));
        gradient.setColorAt(0.92, QColor(226, 240, 255, 26));
        gradient.setColorAt(1.0, QColor(255, 255, 255, 0));

        painter.setPen(Qt::NoPen);
        painter.setBrush(gradient);
        painter.drawEllipse(QRectF(0, 0, size, size));
        painter.end();

        m_sprites.push_back(image);
    }
}

void Backdrop::rebuild(int w, int h)
{
    if (w <= 0 || h <= 0)
        return;

    m_flakes.clear();
    if (m_snow) {
        const qreal factor = (m_density == 0) ? 0.55 : (m_density == 2 ? 1.9 : 1.0);
        const int snowCount = qBound(40, static_cast<int>((w * h) / 5200.0 * factor), 620);
        m_flakes.reserve(snowCount);
        for (int i = 0; i < snowCount; ++i) {
            Flake f;
            f.x = rand01() * w;
            f.y = rand01() * h;
            f.z = qPow(rand01(), 1.7);              // далёких больше, близких меньше
            f.radius = 0.7 + 3.4 * f.z * f.z;
            f.speed = 12.0 + 95.0 * f.z;
            f.sway = 4.0 + 10.0 * f.z;
            f.phase = rand01() * 6.28318;
            f.alpha = 0.22 + 0.62 * f.z;
            f.sprite = f.z < 0.22 ? 0 : f.z < 0.48 ? 1 : f.z < 0.76 ? 2 : 3;
            m_flakes.push_back(f);
        }
    }

    if (m_stars.isEmpty() || m_stars.first().x() > w || m_stars.first().y() > h) {
        m_stars.clear();
        m_starPhase.clear();
        const int starCount = qBound(30, (w * h) / 32000, 140);
        for (int i = 0; i < starCount; ++i) {
            m_stars.push_back(QPointF(rand01() * w, rand01() * h));
            m_starPhase.push_back(rand01() * 6.28);
        }
    }
}

void Backdrop::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    m_stars.clear();
    m_starPhase.clear();
    rebuild(event->size().width(), event->size().height());
}

void Backdrop::tick()
{
    ++m_frame;
    m_time += 0.033;

    const qreal dt = 0.033;
    const int h = height();
    const int w = width();
    const qreal wind = windAt(m_time);

    for (Flake& f : m_flakes) {
        // Ближние несутся быстрее и сильнее реагируют на ветер.
        f.y += f.speed * dt;
        f.x += (wind * (0.30 + 0.70 * f.z)
                + qSin(m_time * (0.7 + 0.9 * f.z) + f.phase) * f.sway) * dt;

        if (f.y > h + 12.0) {
            f.y = -12.0;
            f.x = rand01() * w;
        }
        if (f.x < -14.0)
            f.x = w + 14.0;
        else if (f.x > w + 14.0)
            f.x = -14.0;
    }

#ifdef FROSTBYTE_D3D11
    if (m_useD3D && (m_frame % 2) == 0) {
        const ThemeColors& t = theme::current();
        m_aurora.setColors(t.auroraA, t.auroraB, t.auroraC);
        if (!m_aurora.render(m_time, &m_auroraImage)) {
            m_useD3D = false;
            m_shortRenderer = QStringLiteral("QT RASTER");
        }
    }
#endif

    update();
}

void Backdrop::paintAuroraQt(QPainter& painter, const QRect& rect)
{
    painter.save();
    painter.setCompositionMode(QPainter::CompositionMode_Plus);
    painter.setPen(Qt::NoPen);

    const qreal w = rect.width();
    const qreal h = rect.height();
    const ThemeColors& t = theme::current();
    const qreal time = m_animate ? m_time : 0.0;

    struct Glow {
        qreal x, y, radius;
        QColor color;
    };

    QColor a = t.auroraA;
    a.setAlpha(70);
    QColor b = t.auroraB;
    b.setAlpha(66);
    QColor c = t.auroraC;
    c.setAlpha(52);

    QVector<Glow> glows = {
        { w * (0.24 + 0.05 * qSin(time * 0.23)), h * 0.10, w * 0.55, a },
        { w * (0.72 + 0.05 * qCos(time * 0.19)), h * 0.16, w * 0.50, b },
        { w * (0.50 + 0.06 * qSin(time * 0.13 + 1.2)), h * 0.46, w * 0.42, c }
    };

    for (const Glow& g : glows) {
        QRadialGradient gradient(QPointF(g.x, g.y), g.radius);
        gradient.setColorAt(0.0, g.color);
        QColor edge = g.color;
        edge.setAlpha(0);
        gradient.setColorAt(1.0, edge);
        painter.setBrush(gradient);
        painter.drawEllipse(QPointF(g.x, g.y), g.radius, g.radius * 0.75);
    }

    painter.restore();
}

void Backdrop::paintStars(QPainter& painter, const QRect& rect)
{
    Q_UNUSED(rect)
    const ThemeColors& t = theme::current();
    painter.save();
    painter.setPen(Qt::NoPen);
    for (int i = 0; i < m_stars.size(); ++i) {
        const qreal twinkle = 0.35 + 0.65 * (0.5 + 0.5 * qSin(m_time * 1.6 + m_starPhase[i]));
        QColor c = t.text;
        c.setAlphaF(0.08 + 0.28 * twinkle);
        painter.setBrush(c);
        const qreal r = 0.6 + 0.8 * twinkle;
        painter.drawEllipse(m_stars[i], r, r);
    }
    painter.restore();
}

void Backdrop::paintGarland(QPainter& painter, int width)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const ThemeColors& t = theme::current();
    const QColor bulbs[4] = { t.gold, t.emerald, t.crimson, t.ice };

    const qreal baseY = 18.0 + m_topInset;
    const qreal amp = 10.0;
    const qreal step = 46.0;

    QPainterPath wire;
    wire.moveTo(-10.0, baseY + amp * qSin(-10.0 / 120.0));
    for (qreal x = -10.0; x <= width + 10.0; x += 6.0)
        wire.lineTo(x, baseY + amp * qSin(x / 120.0));

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(t.border, 1.4));
    painter.drawPath(wire);

    int index = 0;
    for (qreal x = 12.0; x < width; x += step, ++index) {
        const qreal y = baseY + amp * qSin(x / 120.0) + 4.0;
        const qreal blink = 0.45 + 0.55 * (0.5 + 0.5 * qSin(m_time * 2.4 + index * 0.8));
        QColor color = bulbs[index % 4];

        QRadialGradient halo(QPointF(x, y), 16.0);
        QColor inner = color;
        inner.setAlphaF(0.55 * blink);
        QColor outer = color;
        outer.setAlphaF(0.0);
        halo.setColorAt(0.0, inner);
        halo.setColorAt(1.0, outer);
        painter.setPen(Qt::NoPen);
        painter.setBrush(halo);
        painter.drawEllipse(QPointF(x, y), 16.0, 16.0);

        QColor core = color;
        core.setAlphaF(0.55 + 0.45 * blink);
        painter.setBrush(core);
        painter.drawEllipse(QPointF(x, y), 2.6, 2.6);
    }

    painter.restore();
}

void Backdrop::paintSnow(QPainter& painter)
{
    if (m_sprites.isEmpty() || m_flakes.isEmpty())
        return;

    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    for (const Flake& f : m_flakes) {
        // Спрайт мягкий: ядро занимает примерно пятую часть, поэтому рисуем с запасом.
        const qreal side = qMax(1.8, f.radius * 5.2);
        const QRectF target(f.x - side / 2.0, f.y - side / 2.0, side, side);

        painter.setOpacity(f.alpha);
        painter.drawImage(target, m_sprites[f.sprite]);
    }

    painter.setOpacity(1.0);
    painter.restore();
}

void Backdrop::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRect r = rect();
    const ThemeColors& t = theme::current();

    QLinearGradient base(0, 0, 0, r.height());
    base.setColorAt(0.0, t.bg.lighter(115));
    base.setColorAt(0.45, t.bg);
    base.setColorAt(1.0, t.bg.darker(115));
    painter.fillRect(r, base);

#ifdef FROSTBYTE_D3D11
    if (m_useD3D && !m_auroraImage.isNull()) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.setOpacity(0.92);
        painter.drawImage(r, m_auroraImage);
        painter.setOpacity(1.0);
    } else {
        paintAuroraQt(painter, r);
    }
#else
    paintAuroraQt(painter, r);
#endif

    paintStars(painter, r);
    paintGarland(painter, r.width());
    paintSnow(painter);
}
