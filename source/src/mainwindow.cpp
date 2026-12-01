#include "mainwindow.h"

#include <QApplication>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QScrollBar>
#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "backdrop.h"
#include "config.h"
#include "engine_catalog.h"
#include "elevation.h"
#include "engines.h"
#include "hardkill_api.h"
#include "lamps.h"
#include "settingsdialog.h"
#include "softkill.h"
#include "theme.h"
#include "titlebar.h"
#include "watchdog.h"

#ifdef Q_OS_WIN
#include <windowsx.h>
#endif

namespace {

class NumItem : public QTableWidgetItem
{
public:
    explicit NumItem(const QString& text, quint64 value)
        : QTableWidgetItem(text)
    {
        setData(Qt::UserRole, QVariant::fromValue<qulonglong>(value));
        setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }

    bool operator<(const QTableWidgetItem& other) const override
    {
        return data(Qt::UserRole).toULongLong() < other.data(Qt::UserRole).toULongLong();
    }
};

QString humanBytes(quint64 bytes)
{
    const double value = static_cast<double>(bytes);
    if (bytes >= 1024ULL * 1024ULL * 1024ULL)
        return QStringLiteral("%1 ГБ").arg(value / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
    if (bytes >= 1024ULL * 1024ULL)
        return QStringLiteral("%1 МБ").arg(value / (1024.0 * 1024.0), 0, 'f', 1);
    return QStringLiteral("%1 КБ").arg(value / 1024.0, 0, 'f', 0);
}

QString resultText(int result)
{
    switch (result) {
    case FB_OK: return QStringLiteral("ликвидирован");
    case FB_DENIED: return QStringLiteral("нет прав");
    case FB_GONE: return QStringLiteral("уже завершён");
    case FB_PROTECTED: return QStringLiteral("защищён");
    case FB_BADARG: return QStringLiteral("некорректный аргумент");
    default: return QStringLiteral("отказ");
    }
}

} // namespace

MainWindow::MainWindow(const AppSettings& settings, QWidget* parent)
    : QWidget(parent), m_settings(settings)
{
    setObjectName(QStringLiteral("RootWindow"));
    setWindowTitle(QStringLiteral("Frostbyte — новогодний диспетчер процессов"));
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setMinimumSize(1180, 760);
    resize(1440, 920);

    buildUi();
    applyPreview(m_settings);
    startEngines(m_settings.engineCount);
    refresh();
    updateWatchdogLabel();

    log(QStringLiteral("Frostbyte запущен · PID %1").arg(QCoreApplication::applicationPid()),
        QStringLiteral("#7FD4FF"));
    log(QStringLiteral("тема: %1 · движки: %2 · главная шестерёнка справа сверху")
            .arg(theme::current().title)
            .arg(m_engineCount),
        QStringLiteral("#F2C14E"));

    if (isProcessElevated()) {
        log(QStringLiteral("права: администратор · UAC-щит подтверждён, чужие процессы доступны"),
            QStringLiteral("#38D39F"));
    } else {
        log(QStringLiteral("права: пользователь · часть процессов будет недоступна"),
            QStringLiteral("#FF5470"));
    }

    if (m_settings.watchdogEnabled)
        applyWatchdogSettings();
}

MainWindow::~MainWindow()
{
    if (m_pool)
        m_pool->stopAll();
}

void MainWindow::buildUi()
{
    m_backdrop = new Backdrop(this);
    m_backdrop->lower();

    // Своя полоса заголовка: живёт поверх фона, вне основного макета.
    m_titleBar = new TitleBar(this);
    m_titleBar->setGeometry(0, 0, width(), 38);
    connect(m_titleBar, &TitleBar::minimizeRequested, this, &QWidget::showMinimized);
    connect(m_titleBar, &TitleBar::maximizeRequested, this, &MainWindow::toggleMaximize);
    connect(m_titleBar, &TitleBar::closeRequested, this, &QWidget::close);

    // Гирлянда остаётся у самого верха: полоса заголовка её мягко притемняет.
    m_backdrop->setTopInset(0.0);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 50, 26, 24);
    root->setSpacing(16);

    // ---------- шапка ----------
    auto* header = new QHBoxLayout;
    header->setSpacing(18);

    auto* titleBox = new QVBoxLayout;
    titleBox->setSpacing(2);

    auto* titleRow = new QHBoxLayout;
    titleRow->setSpacing(12);
    auto* snowflake = new QLabel(QStringLiteral("❄"));
    snowflake->setObjectName(QStringLiteral("TitleFrost"));
    auto* title = new QLabel(QStringLiteral("FROSTBYTE"));
    title->setObjectName(QStringLiteral("Title"));
    titleRow->addWidget(snowflake, 0, Qt::AlignVCenter);
    titleRow->addWidget(title, 0, Qt::AlignVCenter);
    titleRow->addStretch(1);

