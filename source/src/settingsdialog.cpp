#include "settingsdialog.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>

#include "engines.h"
#include "engine_catalog.h"
#include "theme.h"
#include "watchdog.h"

namespace {

QPixmap makeSwatch(const ThemeColors& c)
{
    const int w = 96;
    const int h = 36;
    QPixmap pm(w * 2, h * 2);
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    QPainterPath path;
    path.addRoundedRect(QRectF(0, 0, w, h), 8, 8);
    p.fillPath(path, c.bg);
    p.setPen(QPen(c.border, 1));
    p.drawPath(path);

    const QColor dots[4] = { c.gold, c.emerald, c.ice, c.crimson };
    for (int i = 0; i < 4; ++i) {
        p.setPen(Qt::NoPen);
        p.setBrush(dots[i]);
        p.drawEllipse(QPointF(16 + i * 20.0, h / 2.0), 6.0, 6.0);
    }
    p.end();
    return pm;
}

} // namespace

class ThemeCardButton : public QPushButton
{
public:
    explicit ThemeCardButton(const ThemeColors& colors, QWidget* parent = nullptr)
        : QPushButton(parent), m_id(colors.id)
    {
        setObjectName(QStringLiteral("ThemeCard"));
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setText(colors.title);
        setToolTip(colors.hint);
        setIcon(QIcon(makeSwatch(colors)));
        setIconSize(QSize(96, 36));
        setMinimumHeight(62);
        setLayoutDirection(Qt::LeftToRight);
    }

    QString themeId() const { return m_id; }

private:
    QString m_id;
};

SettingsDialog::SettingsDialog(const AppSettings& settings, QWidget* parent)
    : QDialog(parent), m_settings(settings)
{
    setObjectName(QStringLiteral("SettingsDialog"));
    setWindowTitle(QStringLiteral("Настройки — Frostbyte"));
    setStyleSheet(theme::dialogStyleSheet());
    resize(820, 660);
    setMinimumSize(720, 560);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 18);
    root->setSpacing(14);

    auto* header = new QVBoxLayout;
    header->setSpacing(2);
    auto* title = new QLabel(QStringLiteral("НАСТРОЙКИ"));
    title->setObjectName(QStringLiteral("DialogTitle"));
    auto* hint = new QLabel(QStringLiteral("тема оформления, движки жёсткого завершения и поведение окна"));
    hint->setObjectName(QStringLiteral("DialogHint"));
    header->addWidget(title);
    header->addWidget(hint);
    root->addLayout(header);

    auto* tabs = new QTabWidget;
    tabs->addTab(buildThemeTab(), QStringLiteral("Тема"));
    tabs->addTab(buildEnginesTab(), QStringLiteral("Движки"));
    tabs->addTab(buildBehaviorTab(), QStringLiteral("Поведение"));
    root->addWidget(tabs, 1);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto* cancel = new QPushButton(QStringLiteral("Отмена"));
    cancel->setObjectName(QStringLiteral("Secondary"));
    cancel->setCursor(Qt::PointingHandCursor);
    auto* apply = new QPushButton(QStringLiteral("Готово"));
    apply->setObjectName(QStringLiteral("Primary"));
    apply->setCursor(Qt::PointingHandCursor);
    apply->setDefault(true);
    buttons->addWidget(cancel);
    buttons->addWidget(apply);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(apply, &QPushButton::clicked, this, &QDialog::accept);
}

QWidget* SettingsDialog::buildThemeTab()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    auto* caption = new QLabel(QStringLiteral("Тема меняет палитру интерфейса, фон, гирлянду и подсветку движков."));
    caption->setObjectName(QStringLiteral("SectionHint"));
    caption->setWordWrap(true);
    layout->addWidget(caption);

    m_themeGroup = new QButtonGroup(this);
    m_themeGroup->setExclusive(true);

    auto* grid = new QGridLayout;
    grid->setSpacing(10);
    int row = 0;
    int col = 0;
    int index = 0;
    for (const ThemeColors& colors : theme::all()) {
        auto* card = new ThemeCardButton(colors, page);
        m_themeGroup->addButton(card, index++);
        m_themeCards.push_back(card);
        grid->addWidget(card, row, col);
        if (++col == 3) {
            col = 0;
            ++row;
        }
    }
    layout->addLayout(grid);

    m_themeHint = new QLabel;
    m_themeHint->setObjectName(QStringLiteral("SectionHint"));
    layout->addWidget(m_themeHint);
    layout->addStretch(1);

    connect(m_themeGroup, &QButtonGroup::idClicked, this, [this](int id) {
        if (id < 0 || id >= m_themeCards.size())
            return;
        m_settings.theme = m_themeCards[id]->themeId();
        theme::setCurrent(m_settings.theme);
        qApp->setStyleSheet(theme::styleSheet());
        setStyleSheet(theme::dialogStyleSheet());
        refreshThemeCards();
        emitPreview();
    });

    refreshThemeCards();
    return page;
}

