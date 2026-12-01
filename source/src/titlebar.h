#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

// Своя полоса заголовка вместо системной: иконка, название и кнопки окна.
class TitleBar : public QWidget
{
    Q_OBJECT
public:
    explicit TitleBar(QWidget* parent = nullptr);

    void setMaximized(bool on);
    bool isInteractiveAt(const QPoint& pos) const;

signals:
    void minimizeRequested();
    void maximizeRequested();
    void closeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QLabel* m_icon = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_suffix = nullptr;
    QPushButton* m_minimize = nullptr;
    QPushButton* m_maximize = nullptr;
    QPushButton* m_close = nullptr;
};