    auto* subtitle = new QLabel(QStringLiteral("НОВОГОДНИЙ ДИСПЕТЧЕР ПРОЦЕССОВ · ЖЁСТКИЙ ЗАЛП ДВИЖКОВ"));
    subtitle->setObjectName(QStringLiteral("Subtitle"));

    titleBox->addLayout(titleRow);
    titleBox->addWidget(subtitle);
    header->addLayout(titleBox, 1);

    auto* engineBox = new QVBoxLayout;
    engineBox->setSpacing(2);

    auto* engineRow = new QHBoxLayout;
    engineRow->setSpacing(8);
    auto* engineCaption = new QLabel(QStringLiteral("ДВИЖКИ"));
    engineCaption->setObjectName(QStringLiteral("StatHint"));
    m_engineLabel = new QLabel(QStringLiteral("0 / 0"));
    m_engineLabel->setObjectName(QStringLiteral("StatValue"));
    engineRow->addWidget(engineCaption, 0, Qt::AlignVCenter);
    engineRow->addWidget(m_engineLabel, 0, Qt::AlignVCenter);
    engineRow->addStretch(1);

    m_lamps = new LampBar(1, this);

    m_renderLabel = new QLabel(QStringLiteral("ФОН · QT RASTER"));
    m_renderLabel->setObjectName(QStringLiteral("StatHint"));

    m_adminLabel = new QLabel;
    m_adminLabel->setObjectName(QStringLiteral("StatHint"));
    if (isProcessElevated()) {
        m_adminLabel->setText(QStringLiteral("ПРАВА · АДМИНИСТРАТОР"));
        m_adminLabel->setStyleSheet(QStringLiteral("color: %1;").arg(theme::current().emerald.name()));
    } else {
        m_adminLabel->setText(QStringLiteral("ПРАВА · ПОЛЬЗОВАТЕЛЬ"));
        m_adminLabel->setStyleSheet(QStringLiteral("color: %1;").arg(theme::current().crimson.name()));
    }

    engineBox->addLayout(engineRow);
    engineBox->addWidget(m_lamps, 0, Qt::AlignRight);
    engineBox->addWidget(m_renderLabel, 0, Qt::AlignRight);
    engineBox->addWidget(m_adminLabel, 0, Qt::AlignRight);

    m_watchLabel = new QLabel;
    m_watchLabel->setObjectName(QStringLiteral("StatHint"));
    engineBox->addWidget(m_watchLabel, 0, Qt::AlignRight);

    header->addLayout(engineBox, 0);

    m_btnSettings = new QPushButton(QStringLiteral("⚙"));
    m_btnSettings->setObjectName(QStringLiteral("Gear"));
    m_btnSettings->setCursor(Qt::PointingHandCursor);
    m_btnSettings->setFixedSize(42, 42);
    m_btnSettings->setToolTip(QStringLiteral("Настройки: тема, движки, поведение"));
    header->addWidget(m_btnSettings, 0, Qt::AlignTop);

    root->addLayout(header);

    // ---------- панель инструментов ----------
    auto* toolPanel = new QFrame;
    toolPanel->setObjectName(QStringLiteral("Panel"));
    auto* toolLayout = new QHBoxLayout(toolPanel);
    toolLayout->setContentsMargins(14, 12, 14, 12);
    toolLayout->setSpacing(10);

    m_search = new QLineEdit;
    m_search->setObjectName(QStringLiteral("Search"));
    m_search->setPlaceholderText(QStringLiteral("Поиск по имени процесса или PID…"));
    m_search->setClearButtonEnabled(true);
    m_search->setMinimumWidth(320);
    toolLayout->addWidget(m_search, 1);

    m_btnRefresh = new QPushButton(QStringLiteral("Обновить"));
    m_btnRefresh->setObjectName(QStringLiteral("Ghost"));
    m_btnRefresh->setCursor(Qt::PointingHandCursor);

    m_btnAll = new QPushButton(QStringLiteral("Выбрать все"));
    m_btnAll->setObjectName(QStringLiteral("Ghost"));
    m_btnAll->setCursor(Qt::PointingHandCursor);

    m_btnNone = new QPushButton(QStringLiteral("Снять выбор"));
    m_btnNone->setObjectName(QStringLiteral("Ghost"));
    m_btnNone->setCursor(Qt::PointingHandCursor);

    m_autoRefresh = new QCheckBox(QStringLiteral("Автообновление"));
    m_autoRefresh->setChecked(true);
    m_autoRefresh->setCursor(Qt::PointingHandCursor);

