#include "welcomepage.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WelcomePage::WelcomePage(QWidget *parent) : QWidget(parent) {
    setStyleSheet("background: transparent;");

    auto *lay = new QVBoxLayout(this);

    auto *title = new QLabel("Добро пожаловать!", this);
    title->setObjectName("welcomeTitle");
    title->setAlignment(Qt::AlignCenter);

    auto *sub = new QLabel("Выберите раздел в меню слева.", this);
    sub->setObjectName("welcomeSub");
    sub->setAlignment(Qt::AlignCenter);

    m_btnQuickStart = new QPushButton("▶ Продолжить", this);
    m_btnQuickStart->setObjectName("btnQuickStartWelcome");
    m_btnQuickStart->setCursor(Qt::PointingHandCursor);
    m_btnQuickStart->setVisible(false);

    connect(m_btnQuickStart, &QPushButton::clicked, this, &WelcomePage::quickStartClicked);

    lay->addStretch();
    lay->addWidget(title);
    lay->addWidget(sub);
    lay->addSpacing(30);
    lay->addWidget(m_btnQuickStart, 0, Qt::AlignCenter);
    lay->addStretch();
}

void WelcomePage::setLastTask(const QString &taskTitle) {
    m_btnQuickStart->setText(QString("▶ Продолжить: %1").arg(taskTitle));
    m_btnQuickStart->setVisible(true);
}

void WelcomePage::hideQuickStart() {
    m_btnQuickStart->setVisible(false);
}
