#include "statspage.h"

#include <algorithm>
#include <QCalendarWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
const QList<QColor>& chartColors() {
    static const QList<QColor> colors = {
        QColor("#3B82F6"), QColor("#10B981"), QColor("#F59E0B"),
        QColor("#EF4444"), QColor("#8B5CF6"), QColor("#EC4899"),
        QColor("#FFFF00"), QColor("#F97316"), QColor("#6366F1"), QColor("#84CC16")
    };
    return colors;
}
} // namespace

PieChartWidget::PieChartWidget(QWidget *parent) : QWidget(parent) {}

void PieChartWidget::setTextColor(const QColor &color) {
    m_textColor = color;
    update();
}

void PieChartWidget::setData(const QList<QPair<QString, int>> &data) {
    m_data = data;
    update();
}

void PieChartWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    if (m_data.isEmpty()) return;

    int total = 0;
    for (const auto &item : m_data) {
        total += item.second;
    }
    if (total <= 0) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const auto &colors = chartColors();
    const int pieSize = qMin(width(), height()) - 40;
    const QRectF rect((width() - pieSize) / 2.0, (height() - pieSize) / 2.0, pieSize, pieSize);

    int startAngle = 0;
    int colorIdx = 0;

    for (const auto &item : m_data) {
        const int spanAngle = (item.second * 360 * 16) / total;

        if (item.first == "Прочее") {
            painter.setBrush(QColor("#9CA3AF"));
        } else {
            painter.setBrush(colors[colorIdx % colors.size()]);
            colorIdx++;
        }

        painter.setPen(Qt::NoPen);
        painter.drawPie(rect, startAngle, spanAngle);
        startAngle += spanAngle;
    }
}

BarChartWidget::BarChartWidget(QWidget *parent) : QWidget(parent) {}

void BarChartWidget::setTextColor(const QColor &color) {
    m_textColor = color;
    update();
}

void BarChartWidget::setData(const QMap<QDate, int> &data) {
    m_data = data;
    const int minWidth = m_data.size() * 80 + 40;
    setMinimumWidth(minWidth);
    update();
}

void BarChartWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    if (m_data.isEmpty()) return;

    int maxVal = 0;
    for (int val : m_data) {
        if (val > maxVal) maxVal = val;
    }
    if (maxVal == 0) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setFont(QFont("Shantell Sans", 12));

    const int numBars = m_data.size();
    const int bottom = height() - 30;
    const int top = 30;
    const int availableHeight = bottom - top;

    const int maxBarWidth = 60;
    const int spacing = 20;
    const int totalWidth = numBars * maxBarWidth + (numBars - 1) * spacing;
    const int startX = qMax(20, (width() - totalWidth) / 2);

    int i = 0;
    for (auto it = m_data.begin(); it != m_data.end(); ++it) {
        const int barHeight = (it.value() * availableHeight) / maxVal;
        const int x = startX + i * (maxBarWidth + spacing);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#364935"));
        painter.drawRoundedRect(QRect(x, bottom - barHeight, maxBarWidth, barHeight), 5, 5);

        painter.setPen(m_textColor);
        painter.drawText(QRect(x - spacing / 2, bottom, maxBarWidth + spacing, 30),
                         Qt::AlignCenter, it.key().toString("dd.MM"));
        painter.drawText(QRect(x - spacing / 2, bottom - barHeight - 20, maxBarWidth + spacing, 20),
                         Qt::AlignCenter, QString::number(it.value() / 60) + "м");
        i++;
    }
}