    toolLayout->addWidget(m_btnRefresh);
    toolLayout->addWidget(m_btnAll);
    toolLayout->addWidget(m_btnNone);
    toolLayout->addWidget(m_autoRefresh);

    root->addWidget(toolPanel);

    // ---------- таблица ----------
    auto* tablePanel = new QFrame;
    tablePanel->setObjectName(QStringLiteral("Panel"));
    auto* tableLayout = new QVBoxLayout(tablePanel);
    tableLayout->setContentsMargins(12, 6, 12, 6);

    m_table = new QTableWidget;
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({ QString(), QStringLiteral("ПРОЦЕСС"), QStringLiteral("PID"),
                                         QStringLiteral("ПАМЯТЬ"), QStringLiteral("ПОТОКИ"),
                                         QStringLiteral("ПУТЬ") });
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(32);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSortingEnabled(true);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->setWordWrap(false);
    m_table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

    auto* headerView = m_table->horizontalHeader();
    headerView->setSectionResizeMode(0, QHeaderView::Fixed);
    headerView->resizeSection(0, 42);
    headerView->setSectionResizeMode(1, QHeaderView::Interactive);
    headerView->resizeSection(1, 280);
    headerView->setSectionResizeMode(2, QHeaderView::Fixed);
    headerView->resizeSection(2, 90);
    headerView->setSectionResizeMode(3, QHeaderView::Fixed);
    headerView->resizeSection(3, 110);
    headerView->setSectionResizeMode(4, QHeaderView::Fixed);
    headerView->resizeSection(4, 90);
    headerView->setSectionResizeMode(5, QHeaderView::Stretch);
    headerView->setHighlightSections(false);

    tableLayout->addWidget(m_table);
    root->addWidget(tablePanel, 1);

    // ---------- нижняя панель ----------
    auto* bottom = new QHBoxLayout;
    bottom->setSpacing(14);

    m_status = new QLabel(QStringLiteral("—"));
    m_status->setObjectName(QStringLiteral("StatusBar"));
    bottom->addWidget(m_status, 1, Qt::AlignVCenter);

    m_btnSoft = new QPushButton(QStringLiteral("ЗАВЕРШИТЬ"));
    m_btnSoft->setObjectName(QStringLiteral("Soft"));
    m_btnSoft->setCursor(Qt::PointingHandCursor);
    m_btnSoft->setFixedHeight(58);
    m_btnSoft->setMinimumWidth(230);
    m_btnSoft->setToolTip(QStringLiteral("Вежливо: WM_CLOSE окнам, выжидание, затем один штатный TerminateProcess"));
    m_btnSoft->setEnabled(false);

    m_btnHard = new QPushButton(QStringLiteral("ЖЁСТКОЕ ЗАВЕРШЕНИЕ"));
    m_btnHard->setObjectName(QStringLiteral("Hard"));
    m_btnHard->setCursor(Qt::PointingHandCursor);
    m_btnHard->setFixedHeight(58);
    m_btnHard->setMinimumWidth(360);
    m_btnHard->setToolTip(QStringLiteral("Параллельный залп всеми DLL-движками по каждой цели"));
    m_btnHard->setEnabled(false);

    m_btnKill = new QPushButton(QStringLiteral("KILL · СТОРОЖ"));
    m_btnKill->setObjectName(QStringLiteral("Kill"));
    m_btnKill->setCursor(Qt::PointingHandCursor);
    m_btnKill->setFixedHeight(58);
    m_btnKill->setMinimumWidth(215);
    m_btnKill->setToolTip(QStringLiteral("Жёсткий залп всеми движками и постоянный сторож: "
                                         "если процесс запустят снова, его снова погасят"));
    m_btnKill->setEnabled(false);

    bottom->addWidget(m_btnSoft);
    bottom->addWidget(m_btnHard);
    bottom->addWidget(m_btnKill);
    root->addLayout(bottom);

    // ---------- журнал ----------
    auto* logPanel = new QFrame;
    logPanel->setObjectName(QStringLiteral("PanelSoft"));
    auto* logLayout = new QVBoxLayout(logPanel);
    logLayout->setContentsMargins(12, 10, 12, 10);
    logLayout->setSpacing(6);

    auto* logCaption = new QLabel(QStringLiteral("ЖУРНАЛ"));
    logCaption->setObjectName(QStringLiteral("StatHint"));

    m_log = new QTextEdit;
    m_log->setObjectName(QStringLiteral("Log"));
    m_log->setReadOnly(true);
    m_log->setFixedHeight(108);

    logLayout->addWidget(logCaption);
    logLayout->addWidget(m_log);
    root->addWidget(logPanel);