void SettingsDialog::refreshThemeCards()
{
    for (ThemeCardButton* card : std::as_const(m_themeCards)) {
        const bool active = card->themeId() == m_settings.theme;
        card->setChecked(active);
        if (active) {
            const ThemeColors& c = theme::byId(m_settings.theme);
            m_themeHint->setText(QStringLiteral("%1 — %2").arg(c.title, c.hint));
        }
    }
}

QWidget* SettingsDialog::buildEnginesTab()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);

    auto* top = new QHBoxLayout;
    auto* caption = new QLabel(QStringLiteral("Поднимать движков:"));
    caption->setObjectName(QStringLiteral("SectionHint"));
    m_engineSpin = new QSpinBox;
    m_engineSpin->setRange(kEngineMin, kEngineMax);
    m_engineSpin->setValue(m_settings.engineCount);
    m_engineSpin->setToolTip(QStringLiteral("Каждый движок — отдельная копия DLL в своём потоке"));
    auto* total = new QLabel(QStringLiteral("из %1 в каталоге").arg(kEngineMax));
    total->setObjectName(QStringLiteral("SectionHint"));

    top->addWidget(caption);
    top->addWidget(m_engineSpin);
    top->addWidget(total);
    top->addStretch(1);
    layout->addLayout(top);

    auto* note = new QLabel(QStringLiteral("Изменить число движков можно и после закрытия настроек — "
                                           "копии DLL создаются автоматически."));
    note->setObjectName(QStringLiteral("SectionHint"));
    note->setWordWrap(true);
    layout->addWidget(note);

    m_engineTable = new QTableWidget;
    m_engineTable->setObjectName(QStringLiteral("EngineTable"));
    m_engineTable->setColumnCount(5);
    m_engineTable->setHorizontalHeaderLabels({ QStringLiteral("№"), QStringLiteral("ДВИЖОК"),
                                               QStringLiteral("ЧТО ДЕЛАЕТ"), QStringLiteral("ФАЙЛ"),
                                               QStringLiteral("СТАТУС") });
    m_engineTable->verticalHeader()->setVisible(false);
    m_engineTable->verticalHeader()->setDefaultSectionSize(30);
    m_engineTable->setShowGrid(false);
    m_engineTable->setAlternatingRowColors(true);
    m_engineTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_engineTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_engineTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_engineTable->setFocusPolicy(Qt::NoFocus);

    auto* header = m_engineTable->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Fixed);
    header->resizeSection(0, 42);
    header->setSectionResizeMode(1, QHeaderView::Fixed);
    header->resizeSection(1, 190);
    header->setSectionResizeMode(2, QHeaderView::Stretch);
    header->setSectionResizeMode(3, QHeaderView::Fixed);
    header->resizeSection(3, 210);
    header->setSectionResizeMode(4, QHeaderView::Fixed);
    header->resizeSection(4, 110);

    layout->addWidget(m_engineTable, 1);

    connect(m_engineSpin, &QSpinBox::valueChanged, this, [this](int value) {
        m_settings.engineCount = value;
        refreshEngineTable();
        emitPreview();
    });

    refreshEngineTable();
    return page;
}

