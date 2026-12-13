#ifndef STATSPAGE_H
#define STATSPAGE_H

#include <QColor>
#include <QDate>
#include <QList>
#include <QMap>
#include <QPair>
#include <QVector>
#include <QWidget>

#include "timeentry.h"

class QComboBox;
class QDateEdit;
class QLabel;
class QStackedWidget;
class QTableWidget;

/**
 * @brief Виджет круговой диаграммы распределения времени по категориям или задачам.
 */
class PieChartWidget : public QWidget {
    Q_OBJECT

public:
    explicit PieChartWidget(QWidget *parent = nullptr);
    void setData(const QList<QPair<QString, int>> &data);
    void setTextColor(const QColor &color);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<QPair<QString, int>> m_data;
    QColor m_textColor = QColor("#333333");
};

/**
 * @brief Виджет столбчатой диаграммы активности по дням.
 */
class BarChartWidget : public QWidget {
    Q_OBJECT

public:
    explicit BarChartWidget(QWidget *parent = nullptr);
    void setData(const QMap<QDate, int> &data);
    void setTextColor(const QColor &color);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QMap<QDate, int> m_data;
    QColor m_textColor = QColor("#333333");
};

/**
 * @brief Страница аналитики и визуализации статистики затраченного времени.
 */
class StatsPage : public QWidget {
    Q_OBJECT

public:
    explicit StatsPage(QWidget *parent = nullptr);

    void updateStats(const QVector<TimeEntry>& entries);
    void setTextColor(const QColor &color);
    void setTimeFormat(bool showSeconds);

private slots:
    void applyPeriodFilter();

private:
    QVector<TimeEntry> m_allEntries;

    QComboBox *m_periodCombo = nullptr;
    QComboBox *m_groupByCombo = nullptr;
    QDateEdit *m_startDateEdit = nullptr;
    QDateEdit *m_endDateEdit = nullptr;
    QLabel *m_fromLabel = nullptr;
    QLabel *m_toLabel = nullptr;

    QLabel *m_totalTimeLabel = nullptr;
    QLabel *m_comparisonLabel = nullptr;
    QTableWidget *m_table = nullptr;

    QStackedWidget *m_chartStack = nullptr;
    QComboBox *m_chartTypeCombo = nullptr;
    PieChartWidget *m_chart = nullptr;
    BarChartWidget *m_barChart = nullptr;

    bool m_showSeconds = true;

    int calculateTotalForPeriod(const QVector<TimeEntry>& entries, QDate start, QDate end) const;
};

#endif // STATSPAGE_H