    // ---------- связи ----------
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::fillTable);
    connect(m_btnRefresh, &QPushButton::clicked, this, &MainWindow::refresh);
    connect(m_btnSoft, &QPushButton::clicked, this, &MainWindow::doSoftKill);
    connect(m_btnHard, &QPushButton::clicked, this, &MainWindow::doHardKill);
    connect(m_btnKill, &QPushButton::clicked, this, &MainWindow::doKillAndGuard);
    connect(m_btnSettings, &QPushButton::clicked, this, &MainWindow::openSettings);

    connect(m_btnAll, &QPushButton::clicked, this, [this]() { setSelectionEnabled(true); });
    connect(m_btnNone, &QPushButton::clicked, this, [this]() { setSelectionEnabled(false); });

    connect(m_table, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item) {
        if (m_filling || !item || item->column() != 0)
            return;
        const quint32 pid = item->data(Qt::UserRole).toUInt();
        if (item->checkState() == Qt::Checked)
            m_selected.insert(pid);
        else
            m_selected.remove(pid);
        updateStatus();
    });

    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        QTableWidgetItem* item = m_table->item(row, 0);
        if (!item)
            return;
        item->setCheckState(item->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
    });

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(m_settings.refreshSec * 1000);
    connect(m_refreshTimer, &QTimer::timeout, this, [this]() {
        if (m_autoRefresh->isChecked() && !m_busy)
            refresh();
    });
    m_refreshTimer->start();
}

void MainWindow::applyTheme()
{
    qApp->setStyleSheet(theme::styleSheet());
}

void MainWindow::updateRendererLabel()
{
    if (!m_renderLabel || !m_backdrop)
        return;
    m_renderLabel->setText(QStringLiteral("ФОН · %1").arg(m_backdrop->shortRenderer()));
    m_renderLabel->setToolTip(m_backdrop->rendererName());
}

void MainWindow::applyPreview(const AppSettings& settings)
{
    // Сравниваем с реально активной темой, а не с m_settings:
    // при отмене настроек m_settings уже перезаписан, и тему иначе не вернуть.
    const bool themeChanged = settings.theme != theme::current().id;
    m_settings = settings;

    if (themeChanged) {
        theme::setCurrent(m_settings.theme);
        applyTheme();
        if (m_lamps) m_lamps->update();
    }

    if (m_backdrop) {
        m_backdrop->applySettings(m_settings);
        updateRendererLabel();
    }

    if (m_refreshTimer)
        m_refreshTimer->setInterval(m_settings.refreshSec * 1000);

    fillTable();
}

void MainWindow::openSettings()
{
    const AppSettings original = m_settings;

    SettingsDialog dialog(m_settings, this);
    QSet<int> readyEngines;
    if (m_pool) {
        for (int i = 0; i < m_engineCount; ++i) {
            if (m_pool->isReady(i))
                readyEngines.insert(i);
        }
    }
    dialog.setEngineStatus(readyEngines);

    connect(&dialog, &SettingsDialog::previewChanged, this,
            [this](const AppSettings& settings) { applyPreview(settings); });

    const int result = dialog.exec();
    if (result == QDialog::Accepted) {
        m_settings = dialog.values();
        m_settings.save();
        applyPreview(m_settings);

        if (m_settings.engineCount != m_engineCount)
            startEngines(m_settings.engineCount);

        applyWatchdogSettings();

        log(QStringLiteral("настройки сохранены · тема: %1 · движки: %2 · фон: %3")
                .arg(theme::current().title)
                .arg(m_engineCount)
                .arg(m_backdrop->shortRenderer()),
            QStringLiteral("#38D39F"));
    } else {
        m_settings = original;
        applyPreview(original);
        if (original.engineCount != m_engineCount)
            startEngines(original.engineCount);
        log(QStringLiteral("настройки отменены"), QStringLiteral("#8593A6"));
    }
}