StatsPage::StatsPage(QWidget *parent) : QWidget(parent) {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 20, 40, 20);
    mainLayout->setSpacing(15);

    // 1. Верхняя панель фильтров
    auto *topRow = new QHBoxLayout();

    auto *groupLabel = new QLabel("Группировка:", this);
    groupLabel->setObjectName("statsLabel");

    m_groupByCombo = new QComboBox(this);
    m_groupByCombo->addItems({"По категориям", "По задачам"});
    m_groupByCombo->setObjectName("filterCombo");

    auto *periodLabel = new QLabel("Период:", this);
    periodLabel->setObjectName("statsLabel");

    m_periodCombo = new QComboBox(this);
    m_periodCombo->addItems({"Сегодня", "Неделя", "Месяц", "Всё время", "Другой период"});
    m_periodCombo->setObjectName("filterCombo");

    m_fromLabel = new QLabel("с", this);
    m_fromLabel->setObjectName("dateLabel");
    m_fromLabel->setVisible(false);

    m_startDateEdit = new QDateEdit(QDate::currentDate().addDays(-7), this);
    m_startDateEdit->setCalendarPopup(true);
    m_startDateEdit->setDisplayFormat("dd.MM.yyyy");
    m_startDateEdit->setObjectName("statsDateEdit");
    m_startDateEdit->setVisible(false);
    if (QCalendarWidget *cal = m_startDateEdit->calendarWidget()) {
        cal->setGridVisible(true);
    }

    m_toLabel = new QLabel("по", this);
    m_toLabel->setObjectName("dateLabel");
    m_toLabel->setVisible(false);

    m_endDateEdit = new QDateEdit(QDate::currentDate(), this);
    m_endDateEdit->setCalendarPopup(true);
    m_endDateEdit->setDisplayFormat("dd.MM.yyyy");
    m_endDateEdit->setObjectName("statsDateEdit");
    m_endDateEdit->setVisible(false);
    if (QCalendarWidget *cal = m_endDateEdit->calendarWidget()) {
        cal->setGridVisible(true);
    }

    topRow->addWidget(groupLabel);
    topRow->addWidget(m_groupByCombo);
    topRow->addSpacing(20);
    topRow->addWidget(periodLabel);
    topRow->addWidget(m_periodCombo);
    topRow->addWidget(m_fromLabel);
    topRow->addWidget(m_startDateEdit);
    topRow->addWidget(m_toLabel);
    topRow->addWidget(m_endDateEdit);
    topRow->addStretch();

    mainLayout->addLayout(topRow);

    // 2. Карточка с общим временем и сравнением периодов
    auto *totalCard = new QFrame(this);
    totalCard->setObjectName("timerCard");
    totalCard->setAttribute(Qt::WA_StyledBackground, true);

    auto *totalLayout = new QVBoxLayout(totalCard);
    totalLayout->setContentsMargins(20, 20, 20, 20);
    totalLayout->setSpacing(5);

    auto *title = new QLabel("Затраченное время:", totalCard);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 18px; color: #666;");

    m_totalTimeLabel = new QLabel("00:00:00", totalCard);
    m_totalTimeLabel->setAlignment(Qt::AlignCenter);
    m_totalTimeLabel->setObjectName("totalTimeLabel");

    m_comparisonLabel = new QLabel("", totalCard);
    m_comparisonLabel->setAlignment(Qt::AlignCenter);
    m_comparisonLabel->setStyleSheet("font-size: 16px; font-weight: bold; margin-top: 5px;");

    totalLayout->addWidget(title);
    totalLayout->addWidget(m_totalTimeLabel);
    totalLayout->addWidget(m_comparisonLabel);
    mainLayout->addWidget(totalCard);

    // 3. Графики и таблица
    auto *bottomLayout = new QHBoxLayout();
    auto *leftLayout = new QVBoxLayout();

    auto *chartControlsLayout = new QHBoxLayout();
    auto *chartLabel = new QLabel("Вид диаграммы:", this);
    chartLabel->setObjectName("chartTypeLabel");

    m_chartTypeCombo = new QComboBox(this);
    m_chartTypeCombo->addItems({"Круговая", "Столбчатая"});
    m_chartTypeCombo->setObjectName("filterCombo");
    m_chartTypeCombo->setFixedWidth(150);

    auto *helpBtn = new QPushButton("?", this);
    helpBtn->setObjectName("helpBtn");
    helpBtn->setFixedSize(28, 28);
    helpBtn->setCursor(Qt::PointingHandCursor);
    helpBtn->setToolTip("Справка по диаграммам");

    chartControlsLayout->addWidget(chartLabel);
    chartControlsLayout->addWidget(m_chartTypeCombo);
    chartControlsLayout->addWidget(helpBtn);
    chartControlsLayout->addStretch();

    m_chartStack = new QStackedWidget(this);
    m_chartStack->setObjectName("chartContainer");
    m_chart = new PieChartWidget(this);
    m_barChart = new BarChartWidget(this);

    auto *barScroll = new QScrollArea(this);
    barScroll->setWidgetResizable(true);
    barScroll->setWidget(m_barChart);
    barScroll->setStyleSheet("background: transparent; border: none;");
    barScroll->viewport()->setStyleSheet("background: transparent;");
    barScroll->setAutoFillBackground(false);
    barScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    barScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_chartStack->addWidget(m_chart);
    m_chartStack->addWidget(barScroll);

    leftLayout->addLayout(chartControlsLayout);
    leftLayout->addWidget(m_chartStack, 1);

    m_table = new QTableWidget(0, 2, this);
    m_table->setObjectName("mainTable");
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->setShowGrid(false);

    QHeaderView *header = m_table->horizontalHeader();
    header->setDefaultAlignment(Qt::AlignCenter);
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(40);
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setColumnWidth(1, 120);

    bottomLayout->addLayout(leftLayout, 1);
    bottomLayout->addWidget(m_table, 1);
    mainLayout->addLayout(bottomLayout, 1);

    // Подключение сигналов
    connect(m_groupByCombo, &QComboBox::currentIndexChanged, this, &StatsPage::applyPeriodFilter);

    connect(m_periodCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        const bool isCustom = (index == 4);
        m_startDateEdit->setVisible(isCustom);
        m_endDateEdit->setVisible(isCustom);
        m_fromLabel->setVisible(isCustom);
        m_toLabel->setVisible(isCustom);
        applyPeriodFilter();
    });

    connect(m_startDateEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        m_endDateEdit->setMinimumDate(date);
        if (m_endDateEdit->date() < date) {
            m_endDateEdit->setDate(date);
        }
        applyPeriodFilter();
    });

    connect(m_endDateEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        m_startDateEdit->setMaximumDate(date);
        if (m_startDateEdit->date() > date) {
            m_startDateEdit->setDate(date);
        }
        applyPeriodFilter();
    });

    connect(m_chartTypeCombo, &QComboBox::currentIndexChanged, m_chartStack, &QStackedWidget::setCurrentIndex);

    connect(helpBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this, "Справка по диаграммам",
                                 "<b>Круговая диаграмма:</b><br>"
                                 "Показывает, на <i>что</i> именно вы тратите время (распределение по категориям или задачам).<br><br>"
                                 "<b>Столбчатая диаграмма:</b><br>"
                                 "Показывает, <i>когда</i> вы работаете (активность по дням).");
    });
}

