#include "settingspage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent) {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->setSpacing(20);

    // Карточка с настройками
    auto *card = new QFrame(this);
    card->setObjectName("settingsCard");
    card->setAttribute(Qt::WA_StyledBackground, true);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(30, 30, 30, 30);
    cardLayout->setSpacing(20);

    auto *title = new QLabel("Настройки приложения", card);
    title->setObjectName("settingsTitle");
    cardLayout->addWidget(title);

    // 1. Формат отображения времени
    auto *formatRow = new QHBoxLayout();
    auto *formatLabel = new QLabel("Формат времени:", card);
    formatLabel->setObjectName("settingsLabel");

    m_timeFormatCombo = new QComboBox(card);
    m_timeFormatCombo->addItems({"ЧЧ:ММ:СС", "ЧЧ:ММ"});
    m_timeFormatCombo->setFixedWidth(150);
    m_timeFormatCombo->setObjectName("filterCombo");

    formatRow->addWidget(formatLabel);
    formatRow->addWidget(m_timeFormatCombo);
    formatRow->addStretch();
    cardLayout->addLayout(formatRow);

    // 2. Первый день недели
    auto *firstDayRow = new QHBoxLayout();
    auto *firstDayLabel = new QLabel("Первый день недели:", card);
    firstDayLabel->setObjectName("settingsLabel");

    m_firstDayCombo = new QComboBox(card);
    m_firstDayCombo->addItems({"Понедельник", "Воскресенье"});
    m_firstDayCombo->setObjectName("filterCombo");
    m_firstDayCombo->setFixedWidth(150);

    const int savedFirstDay = QSettings().value("settings/firstDay", 0).toInt();
    m_firstDayCombo->setCurrentIndex(savedFirstDay);

    firstDayRow->addWidget(firstDayLabel);
    firstDayRow->addWidget(m_firstDayCombo);
    firstDayRow->addStretch();
    cardLayout->addLayout(firstDayRow);

    // 3. Восстановление незавершённого таймера
    m_restoreTimerCheck = new QCheckBox("Восстанавливать незавершенный таймер при запуске", card);
    m_restoreTimerCheck->setChecked(true);
    m_restoreTimerCheck->setObjectName("settingsCheckbox");
    cardLayout->addWidget(m_restoreTimerCheck);

    // 4. Путь к файлу данных и действия с ним
    auto *pathRow = new QHBoxLayout();
    auto *pathLabel = new QLabel("Файл данных:", card);
    pathLabel->setObjectName("settingsLabel");

    const QString filePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/timetracker.json";
    m_filePathLabel = new QLabel(filePath, card);
    m_filePathLabel->setObjectName("settingsPathLabel");

    auto *openFolderBtn = new QPushButton("Открыть папку", card);
    openFolderBtn->setObjectName("btnExport");
    openFolderBtn->setCursor(Qt::PointingHandCursor);

    pathRow->addWidget(pathLabel);
    pathRow->addWidget(m_filePathLabel);
    pathRow->addWidget(openFolderBtn);
    pathRow->addStretch();
    cardLayout->addLayout(pathRow);

    auto *dataActionsRow = new QHBoxLayout();
    auto *btnImport = new QPushButton("📤 Импорт из CSV", card);
    btnImport->setObjectName("btnExport");
    btnImport->setCursor(Qt::PointingHandCursor);

    dataActionsRow->addWidget(btnImport);
    dataActionsRow->addStretch();
    cardLayout->addLayout(dataActionsRow);

    // 5. Справка по горячим клавишам
    auto *line = new QFrame(card);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet("color: #ccc;");
    cardLayout->addWidget(line);

    auto *hotkeysTitle = new QLabel("Горячие клавиши:", card);
    hotkeysTitle->setObjectName("settingsTitle");
    hotkeysTitle->setStyleSheet("font-size: 18px; margin-top: 10px;");
    cardLayout->addWidget(hotkeysTitle);

    auto *hotkeysLayout = new QGridLayout();
    hotkeysLayout->setSpacing(10);

    auto addHotkeyRow = [&](int row, const QString& action, const QString& shortcut) {
        auto *lblAction = new QLabel(action, card);
        auto *lblKey = new QLabel(QString("<b>%1</b>").arg(shortcut), card);
        lblAction->setObjectName("settingsLabel");
        lblKey->setObjectName("settingsLabel");
        hotkeysLayout->addWidget(lblAction, row, 0);
        hotkeysLayout->addWidget(lblKey, row, 1);
    };

    addHotkeyRow(0, "Старт / Пауза:", "Space");
    addHotkeyRow(1, "Остановить и сохранить:", "Ctrl + Space");
    addHotkeyRow(2, "Отменить действие (Undo):", "Ctrl + Z");
    addHotkeyRow(3, "Копировать записи:", "Ctrl + C");

    hotkeysLayout->setColumnStretch(2, 1);
    cardLayout->addLayout(hotkeysLayout);
    cardLayout->addStretch();

    mainLayout->addWidget(card);
    mainLayout->addStretch();

    // === ОБРАБОТЧИКИ ИЗМЕНЕНИЙ ===
    connect(m_timeFormatCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        QSettings settings;
        settings.setValue("settings/showSeconds", index == 0);
        settings.sync();
        emit timeFormatChanged(index == 0);
    });

    connect(m_firstDayCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        QSettings settings;
        settings.setValue("settings/firstDay", index);
        settings.sync();
        emit settingsChanged();
    });

    connect(m_restoreTimerCheck, &QCheckBox::toggled, this, [](bool checked) {
        QSettings settings;
        settings.setValue("settings/restoreTimer", checked);
        settings.sync();
    });

    connect(openFolderBtn, &QPushButton::clicked, this, [filePath]() {
        const QFileInfo fileInfo(filePath);
        QDesktopServices::openUrl(QUrl::fromLocalFile(fileInfo.absolutePath()));
    });

    connect(btnImport, &QPushButton::clicked, this, &SettingsPage::importRequested);
}

void SettingsPage::setTimeFormat(bool showSeconds) {
    const QSignalBlocker blocker(m_timeFormatCombo);
    m_timeFormatCombo->setCurrentIndex(showSeconds ? 0 : 1);
}

void SettingsPage::setRestoreTimer(bool restore) {
    const QSignalBlocker blocker(m_restoreTimerCheck);
    m_restoreTimerCheck->setChecked(restore);
}