void MainWindow::startEngines(int count)
{
    if (m_pool) {
        m_pool->disconnect(this);
        m_pool->stopAll();
        delete m_pool;
        m_pool = nullptr;
    }

    m_readyEngines = 0;
    m_engineCount = qBound(kEngineMin, count, kEngineMax);

    QStringList titles;
    QStringList roles;
    titles.reserve(m_engineCount);
    roles.reserve(m_engineCount);
    for (int i = 0; i < m_engineCount; ++i) {
        titles << EnginePool::title(i);
        roles << EnginePool::role(i);
    }

    m_lamps->setCount(m_engineCount);
    m_lamps->setNames(titles, roles);
    m_lamps->setReadyCount(0);
    m_engineLabel->setText(QStringLiteral("0 / %1").arg(m_engineCount));

    m_pool = new EnginePool(this);

    connect(m_pool, &EnginePool::engineReady, this, [this](int index, bool ok, const QString& detail) {
        if (ok) {
            ++m_readyEngines;
            log(QStringLiteral("движок №%1 «%2» · %3 — готов")
                    .arg(index + 1)
                    .arg(EnginePool::title(index), detail),
                QStringLiteral("#F2C14E"));
        } else {
            log(QStringLiteral("движок №%1 «%2» не поднялся · %3")
                    .arg(index + 1)
                    .arg(EnginePool::title(index), detail),
                QStringLiteral("#FF5470"));
        }
        m_lamps->setReadyCount(m_readyEngines);
        m_engineLabel->setText(QStringLiteral("%1 / %2").arg(m_readyEngines).arg(m_engineCount));
        updateStatus();
    });

    connect(m_pool, &EnginePool::engineFired, this, &MainWindow::onEngineFired);

    QString error;
    if (!m_pool->prepare(m_engineCount, &error)) {
        log(QStringLiteral("движки недоступны: %1").arg(error), QStringLiteral("#FF5470"));
        m_btnHard->setEnabled(false);
        m_btnHard->setToolTip(error);
    }

    updateStatus();
}

void MainWindow::refresh()
{
    const int scroll = m_table->verticalScrollBar()->value();
    m_all = snapshotProcesses();

    QSet<quint32> alive;
    alive.reserve(m_all.size());
    for (const ProcessInfo& p : std::as_const(m_all))
        alive.insert(p.pid);

    QSet<quint32> pruned;
    for (quint32 pid : std::as_const(m_selected)) {
        if (alive.contains(pid))
            pruned.insert(pid);
    }
    m_selected = pruned;

    fillTable();
    m_table->verticalScrollBar()->setValue(scroll);
    updateStatus();
}

void MainWindow::fillTable()
{
    if (!m_table)
        return;

    const QString needle = m_search ? m_search->text().trimmed() : QString();
    const int scroll = m_table->verticalScrollBar()->value();

    m_filling = true;
    m_table->setSortingEnabled(false);
    m_table->setUpdatesEnabled(false);
    m_table->setRowCount(0);

    QVector<ProcessInfo> filtered;
    filtered.reserve(m_all.size());
    for (const ProcessInfo& p : std::as_const(m_all)) {
        if (!m_settings.showSystemProcesses && p.critical)
            continue;
        if (needle.isEmpty()
            || p.name.contains(needle, Qt::CaseInsensitive)
            || QString::number(p.pid) == needle) {
            filtered.push_back(p);
        }
    }

    std::sort(filtered.begin(), filtered.end(), [](const ProcessInfo& a, const ProcessInfo& b) {
        return a.name.localeAwareCompare(b.name) < 0;
    });

    m_table->setRowCount(filtered.size());

    for (int row = 0; row < filtered.size(); ++row) {
        const ProcessInfo& p = filtered[row];

        auto* check = new QTableWidgetItem;
        check->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable);
        check->setData(Qt::UserRole, p.pid);
        check->setCheckState(m_selected.contains(p.pid) ? Qt::Checked : Qt::Unchecked);
        m_table->setItem(row, 0, check);

        auto* name = new QTableWidgetItem(p.critical ? QStringLiteral("❄ %1").arg(p.name) : p.name);
        name->setData(Qt::UserRole, p.pid);
        if (!p.accessible)
            name->setForeground(theme::current().textDim);
        m_table->setItem(row, 1, name);

        auto* pidItem = new NumItem(QString::number(p.pid), p.pid);
        m_table->setItem(row, 2, pidItem);

        auto* memItem = new NumItem(humanBytes(p.memory), p.memory);
        m_table->setItem(row, 3, memItem);

        auto* threadsItem = new NumItem(QString::number(p.threads), p.threads);
        m_table->setItem(row, 4, threadsItem);

        auto* path = new QTableWidgetItem(p.path.isEmpty() ? QStringLiteral("—") : p.path);
        path->setForeground(theme::current().textMuted);
        path->setToolTip(p.path);
        m_table->setItem(row, 5, path);
    }

    m_table->setUpdatesEnabled(true);
    m_table->setSortingEnabled(true);
    m_filling = false;

    m_table->verticalScrollBar()->setValue(scroll);
    updateStatus();
}

void MainWindow::setSelectionEnabled(bool on)
{
    m_filling = true;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        QTableWidgetItem* item = m_table->item(row, 0);
        if (!item)
            continue;
        const quint32 pid = item->data(Qt::UserRole).toUInt();
        if (on) {
            if (pid == 0 || pid == 4)
                continue;
            item->setCheckState(Qt::Checked);
            m_selected.insert(pid);
        } else {
            item->setCheckState(Qt::Unchecked);
        }
    }
    m_filling = false;
    if (!on)
        m_selected.clear();
    updateStatus();
}

