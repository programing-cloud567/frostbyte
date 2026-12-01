#pragma once

#include <QDialog>
#include <QSet>

#include "settings.h"

class QSpinBox;
class QComboBox;
class QCheckBox;
class QLabel;
class QTableWidget;
class QButtonGroup;
class ThemeCardButton;

// Окно настроек: тема, движки, поведение.
class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    SettingsDialog(const AppSettings& settings, QWidget* parent = nullptr);

    AppSettings values() const;
    void setEngineStatus(const QSet<int>& ready);

signals:
    // Живой предпросмотр: тема, фон, снег, интервал обновления.
    void previewChanged(const AppSettings& settings);

private:
    QWidget* buildThemeTab();
    QWidget* buildEnginesTab();
    QWidget* buildBehaviorTab();
    void refreshThemeCards();
    void refreshEngineTable();
    void refreshWatchdogInfo();
    void emitPreview();

    AppSettings m_settings;
    QSet<int> m_readyEngines;

    QButtonGroup* m_themeGroup = nullptr;
    QVector<ThemeCardButton*> m_themeCards;
    QLabel* m_themeHint = nullptr;

    QSpinBox* m_engineSpin = nullptr;
    QTableWidget* m_engineTable = nullptr;

    QCheckBox* m_snowCheck = nullptr;
    QComboBox* m_snowDensity = nullptr;
    QCheckBox* m_animateCheck = nullptr;
    QCheckBox* m_d3dCheck = nullptr;
    QCheckBox* m_systemCheck = nullptr;
    QCheckBox* m_confirmCheck = nullptr;
    QCheckBox* m_watchdogCheck = nullptr;
    QCheckBox* m_watchdogAutostart = nullptr;
    QLabel* m_watchdogInfo = nullptr;
    QSpinBox* m_refreshSpin = nullptr;
};
