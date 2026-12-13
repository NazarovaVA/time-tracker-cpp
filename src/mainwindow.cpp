#include "mainwindow.h"

#include <QButtonGroup>
#include <QCloseEvent>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QMessageBox>

#include "aboutpage.h"
#include "dashboardpage.h"
#include "settingspage.h"
#include "statspage.h"
#include "toggleswitch.h"
#include "welcomepage.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Time Tracker");
    resize(1200, 780);

    QSettings settings;
    restoreGeometry(settings.value("window/geometry").toByteArray());

    auto *central = new BackgroundWidget(this);
    setCentralWidget(central);

    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // === БОКОВАЯ ПАНЕЛЬ (САЙДБАР) ===
    auto *sidebar = new QWidget(central);
    sidebar->setFixedWidth(240);
    sidebar->setObjectName("sidebar");

    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(0);
    sidebarLayout->addSpacing(30);

    // Блок логотипа
    auto *logoBlock = new QWidget(sidebar);
    logoBlock->setFixedHeight(91);
    auto *logoLayout = new QHBoxLayout(logoBlock);
    logoLayout->setContentsMargins(12, 0, 12, 0);
    logoLayout->setSpacing(7);

    auto *logoIcon = new QLabel(logoBlock);
    logoIcon->setFixedSize(91, 91);
    logoIcon->setStyleSheet("background: transparent;");
    QPixmap logoPix(":/images/app_icon.png");
    logoIcon->setPixmap(logoPix.scaled(91, 91, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoIcon->setAlignment(Qt::AlignCenter);

    auto *logoText = new QLabel("Time\nTracker", logoBlock);
    logoText->setAlignment(Qt::AlignCenter);
    logoText->setObjectName("logoText");

    logoLayout->addWidget(logoIcon);
    logoLayout->addWidget(logoText, 1);
    sidebarLayout->addWidget(logoBlock);
    sidebarLayout->addSpacing(80);

    // Блок меню навигации
    auto *menuBlock = new QWidget(sidebar);
    menuBlock->setFixedHeight(390);
    menuBlock->setStyleSheet("background: transparent;");
    auto *menuLayout = new QVBoxLayout(menuBlock);
    menuLayout->setContentsMargins(0, 0, 0, 0);
    menuLayout->setSpacing(0);
    menuLayout->setAlignment(Qt::AlignLeft);

    m_menuGroup = new QButtonGroup(this);
    m_menuGroup->setExclusive(true);

    m_btnDashboard = createMenuButton("Дашборд", ":/images/home.png", menuBlock);
    QToolButton *btnStats = createMenuButton("Статистика", ":/images/chart.png", menuBlock);
    QToolButton *btnSettings = createMenuButton("Настройки", ":/images/settings.png", menuBlock);

    menuLayout->addWidget(m_btnDashboard->parentWidget());
    menuLayout->addWidget(btnStats->parentWidget());
    menuLayout->addWidget(btnSettings->parentWidget());

    sidebarLayout->addWidget(menuBlock);
    sidebarLayout->addSpacing(80);

    // Нижний блок (переключатель темы и кнопка "О программе")
    auto *bottomBlock = new QWidget(sidebar);
    bottomBlock->setStyleSheet("background: transparent;");
    auto *bottomLayout = new QVBoxLayout(bottomBlock);
    bottomLayout->setContentsMargins(0, 0, 0, 0);
    bottomLayout->setSpacing(0);
    bottomLayout->setAlignment(Qt::AlignHCenter);

    m_themeSwitch = new ToggleSwitch(bottomBlock);
    m_themeSwitch->setFixedSize(120, 50);
    connect(m_themeSwitch, &ToggleSwitch::toggled, this, &MainWindow::applyTheme);

    auto *btnAbout = new QPushButton("О программе", bottomBlock);
    btnAbout->setFlat(true);
    btnAbout->setObjectName("btnAbout");
    btnAbout->setCursor(Qt::PointingHandCursor);

    bottomLayout->addWidget(m_themeSwitch);
    bottomLayout->addSpacing(30);
    bottomLayout->addWidget(btnAbout);
    bottomLayout->addSpacing(30);

    sidebarLayout->addWidget(bottomBlock);
    sidebarLayout->addStretch();

    // === СТЕК СТРАНИЦ ===
    m_pages = new QStackedWidget(central);

    m_welcomePage = new WelcomePage(this);
    m_dashPage = new DashboardPage(this);
    m_statsPage = new StatsPage(this);
    m_settingsPage = new SettingsPage(this);

    m_pages->addWidget(m_welcomePage);       // 0
    m_pages->addWidget(m_dashPage);          // 1
    m_pages->addWidget(m_statsPage);         // 2
    m_pages->addWidget(m_settingsPage);      // 3
    m_pages->addWidget(new AboutPage(this)); // 4

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(m_pages);

    // Загрузка сохранённых настроек
    const bool showSeconds = settings.value("settings/showSeconds", true).toBool();
    const bool restoreTimer = settings.value("settings/restoreTimer", true).toBool();

    m_settingsPage->setTimeFormat(showSeconds);
    m_settingsPage->setRestoreTimer(restoreTimer);
    m_dashPage->setTimeFormat(showSeconds);
    m_statsPage->setTimeFormat(showSeconds);

    // Связи сигналов и слотов
    connect(m_dashPage, &DashboardPage::timerTicked, this, [this](const QString &title, const QString &time) {
        setWindowTitle(QString("[%1] %2 — TimeTracker").arg(time, title));
    });

    connect(m_dashPage, &DashboardPage::timerStopped, this, [this]() {
        setWindowTitle("Time Tracker - удобный учёт рабочего времени");
    });

    connect(m_welcomePage, &WelcomePage::quickStartClicked, this, [this]() {
        m_btnDashboard->setChecked(true);
        m_pages->setCurrentIndex(1);

        const auto &entries = m_dashPage->getEntries();
        for (int i = entries.size() - 1; i >= 0; --i) {
            if (m_dashPage->startTaskById(entries[i].taskId)) {
                break;
            }
        }
    });

    updateWelcomeQuickStart();

    connect(m_settingsPage, &SettingsPage::timeFormatChanged, this, [this](bool showSec) {
        if (m_dashPage) m_dashPage->setTimeFormat(showSec);
        if (m_statsPage) {
            m_statsPage->setTimeFormat(showSec);
            m_statsPage->updateStats(m_dashPage->getEntries());
        }
    });

    connect(m_settingsPage, &SettingsPage::importRequested, m_dashPage, &DashboardPage::importCSV);

    connect(m_btnDashboard, &QToolButton::toggled, this, [this](bool checked) {
        if (checked) m_pages->setCurrentIndex(1);
    });

    connect(btnStats, &QToolButton::toggled, this, [this](bool checked) {
        if (checked) {
            m_statsPage->updateStats(m_dashPage->getEntries());
            m_pages->setCurrentIndex(2);
        }
    });

    connect(btnSettings, &QToolButton::toggled, this, [this](bool checked) {
        if (checked) m_pages->setCurrentIndex(3);
    });

    connect(btnAbout, &QPushButton::clicked, this, [this]() {
        m_pages->setCurrentIndex(4);
        m_menuGroup->setExclusive(false);
        for (QAbstractButton *btn : m_menuGroup->buttons()) {
            btn->setChecked(false);
        }
        m_menuGroup->setExclusive(true);
    });

    applyTheme(false);

    // Глобальные горячие клавиши
    auto *spaceShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(spaceShortcut, &QShortcut::activated, m_dashPage, &DashboardPage::triggerStartPause);

    auto *stopShortcut = new QShortcut(QKeySequence("Ctrl+Space"), this);
    connect(stopShortcut, &QShortcut::activated, m_dashPage, &DashboardPage::triggerStop);
}

QToolButton *MainWindow::createMenuButton(const QString& text, const QString& iconPath, QWidget *parent) {
    auto *container = new QWidget(parent);
    container->setFixedSize(240, 124);
    container->setAttribute(Qt::WA_StyledBackground, true);

    auto *btn = new QToolButton(container);
    btn->setFixedSize(180, 84);
    btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btn->setText(text);
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->move(27, 20);

    if (!iconPath.isEmpty()) {
        btn->setIcon(QIcon(iconPath));
    }
    btn->setIconSize(QSize(50, 50));

    connect(btn, &QToolButton::toggled, this, &MainWindow::updateMenuStyles);
    m_menuGroup->addButton(btn);
    return btn;
}

void MainWindow::updateMenuStyles() {
    for (QAbstractButton *btn : m_menuGroup->buttons()) {
        auto *toolBtn = qobject_cast<QToolButton*>(btn);
        if (!toolBtn) continue;

        QWidget *container = toolBtn->parentWidget();

        if (m_isDarkTheme) {
            toolBtn->setStyleSheet(
                "QToolButton { background-color: #364935; border: 3px solid #0D1B28; "
                "border-radius: 10px; color: #FEF7DB; font-size: 14px; }"
                );
            if (toolBtn->isChecked()) {
                container->setStyleSheet(
                    "background-color: #0F2847; border: 3px solid #0D1B28; "
                    "border-top-left-radius: 0px; border-bottom-left-radius: 0px; "
                    "border-top-right-radius: 30px; border-bottom-right-radius: 30px;"
                    );
            } else {
                container->setStyleSheet("background-color: transparent; border: none;");
            }
        } else {
            toolBtn->setStyleSheet(
                "QToolButton { background-color: #B2BB90; border: 3px solid #68684F; "
                "border-radius: 10px; color: #333333; font-size: 14px; }"
                );
            if (toolBtn->isChecked()) {
                container->setStyleSheet(
                    "background-color: #FEF7DB; border: 3px solid #68684F; "
                    "border-top-left-radius: 0px; border-bottom-left-radius: 0px; "
                    "border-top-right-radius: 30px; border-bottom-right-radius: 30px;"
                    );
            } else {
                container->setStyleSheet("background-color: transparent; border: none;");
            }
        }
    }
}

void MainWindow::applyTheme(bool isDark) {
    m_isDarkTheme = isDark;
    auto *central = static_cast<BackgroundWidget*>(centralWidget());

    QFile file(":/styles/theme.qss");
    if (file.open(QFile::ReadOnly | QFile::Text)) {
        QString style = file.readAll();

        if (isDark) {
            central->setBackground(":/images/bg-dark.jpg");

            style.replace("@SIDEBAR_BG", "rgba(13, 27, 40, 0.8)");
            style.replace("@CARD_BG", "rgba(13, 27, 40, 0.85)");
            style.replace("@TEXT_COLOR", "#FEF7DB");
            style.replace("@TEXT_MUTED", "#B2BB90");

            style.replace("@BUTTON_BG", "#364935");
            style.replace("@BORDER_COLOR", "#0D1B28");
            style.replace("@BUTTON_TEXT", "#FEF7DB");

            style.replace("@BTN_START_BG", "#364935");
            style.replace("@BTN_START_HOVER", "#455535");
            style.replace("@BTN_PAUSE_BG", "#364935");
            style.replace("@BTN_PAUSE_HOVER", "#455535");
            style.replace("@BTN_STOP_BG", "#364935");
            style.replace("@BTN_STOP_HOVER", "#455535");

            style.replace("@TABLE_ITEM_BG", "rgba(13, 27, 40, 0.4)");
            style.replace("@TABLE_ITEM_SEL", "#0F2847");
            style.replace("@BTN_DISABLED", "#0F2847");
            style.replace("@INPUT_BG", "#0D1B28");

            m_themeSwitch->setThemeColors(QColor("#0D1B28"), QColor("#364935"), QColor("#0D1B28"));
        } else {
            central->setBackground(":/images/bg-light.jpg");

            style.replace("@SIDEBAR_BG", "rgba(178, 187, 144, 0.6)");
            style.replace("@CARD_BG", "rgba(178, 187, 144, 0.2)");
            style.replace("@TEXT_COLOR", "#333333");
            style.replace("@TEXT_MUTED", "#666666");

            style.replace("@BUTTON_BG", "#B2BB90");
            style.replace("@BORDER_COLOR", "#68684F");
            style.replace("@BUTTON_TEXT", "#333333");

            style.replace("@BTN_START_BG", "#B2BB90");
            style.replace("@BTN_START_HOVER", "#A0B990");
            style.replace("@BTN_PAUSE_BG", "#B2BB90");
            style.replace("@BTN_PAUSE_HOVER", "#A0B990");
            style.replace("@BTN_STOP_BG", "#B2BB90");
            style.replace("@BTN_STOP_HOVER", "#A0B990");

            style.replace("@TABLE_ITEM_BG", "rgba(254, 247, 219, 0.35)");
            style.replace("@TABLE_ITEM_SEL", "#FEF7DB");
            style.replace("@BTN_DISABLED", "#FEF7DB");
            style.replace("@INPUT_BG", "#FEF7DB");

            m_themeSwitch->setThemeColors(QColor("#FEF7DB"), QColor("#B2BB90"), QColor("#68684F"));
        }

        if (m_statsPage) {
            m_statsPage->setTextColor(isDark ? QColor("#FEF7DB") : QColor("#333333"));
        }

        setStyleSheet(style);
    }

    updateMenuStyles();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    // Если Дашборд существует и таймер идет
    if (m_dashPage && m_dashPage->isTimerRunning()) {
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Таймер активен");
        msgBox.setText("У вас запущен таймер. Что вы хотите сделать?");

        QPushButton *btnSave = msgBox.addButton("Остановить и сохранить", QMessageBox::YesRole);
        QPushButton *btnKeep = msgBox.addButton("Выйти, оставив таймер", QMessageBox::NoRole);
        QPushButton *btnCancel = msgBox.addButton("Отмена", QMessageBox::RejectRole);

        msgBox.exec();

        if (msgBox.clickedButton() == btnSave) {
            m_dashPage->stopAndSave();
        }
        else if (msgBox.clickedButton() == btnKeep) {
            m_dashPage->saveTimerState();
        }
        else if (msgBox.clickedButton() == btnCancel) {
            event->ignore();
            return;
        }
    }

    QSettings settings;
    settings.setValue("window/geometry", saveGeometry());

    QMainWindow::closeEvent(event);
}

void MainWindow::updateWelcomeQuickStart() {
    const auto &entries = m_dashPage->getEntries();
    if (entries.isEmpty() || m_dashPage->isTimerRunning()) {
        m_welcomePage->hideQuickStart();
        return;
    }

    for (int i = entries.size() - 1; i >= 0; --i) {
        m_welcomePage->setLastTask(entries[i].taskTitle);
        return;
    }
    m_welcomePage->hideQuickStart();
}