QList<quint32> MainWindow::selectedPids() const
{
    QList<quint32> pids;
    pids.reserve(m_selected.size());
    for (quint32 pid : m_selected) {
        if (pid == 0 || pid == 4)
            continue;
        if (pid == static_cast<quint32>(QCoreApplication::applicationPid()))
            continue;
        pids.push_back(pid);
    }
    return pids;
}

void MainWindow::updateStatus()
{
    const int selected = selectedPids().size();
    m_status->setText(QStringLiteral("выбрано: %1   ·   всего: %2   ·   движки: %3 из %4   ·   %5")
                          .arg(selected)
                          .arg(m_all.size())
                          .arg(m_readyEngines)
                          .arg(m_engineCount)
                          .arg(m_busy ? QStringLiteral("залп идёт") : QStringLiteral("готов")));

    const bool canKill = selected > 0 && !m_busy;
    m_btnSoft->setEnabled(canKill);
    m_btnHard->setEnabled(canKill && m_readyEngines > 0 && m_pool != nullptr);
    m_btnKill->setEnabled(canKill && m_readyEngines > 0 && m_pool != nullptr);

    if (m_btnSoft->isEnabled()) {
        m_btnSoft->setText(QStringLiteral("ЗАВЕРШИТЬ · %1").arg(selected));
        m_btnHard->setText(QStringLiteral("ЖЁСТКО · %1 ЦЕЛ%2 · %3 ДВИЖКОВ")
                               .arg(selected)
                               .arg(selected == 1 ? QString() : QStringLiteral("И"))
                               .arg(m_engineCount));
    } else {
        m_btnSoft->setText(QStringLiteral("ЗАВЕРШИТЬ"));
        m_btnHard->setText(QStringLiteral("ЖЁСТКОЕ ЗАВЕРШЕНИЕ · %1 ДВИЖКОВ").arg(m_engineCount));
    }
}

void MainWindow::log(const QString& text, const QString& color)
{
    if (!m_log)
        return;
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_log->append(QStringLiteral("<span style='color:#3C4959'>[%1]</span> "
                                 "<span style='color:%2'>%3</span>")
                      .arg(stamp, color, text.toHtmlEscaped()));
}

void MainWindow::doSoftKill()
{
    const QList<quint32> pids = selectedPids();
    if (pids.isEmpty())
        return;

    m_busy = true;
    updateStatus();
    log(QStringLiteral("мягкое завершение · целей: %1").arg(pids.size()), QStringLiteral("#7FD4FF"));

    QPointer<MainWindow> self(this);
    auto future = QtConcurrent::run([self, pids]() {
        for (quint32 pid : pids) {
            const SoftOutcome outcome = softKill(pid);
            if (!self)
                return;
            QMetaObject::invokeMethod(
                self,
                [self, pid, outcome]() {
                    if (!self)
                        return;
                    self->log(QStringLiteral("PID %1 · %2").arg(pid).arg(outcome.note),
                              outcome.ok ? QStringLiteral("#38D39F") : QStringLiteral("#FF5470"));
                },
                Qt::QueuedConnection);
        }
        QMetaObject::invokeMethod(
            self,
            [self]() {
                if (!self)
                    return;
                self->m_busy = false;
                self->refresh();
            },
            Qt::QueuedConnection);
    });
    Q_UNUSED(future)
}

void MainWindow::doHardKill()
{
    const QList<quint32> pids = selectedPids();
    if (pids.isEmpty())
        return;

    if (!m_pool || m_readyEngines == 0) {
        log(QStringLiteral("ни один движок не загружен — жёсткий залп невозможен"),
            QStringLiteral("#FF5470"));
        return;
    }

    if (m_settings.confirmHardKill) {
        QMessageBox box(QMessageBox::Question,
                        QStringLiteral("Жёсткий залп"),
                        QStringLiteral("Жёстко завершить процессы: %1?\n"
                                       "Данные несохранённых документов будут потеряны.")
                            .arg(pids.size()),
                        QMessageBox::Yes | QMessageBox::No,
                        this);
        box.setStyleSheet(theme::dialogStyleSheet());
        box.button(QMessageBox::Yes)->setText(QStringLiteral("Жёстко"));
        box.button(QMessageBox::No)->setText(QStringLiteral("Отмена"));
        if (box.exec() != QMessageBox::Yes)
            return;
    }

    runVolley(pids);
}