void StatsPage::setTextColor(const QColor &color) {
    m_chart->setTextColor(color);
    m_barChart->setTextColor(color);
}

void StatsPage::updateStats(const QVector<TimeEntry>& entries) {
    m_allEntries = entries;
    applyPeriodFilter();
}

void StatsPage::applyPeriodFilter() {
    const QDate today = QDate::currentDate();
    QDate startDate;
    QDate endDate = today;
    const int index = m_periodCombo->currentIndex();

    if (index == 0) {
        startDate = today;
    } else if (index == 1) {
        const int firstDaySetting = QSettings().value("settings/firstDay", 0).toInt();
        const int dayOfWeek = today.dayOfWeek();
        startDate = (firstDaySetting == 0)
                        ? today.addDays(-(dayOfWeek - 1))
                        : today.addDays(-(dayOfWeek % 7));
        endDate = today;
    } else if (index == 2) {
        startDate = today.addMonths(-1);
    } else if (index == 3) {
        startDate = QDate(2000, 1, 1);
    } else if (index == 4) {
        startDate = m_startDateEdit->date();
        endDate = m_endDateEdit->date();
        if (startDate > endDate) std::swap(startDate, endDate);
    }

    // 1. Общее время и сравнение с прошлым периодом
    const int currentPeriodSec = calculateTotalForPeriod(m_allEntries, startDate, endDate);
    int previousPeriodSec = 0;

    if (index != 3) {
        const int days = static_cast<int>(startDate.daysTo(endDate));
        const QDate prevStart = startDate.addDays(-days - 1);
        const QDate prevEnd = startDate.addDays(-1);
        previousPeriodSec = calculateTotalForPeriod(m_allEntries, prevStart, prevEnd);
    }

    const int h = currentPeriodSec / 3600;
    const int m = (currentPeriodSec % 3600) / 60;
    const int s = currentPeriodSec % 60;

    const QString totalStr = m_showSeconds
                                 ? QString("%1:%2:%3").arg(h, 2, 10, QChar('0')).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'))
                                 : QString("%1:%2").arg(h, 2, 10, QChar('0')).arg(m, 2, 10, QChar('0'));
    m_totalTimeLabel->setText(totalStr);

    QString periodName = "предыдущим периодом";
    if (index == 0) periodName = "вчерашним днем";
    else if (index == 1) periodName = "прошлой неделей";
    else if (index == 2) periodName = "прошлым месяцем";

    if (index == 3 || (previousPeriodSec == 0 && currentPeriodSec == 0)) {
        m_comparisonLabel->clear();
    } else if (previousPeriodSec == 0 && currentPeriodSec > 0) {
        m_comparisonLabel->setText("Нет данных за прошлый период");
        m_comparisonLabel->setStyleSheet("font-size: 14px; color: #888;");
    } else if (previousPeriodSec > 0) {
        const double diff = (static_cast<double>(currentPeriodSec) - previousPeriodSec) / previousPeriodSec * 100.0;
        if (diff > 0.0) {
            m_comparisonLabel->setText(QString("▲ +%1% по сравнению с %2").arg(QString::number(diff, 'f', 1), periodName));
            m_comparisonLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #10B981;");
        } else if (diff < 0.0) {
            m_comparisonLabel->setText(QString("▼ %1% по сравнению с %2").arg(QString::number(diff, 'f', 1), periodName));
            m_comparisonLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #EF4444;");
        } else {
            m_comparisonLabel->setText("Без изменений");
            m_comparisonLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #666;");
        }
    }

    // 2. Сбор данных по группам и дням
    QMap<QString, int> groupTime;
    QMap<QDate, int> dailyTime;
    const bool byTask = (m_groupByCombo->currentIndex() == 1);

    for (const TimeEntry &e : m_allEntries) {
        const QDate entryDate = e.startTime.date();
        if (entryDate >= startDate && entryDate <= endDate) {
            if (byTask) groupTime[e.taskTitle] += e.durationSec;
            else groupTime[e.category] += e.durationSec;
            dailyTime[entryDate] += e.durationSec;
        }
    }

    // 3. Группировка Топ-7 + Прочее
    QList<QPair<QString, int>> sortedList;
    for (auto it = groupTime.begin(); it != groupTime.end(); ++it) {
        sortedList.append({it.key(), it.value()});
    }

    std::sort(sortedList.begin(), sortedList.end(), [](const QPair<QString, int> &a, const QPair<QString, int> &b) {
        return a.second > b.second;
    });

    QList<QPair<QString, int>> finalGroups;
    int otherTime = 0;
    const int maxItems = 7;

    for (int i = 0; i < sortedList.size(); ++i) {
        if (i < maxItems) finalGroups.append(sortedList[i]);
        else otherTime += sortedList[i].second;
    }
    if (otherTime > 0) finalGroups.append({"Прочее", otherTime});

    // 4. Заполнение таблицы
    m_table->setRowCount(0);
    m_table->setHorizontalHeaderLabels({byTask ? "Задача" : "Категория", "Время"});

    const auto &colors = chartColors();
    auto makeSquare = [](const QColor &color) {
        QPixmap pixmap(16, 16);
        pixmap.fill(color);
        return QIcon(pixmap);
    };

    int colorIdx = 0;
    for (const auto &group : finalGroups) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *nameItem = new QTableWidgetItem(group.first);
        if (group.first == "Прочее") {
            nameItem->setIcon(makeSquare(QColor("#9CA3AF")));
        } else {
            nameItem->setIcon(makeSquare(colors[colorIdx % colors.size()]));
            colorIdx++;
        }
        nameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        nameItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        const int ch = group.second / 3600;
        const int cm = (group.second % 3600) / 60;
        auto *timeItem = new QTableWidgetItem(QString("%1ч %2м").arg(ch).arg(cm));
        timeItem->setTextAlignment(Qt::AlignCenter);
        timeItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        m_table->setItem(row, 0, nameItem);
        m_table->setItem(row, 1, timeItem);
    }

    // 5. Обновление графиков
    m_chart->setData(finalGroups);
    m_barChart->setData(dailyTime);
}

int StatsPage::calculateTotalForPeriod(const QVector<TimeEntry>& entries, QDate start, QDate end) const {
    int total = 0;
    for (const TimeEntry &e : entries) {
        const QDate entryDate = e.startTime.date();
        if (entryDate >= start && entryDate <= end) {
            total += e.durationSec;
        }
    }
    return total;
}

void StatsPage::setTimeFormat(bool showSeconds) {
    m_showSeconds = showSeconds;
    applyPeriodFilter();
}
