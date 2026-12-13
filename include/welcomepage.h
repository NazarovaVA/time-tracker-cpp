#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QString>
#include <QWidget>

class QPushButton;

/**
 * @brief Приветственный экран приложения с кнопкой быстрого продолжения последней задачи.
 */
class WelcomePage : public QWidget {
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);

    void setLastTask(const QString &taskTitle);
    void hideQuickStart();

signals:
    void quickStartClicked();

private:
    QPushButton *m_btnQuickStart = nullptr;
};

#endif // WELCOMEPAGE_H