void SettingsDialog::refreshEngineTable()
{
    if (!m_engineTable)
        return;

    m_engineTable->setRowCount(kEngineCatalogSize);

    for (int i = 0; i < kEngineCatalogSize; ++i) {
        const bool active = i < m_settings.engineCount;
        const QColor dim = theme::current().textMuted;

        auto* num = new QTableWidgetItem(QString::number(i + 1));
        num->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto* name = new QTableWidgetItem(EnginePool::title(i));
        name->setToolTip(EnginePool::role(i));

        auto* role = new QTableWidgetItem(EnginePool::role(i));

        auto* file = new QTableWidgetItem(EnginePool::fileName(i));

        const bool ready = m_readyEngines.contains(i);
        auto* state = new QTableWidgetItem(active ? (ready ? QStringLiteral("готов") : QStringLiteral("ждёт"))
                                                  : QStringLiteral("выключен"));
        state->setForeground(active ? (ready ? theme::current().emerald : theme::current().textDim) : dim);

        QFont bold = name->font();
        bold.setBold(true);
        name->setFont(bold);
        name->setForeground(active ? theme::current().text : dim);

        if (!active) {
            role->setForeground(dim);
            file->setForeground(dim);
            num->setForeground(dim);
        } else {
            role->setForeground(theme::current().textDim);
            file->setForeground(theme::current().textMuted);
            num->setForeground(theme::current().textDim);
        }

        m_engineTable->setItem(i, 0, num);
        m_engineTable->setItem(i, 1, name);
        m_engineTable->setItem(i, 2, role);
        m_engineTable->setItem(i, 3, file);
        m_engineTable->setItem(i, 4, state);
    }
}

