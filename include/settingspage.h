#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;

/**
 * @brief Страница настроек приложения и справочной информации о горячих клавишах.
 */
class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);

    void setTimeFormat(bool showSeconds);
    void setRestoreTimer(bool restore);

signals:
    void timeFormatChanged(bool showSeconds);
    void importRequested();
    void settingsChanged();

private:
    QComboBox *m_timeFormatCombo = nullptr;
    QComboBox *m_firstDayCombo = nullptr;
    QCheckBox *m_restoreTimerCheck = nullptr;
    QLabel *m_filePathLabel = nullptr;
};

#endif // SETTINGSPAGE_H