void MainWindow::runVolley(const QList<quint32>& pids)
{
    m_busy = true;
    m_reported.clear();
    m_targets.clear();
    for (quint32 pid : pids)
        m_targets.insert(pid);

    updateStatus();
    log(QStringLiteral("ЖЁСТКИЙ ЗАЛП · целей: %1 · движков: %2 · код выхода 0x%3")
            .arg(pids.size())
            .arg(m_engineCount)
            .arg(kHardExitCode, 0, 16)
            .toUpper(),
        QStringLiteral("#F2C14E"));

    m_pool->volley(pids);

    QPointer<MainWindow> self(this);
    QTimer::singleShot(1800, this, [self]() {
        if (!self)
            return;
        for (quint32 pid : std::as_const(self->m_targets)) {
            if (!self->m_reported.contains(pid)) {
                self->log(QStringLiteral("PID %1 · ни один движок не пробил — нужен запуск от администратора")
                              .arg(pid),
                          QStringLiteral("#FF5470"));
            }
        }
        self->m_busy = false;
        self->refresh();
        self->updateWatchdogLabel();
    });
}

void MainWindow::doKillAndGuard()
{
    const QList<quint32> pids = selectedPids();
    if (pids.isEmpty())
        return;

    if (!m_pool || m_readyEngines == 0) {
        log(QStringLiteral("ни один движок не загружен — KILL невозможен"), QStringLiteral("#FF5470"));
        return;
    }

    QStringList names;
    for (quint32 pid : pids) {
        for (const ProcessInfo& info : std::as_const(m_all)) {
            if (info.pid == pid) {
                names << info.name.toLower();
                break;
            }
        }
    }
    names.removeDuplicates();

    QStringList skipped;
    for (int i = names.size() - 1; i >= 0; --i) {
        if (watchdog::isProtected(names.at(i)))
            skipped << names.takeAt(i);
    }

    QMessageBox box(QMessageBox::Warning,
                    QStringLiteral("KILL · сторож"),
                    QStringLiteral("Завершить %1 процесс(ов) и стереть из памяти?\n\n"
                                   "Сторож watchdogfrostbyte будет гасить их при каждом запуске, "
                                   "пока его не выключат в настройках.")
                        .arg(pids.size()),
                    QMessageBox::Yes | QMessageBox::No,
                    this);
    box.setStyleSheet(theme::dialogStyleSheet());
    box.button(QMessageBox::Yes)->setText(QStringLiteral("KILL"));
    box.button(QMessageBox::No)->setText(QStringLiteral("Отмена"));
    if (box.exec() != QMessageBox::Yes)
        return;

    if (!skipped.isEmpty()) {
        log(QStringLiteral("системные не попали в список сторожа: %1").arg(skipped.join(QStringLiteral(", "))),
            QStringLiteral("#C08A4A"));
    }

    QString error;
    if (!watchdog::addTargets(names, &error)) {
        log(QStringLiteral("не удалось сохранить правила сторожа: %1").arg(error),
            QStringLiteral("#FF5470"));
    } else {
        if (watchdog::start(&error)) {
            log(QStringLiteral("сторож поднят · целей в списке: %1").arg(names.size()),
                QStringLiteral("#38D39F"));
            m_settings.watchdogEnabled = true;
            if (m_settings.watchdogAutostart && !watchdog::autostartEnabled())
                watchdog::setAutostart(true);
            m_settings.save();
        } else {
            log(QStringLiteral("сторож не запустился: %1").arg(error), QStringLiteral("#FF5470"));
        }
    }

    updateWatchdogLabel();
    runVolley(pids);
}

void MainWindow::applyWatchdogSettings()
{
    QString error;

    if (m_settings.watchdogEnabled) {
        watchdog::Rules rules = watchdog::loadRules();
        rules.enabled = true;
        watchdog::saveRules(rules);

        if (watchdog::start(&error))
            log(QStringLiteral("сторож включён · целей: %1").arg(rules.targets.size()),
                QStringLiteral("#38D39F"));
        else
            log(QStringLiteral("сторож не запустился: %1").arg(error), QStringLiteral("#FF5470"));
    } else if (watchdog::isRunning()) {
        watchdog::stop();
        log(QStringLiteral("сторож выключен"), QStringLiteral("#8593A6"));
    }

    // Автозагрузка нужна только вместе с включённым сторожем.
    if (m_settings.watchdogEnabled && m_settings.watchdogAutostart) {
        if (!watchdog::autostartEnabled())
            watchdog::setAutostart(true);
    } else if (watchdog::autostartEnabled()) {
        watchdog::setAutostart(false);
    }

    updateWatchdogLabel();
}

