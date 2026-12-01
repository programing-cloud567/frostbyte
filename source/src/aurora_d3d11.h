#pragma once

#include <QColor>
#include <QImage>
#include <QString>

// Необязательный рендер фона через DirectX 11.
// Если устройство не создалось — возвращает false, и фон рисуется обычной кистью Qt.
class AuroraD3D11
{
public:
    AuroraD3D11();
    ~AuroraD3D11();

    bool init();
    void shutdown();
    bool ok() const { return m_ok; }
    QString lastError() const { return m_error; }

    // Цвета сияния берутся из активной темы: A — основной, B — холодный, C — тёплый.
    void setColors(const QColor& a, const QColor& b, const QColor& c);

    // Рисует кадр aurora в out (полуразрешение окна).
    bool render(double seconds, QImage* out);

private:
    struct Impl;
    Impl* m_impl = nullptr;
    bool m_ok = false;
    QString m_error;

    float m_colA[3] = { 0.09f, 0.62f, 0.44f };
    float m_colB[3] = { 0.28f, 0.60f, 0.98f };
    float m_colC[3] = { 0.96f, 0.74f, 0.30f };
};