QWidget* SettingsDialog::buildBehaviorTab()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(14);

    auto* backdropCaption = new QLabel(QStringLiteral("ФОН И ОКНО"));
    backdropCaption->setObjectName(QStringLiteral("StatHint"));
    layout->addWidget(backdropCaption);

    m_snowCheck = new QCheckBox(QStringLiteral("Снег на фоне"));
    m_snowCheck->setChecked(m_settings.snowEnabled);
    layout->addWidget(m_snowCheck);

    auto* densityRow = new QHBoxLayout;
    auto* densityCaption = new QLabel(QStringLiteral("Плотность снега"));
    densityCaption->setObjectName(QStringLiteral("SectionHint"));
    m_snowDensity = new QComboBox;
    m_snowDensity->addItems({ QStringLiteral("Редко"), QStringLiteral("Обычно"), QStringLiteral("Густо") });
    m_snowDensity->setCurrentIndex(m_settings.snowDensity);
    densityRow->addWidget(densityCaption);
    densityRow->addWidget(m_snowDensity);
    densityRow->addStretch(1);
    layout->addLayout(densityRow);

    m_animateCheck = new QCheckBox(QStringLiteral("Анимировать фон (сияние и гирлянда)"));
    m_animateCheck->setChecked(m_settings.animateBackground);
    layout->addWidget(m_animateCheck);

    m_d3dCheck = new QCheckBox(QStringLiteral("Рисовать сияние через DirectX 11"));
    m_d3dCheck->setChecked(m_settings.useD3D11);
    m_d3dCheck->setToolTip(QStringLiteral("Если устройство не создастся, фон автоматически вернётся на Qt"));
    layout->addWidget(m_d3dCheck);

    auto* listCaption = new QLabel(QStringLiteral("СПИСОК ПРОЦЕССОВ"));
    listCaption->setObjectName(QStringLiteral("StatHint"));
    layout->addWidget(listCaption);

    m_systemCheck = new QCheckBox(QStringLiteral("Показывать системные процессы (PID 0 и 4)"));
    m_systemCheck->setChecked(m_settings.showSystemProcesses);
    layout->addWidget(m_systemCheck);

    auto* refreshRow = new QHBoxLayout;
    auto* refreshCaption = new QLabel(QStringLiteral("Автообновление списка, сек"));
    refreshCaption->setObjectName(QStringLiteral("SectionHint"));
    m_refreshSpin = new QSpinBox;
    m_refreshSpin->setRange(1, 30);
    m_refreshSpin->setValue(m_settings.refreshSec);
    refreshRow->addWidget(refreshCaption);
    refreshRow->addWidget(m_refreshSpin);
    refreshRow->addStretch(1);
    layout->addLayout(refreshRow);

    auto* killCaption = new QLabel(QStringLiteral("ЗАВЕРШЕНИЕ"));
    killCaption->setObjectName(QStringLiteral("StatHint"));
    layout->addWidget(killCaption);

    m_confirmCheck = new QCheckBox(QStringLiteral("Спрашивать подтверждение перед жёстким залпом"));
    m_confirmCheck->setChecked(m_settings.confirmHardKill);
    layout->addWidget(m_confirmCheck);

    auto* watchCaption = new QLabel(QStringLiteral("СТОРОЖ ПЕРЕЗАПУСКОВ"));
    watchCaption->setObjectName(QStringLiteral("StatHint"));
    layout->addWidget(watchCaption);

    m_watchdogCheck = new QCheckBox(QStringLiteral("Держать сторож включённым (watchdogfrostbyte.exe)"));
    m_watchdogCheck->setChecked(m_settings.watchdogEnabled);
    m_watchdogCheck->setToolTip(QStringLiteral("Гасит процессы из списка KILL при каждом их запуске"));
    layout->addWidget(m_watchdogCheck);

    m_watchdogAutostart = new QCheckBox(QStringLiteral("Запускать сторож при входе в систему"));
    m_watchdogAutostart->setChecked(m_settings.watchdogAutostart);
    m_watchdogAutostart->setToolTip(QStringLiteral("Плановая задача FrostbyteWatchdog с правами администратора"));
    layout->addWidget(m_watchdogAutostart);

    auto* watchRow = new QHBoxLayout;
    m_watchdogInfo = new QLabel;
    m_watchdogInfo->setObjectName(QStringLiteral("SectionHint"));
    m_watchdogInfo->setWordWrap(true);

    auto* clearWatch = new QPushButton(QStringLiteral("Очистить список"));
    clearWatch->setObjectName(QStringLiteral("Secondary"));
    clearWatch->setCursor(Qt::PointingHandCursor);

    watchRow->addWidget(m_watchdogInfo, 1);
    watchRow->addWidget(clearWatch, 0, Qt::AlignTop);
    layout->addLayout(watchRow);

    layout->addStretch(1);

    connect(m_snowCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.snowEnabled = on;
        emitPreview();
    });
    connect(m_snowDensity, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_settings.snowDensity = index;
        emitPreview();
    });
    connect(m_animateCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.animateBackground = on;
        emitPreview();
    });
    connect(m_d3dCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.useD3D11 = on;
        emitPreview();
    });
    connect(m_systemCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.showSystemProcesses = on;
        emitPreview();
    });
    connect(m_refreshSpin, &QSpinBox::valueChanged, this, [this](int value) {
        m_settings.refreshSec = value;
        emitPreview();
    });
    connect(m_confirmCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.confirmHardKill = on;
        emitPreview();
    });
    connect(m_watchdogCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.watchdogEnabled = on;
        emitPreview();
    });
    connect(m_watchdogAutostart, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.watchdogAutostart = on;
        emitPreview();
    });
    connect(clearWatch, &QPushButton::clicked, this, [this]() {
        watchdog::clearTargets();
        m_settings.watchdogEnabled = false;
        m_watchdogCheck->setChecked(false);
        refreshWatchdogInfo();
        emitPreview();
    });

    refreshWatchdogInfo();
    return page;
}

void SettingsDialog::refreshWatchdogInfo()
{
    if (!m_watchdogInfo)
        return;

    const watchdog::Rules rules = watchdog::loadRules();
    QString text = QStringLiteral("целей: %1").arg(rules.targets.size());

    if (!rules.targets.isEmpty()) {
        const QStringList shown = rules.targets.mid(0, 6);
        QString list = shown.join(QStringLiteral(", "));
        if (rules.targets.size() > shown.size())
            list += QStringLiteral(" …");
        text += QStringLiteral(" · ") + list;
    }

    if (watchdog::isRunning())
        text += QStringLiteral(" · сторож работает");

    m_watchdogInfo->setText(text);
}

AppSettings SettingsDialog::values() const
{
    return m_settings;
}

void SettingsDialog::setEngineStatus(const QSet<int>& ready)
{
    m_readyEngines = ready;
    refreshEngineTable();
}

void SettingsDialog::emitPreview()
{
    emit previewChanged(m_settings);
}
