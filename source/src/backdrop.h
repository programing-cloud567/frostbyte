#pragma once

#include <QWidget>
#include <QVector>
#include <QImage>
#include <QPixmap>
#include <QTimer>

#include "settings.h"

#ifdef FROSTBYTE_D3D11
#include "aurora_d3d11.h"
#endif

// Фон окна: полярное сияние (DirectX 11, если доступен), звёзды,
// гирлянда и снег. Живёт под панелями интерфейса.
class Backdrop : public QWidget
{
    Q_OBJECT
public:
    explicit Backdrop(QWidget* parent = nullptr);

    QString rendererName() const { return m_renderer; }
    QString shortRenderer() const { return m_shortRenderer; }

    void applySettings(const AppSettings& settings);

    // Отступ сверху под свою полосу заголовка, чтобы гирлянда не лезла на неё.
    void setTopInset(qreal inset);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    struct Flake {
        qreal x = 0.0;
        qreal y = 0.0;
        qreal z = 0.5;        // глубина: 0 — далеко, 1 — перед носом
        qreal radius = 1.0;
        qreal speed = 20.0;
        qreal sway = 6.0;
        qreal phase = 0.0;
        qreal alpha = 0.5;
        int sprite = 0;
    };

    void buildSprites();
    qreal windAt(qreal t) const;
    void rebuild(int width, int height);
    void tick();
    void paintAuroraQt(QPainter& painter, const QRect& rect);
    void paintStars(QPainter& painter, const QRect& rect);
    void paintGarland(QPainter& painter, int width);
    void paintSnow(QPainter& painter);
    void tryEnableD3D();

    QVector<Flake> m_flakes;
    QVector<QImage> m_sprites;
    QVector<QPointF> m_stars;
    QVector<qreal> m_starPhase;
    QTimer m_timer;
    double m_time = 0.0;
    int m_frame = 0;

    bool m_animate = true;
    bool m_snow = true;
    int m_density = 1;
    qreal m_topInset = 0.0;

    QString m_renderer = QStringLiteral("Qt (raster)");
    QString m_shortRenderer = QStringLiteral("QT RASTER");

#ifdef FROSTBYTE_D3D11
    AuroraD3D11 m_aurora;
    QImage m_auroraImage;
    bool m_useD3D = false;
    QString m_d3dError;
#endif
};