void MainWindow::updateWatchdogLabel()
{
    if (!m_watchLabel)
        return;

    const bool running = watchdog::isRunning();
    const int targets = watchdog::loadRules().targets.size();

    m_watchLabel->setText(running
                              ? QStringLiteral("СТОРОЖ · ВКЛ · %1").arg(targets)
                              : QStringLiteral("СТОРОЖ · ВЫКЛ"));
    m_watchLabel->setStyleSheet(
        QStringLiteral("color: %1;").arg(running ? theme::current().crimson.name()
                                                  : theme::current().textMuted.name()));
}

void MainWindow::onEngineFired(int index, quint32 pid, int result, int elapsedMs, int flags)
{
    m_lamps->pulse(index);

    if (result == FB_OK) {
        if (!m_reported.contains(pid)) {
            m_reported.insert(pid);
            log(QStringLiteral("PID %1 · «%2» · %3 · %4 мс")
                    .arg(pid)
                    .arg(EnginePool::title(index), strategyName(flags))
                    .arg(elapsedMs),
                QStringLiteral("#38D39F"));
        } else {
            log(QStringLiteral("PID %1 · «%2» добил остаток · %3")
                    .arg(pid)
                    .arg(EnginePool::title(index), resultText(result)),
                QStringLiteral("#8FBFAA"));
        }
    } else if (result == FB_DENIED && !m_reported.contains(pid)) {
        log(QStringLiteral("PID %1 · «%2» · отказ доступа").arg(pid).arg(EnginePool::title(index)),
            QStringLiteral("#C08A4A"));
    }
}

QString MainWindow::strategyName(int flags) const
{
    QStringList parts;
    if (flags & FB_F_SUSPEND_FIRST) parts << QStringLiteral("заморозка");
    if (flags & FB_F_NT_TERMINATE) parts << QStringLiteral("NtTerminate");
    if (flags & FB_F_JOB_ONLY) parts << QStringLiteral("job-kill");
    if (flags & FB_F_KILL_CHILDREN) parts << QStringLiteral("+дети");
    if (flags & FB_F_RETRY) parts << QStringLiteral("повторы");
    if (flags & FB_F_DEBUG_PRIV) parts << QStringLiteral("SeDebug");
    if (parts.isEmpty()) parts << QStringLiteral("TerminateProcess");
    return parts.join(QStringLiteral("+"));
}

void MainWindow::toggleMaximize()
{
    if (m_maximized) {
        setGeometry(m_normalGeometry);
        m_maximized = false;
    } else {
        m_normalGeometry = geometry();
        const QScreen* scr = screen() ? screen() : QGuiApplication::primaryScreen();
        setGeometry(scr->availableGeometry());
        m_maximized = true;
    }

    if (m_titleBar)
        m_titleBar->setMaximized(m_maximized);
}

bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
#ifdef Q_OS_WIN
    if (eventType == QByteArrayLiteral("windows_generic_MSG")) {
        auto* msg = static_cast<MSG*>(message);

        if (msg->message == WM_NCHITTEST) {
            const QPoint global(GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam));
            const QPoint local = mapFromGlobal(global);
            const QRect r = rect();

            if (!m_maximized) {
                const int b = 7;
                const bool left = local.x() < b;
                const bool right = local.x() > r.width() - b;
                const bool top = local.y() < b;
                const bool bottom = local.y() > r.height() - b;

                if (top && left) { *result = HTTOPLEFT; return true; }
                if (top && right) { *result = HTTOPRIGHT; return true; }
                if (bottom && left) { *result = HTBOTTOMLEFT; return true; }
                if (bottom && right) { *result = HTBOTTOMRIGHT; return true; }
                if (left) { *result = HTLEFT; return true; }
                if (right) { *result = HTRIGHT; return true; }
                if (top) { *result = HTTOP; return true; }
                if (bottom) { *result = HTBOTTOM; return true; }
            }

            if (m_titleBar) {
                const QPoint barPos = m_titleBar->mapFrom(this, local);
                if (m_titleBar->rect().contains(barPos) && !m_titleBar->isInteractiveAt(barPos)) {
                    *result = HTCAPTION;
                    return true;
                }
            }
        }

        // Двойной клик по своей полосе разворачивает окно без системной рамки.
        if (msg->message == WM_NCLBUTTONDBLCLK && msg->wParam == HTCAPTION) {
            toggleMaximize();
            *result = 0;
            return true;
        }
    }
#endif
    return QWidget::nativeEvent(eventType, message, result);
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_backdrop) {
        m_backdrop->setGeometry(rect());
        m_backdrop->lower();
    }
    if (m_titleBar) {
        m_titleBar->setGeometry(0, 0, width(), 38);
        m_titleBar->raise();
    }
}
