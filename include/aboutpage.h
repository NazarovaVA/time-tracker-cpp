#ifndef ABOUTPAGE_H
#define ABOUTPAGE_H

#include <QWidget>

/**
 * @brief Страница «О программе» с информацией о приложении, авторах и стеке технологий.
 */
class AboutPage : public QWidget {
    Q_OBJECT

public:
    explicit AboutPage(QWidget *parent = nullptr);
};

#endif // ABOUTPAGE_H
