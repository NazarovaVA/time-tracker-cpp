#include "aboutpage.h"

#include <QFrame>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>

AboutPage::AboutPage(QWidget *parent) : QWidget(parent) {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->setAlignment(Qt::AlignCenter);

    // Карточка-контейнер с фоном
    auto *card = new QFrame(this);
    card->setObjectName("aboutCard");
    card->setFixedWidth(900);
    card->setAttribute(Qt::WA_StyledBackground, true);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(40, 40, 40, 40);
    cardLayout->setAlignment(Qt::AlignCenter);

    // Логотип
    auto *logo = new QLabel(card);
    logo->setPixmap(QPixmap(":/images/app_icon.png").scaled(100, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);

    // Название приложения
    auto *title = new QLabel("Time Tracker", card);
    title->setObjectName("aboutTitle");
    title->setAlignment(Qt::AlignCenter);

    // Версия
    auto *version = new QLabel("Версия 1.0.0", card);
    version->setObjectName("aboutVersion");
    version->setAlignment(Qt::AlignCenter);

    // Описание и информация о разработчиках
    auto *info = new QLabel(card);
    info->setObjectName("aboutInfo");
    info->setAlignment(Qt::AlignCenter);
    info->setText(R"(
        <p>Удобное десктопное приложение для учёта рабочего времени.<br>
        Позволяет создавать задачи, отслеживать время,<br>
        анализировать статистику и экспортировать данные.</p>

        <p><b>Разработано в рамках дисциплины:</b><br>
        «Технологии индустриального программирования»</p>

        <p><b>Выполнили:</b><br>
        Назарова Виктория, Хусаинова Диана<br>
        Группа: ЭФБО-04-25</p>

        <p><b>Технологии:</b><br>
        C++17, Qt 6.12, CMake</p>
    )");

    cardLayout->addWidget(logo);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(title);
    cardLayout->addWidget(version);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(info);

    mainLayout->addWidget(card);
}
