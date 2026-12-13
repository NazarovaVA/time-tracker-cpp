#include <QApplication>
#include <QDir>
#include <QFontDatabase>
#include <QIcon>
#include <QLockFile>
#include <QMessageBox>

#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // Настройка метаданных приложения (используется QSettings и путями хранения данных)
    QCoreApplication::setOrganizationName("Student");
    QCoreApplication::setApplicationName("TimeTracker");

    // Подключение пользовательских шрифтов и иконки приложения
    QFontDatabase::addApplicationFont(":/fonts/ShantellSans-Regular.ttf");
    QFontDatabase::addApplicationFont(":/fonts/ShantellSans-Bold.ttf");

    QFont defaultFont("Shantell Sans");
    defaultFont.setPointSize(11);
    app.setFont(defaultFont);
    app.setWindowIcon(QIcon(":/images/app_icon.png"));

    // Защита от одновременного запуска нескольких копий приложения
    const QString lockPath = QDir::temp().filePath("timetracker_app.lock");
    QLockFile lockFile(lockPath);
    if (!lockFile.tryLock(100)) {
        QMessageBox::warning(nullptr, "Ошибка", "Приложение Time Tracker уже запущено!");
        return 1;
    }

    MainWindow mainWindow;
    mainWindow.show();

    return app.exec();
}
