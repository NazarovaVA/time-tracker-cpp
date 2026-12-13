#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QWidget>

class DashboardPage;
class QButtonGroup;
class QStackedWidget;
class QToolButton;
class SettingsPage;
class StatsPage;
class ToggleSwitch;
class WelcomePage;

/**
 * @brief Виджет-контейнер с масштабируемым фоновым изображением.
 */
class BackgroundWidget : public QWidget {
    Q_OBJECT

public:
    explicit BackgroundWidget(QWidget *parent = nullptr) : QWidget(parent) {}

    void setBackground(const QString &path) {
        m_originalBg.load(path);
        updateScaledBg();
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        if (!m_scaledBg.isNull()) {
            painter.drawPixmap(0, 0, m_scaledBg);
        }
    }

    void resizeEvent(QResizeEvent *event) override {
        QWidget::resizeEvent(event);
        updateScaledBg();
    }

private:
    void updateScaledBg() {
        if (m_originalBg.isNull() || width() <= 0 || height() <= 0) return;
        m_scaledBg = m_originalBg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }

    QPixmap m_originalBg;
    QPixmap m_scaledBg;
};

/**
 * @brief Главное окно приложения Time Tracker.
 *
 * Управляет навигацией между страницами, применением светлой и тёмной тем,
 * сохранением геометрии окна и глобальными горячими клавишами.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QStackedWidget *m_pages = nullptr;
    QButtonGroup *m_menuGroup = nullptr;
    ToggleSwitch *m_themeSwitch = nullptr;
    QToolButton *m_btnDashboard = nullptr;
    bool m_isDarkTheme = false;

    WelcomePage *m_welcomePage = nullptr;
    DashboardPage *m_dashPage = nullptr;
    StatsPage *m_statsPage = nullptr;
    SettingsPage *m_settingsPage = nullptr;

    QToolButton *createMenuButton(const QString& text, const QString& iconPath, QWidget *parent);
    void updateMenuStyles();
    void applyTheme(bool isDark);
    void updateWelcomeQuickStart();
};

#endif // MAINWINDOW_H
