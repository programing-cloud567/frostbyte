#pragma once

#include <QWidget>
#include <QSet>
#include <QList>
#include <QVector>

#include "processes.h"
#include "settings.h"

class QTableWidget;
class QLineEdit;
class QPushButton;
class QLabel;
class QTextEdit;
class QTimer;
class QCheckBox;
class Backdrop;
class LampBar;
class EnginePool;
class SettingsDialog;
class TitleBar;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(const AppSettings& settings, QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;

private:
    void buildUi();
    void toggleMaximize();
    void applyTheme();
    void startEngines(int count);
    void applyPreview(const AppSettings& settings);
    void openSettings();
    void refresh();
    void fillTable();
    void updateStatus();
    void updateRendererLabel();
    void log(const QString& text, const QString& color = QStringLiteral("#93A4B8"));
    QList<quint32> selectedPids() const;
    void doSoftKill();
    void doHardKill();
    void doKillAndGuard();
    void runVolley(const QList<quint32>& pids);
    void applyWatchdogSettings();
    void updateWatchdogLabel();
    void onEngineFired(int index, quint32 pid, int result, int elapsedMs, int flags);
    QString strategyName(int flags) const;
    void setSelectionEnabled(bool on);

    Backdrop* m_backdrop = nullptr;
    TitleBar* m_titleBar = nullptr;
    bool m_maximized = false;
    QRect m_normalGeometry;
    QTableWidget* m_table = nullptr;
    QLineEdit* m_search = nullptr;
    QPushButton* m_btnSoft = nullptr;
    QPushButton* m_btnHard = nullptr;
    QPushButton* m_btnRefresh = nullptr;
    QPushButton* m_btnAll = nullptr;
    QPushButton* m_btnNone = nullptr;
    QPushButton* m_btnSettings = nullptr;
    QLabel* m_status = nullptr;
    QLabel* m_engineLabel = nullptr;
    QLabel* m_renderLabel = nullptr;
    QLabel* m_adminLabel = nullptr;
    QLabel* m_watchLabel = nullptr;
    QPushButton* m_btnKill = nullptr;
    QTextEdit* m_log = nullptr;
    QCheckBox* m_autoRefresh = nullptr;
    LampBar* m_lamps = nullptr;
    EnginePool* m_pool = nullptr;
    QTimer* m_refreshTimer = nullptr;

    AppSettings m_settings;
    QVector<ProcessInfo> m_all;
    QSet<quint32> m_selected;
    QSet<quint32> m_reported;
    QSet<quint32> m_targets;
    bool m_filling = false;
    bool m_busy = false;
    int m_readyEngines = 0;
    int m_engineCount = 0;
};
