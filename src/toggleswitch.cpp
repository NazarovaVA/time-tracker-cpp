#include "toggleswitch.h"

#include <QPainter>

ToggleSwitch::ToggleSwitch(QWidget *parent)
    : QCheckBox(parent)
    , m_trackColor("#FEF7DB")
    , m_thumbColor("#B2BB90")
    , m_borderColor("#68684F")
{
    setCursor(Qt::PointingHandCursor);
    setFixedSize(120, 50);

    m_sunIcon.load(":/images/sun.svg");
    m_moonIcon.load(":/images/moon.svg");

    m_animation = new QPropertyAnimation(this, "thumbPosition", this);
    m_animation->setDuration(200);
    m_animation->setEasingCurve(QEasingCurve::InOutQuad);

    connect(this, &QCheckBox::toggled, this, [this](bool checked) {
        m_animation->stop();
        m_animation->setStartValue(m_thumbPosition);
        m_animation->setEndValue(checked ? 1.0 : 0.0);
        m_animation->start();
    });
}

void ToggleSwitch::setThemeColors(const QColor& track, const QColor& thumb, const QColor& border) {
    m_trackColor = track;
    m_thumbColor = thumb;
    m_borderColor = border;
    update();
}

void ToggleSwitch::setThumbPosition(qreal pos) {
    m_thumbPosition = pos;
    update();
}

QSize ToggleSwitch::sizeHint() const {
    return QSize(120, 50);
}

bool ToggleSwitch::hitButton(const QPoint &pos) const {
    return rect().contains(pos);
}

void ToggleSwitch::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    const int penWidth = 3;

    // 1. Фон переключателя
    const QRectF track(1.5, 1.5, width() - 3, height() - 3);
    p.setBrush(m_trackColor);
    p.setPen(QPen(m_borderColor, penWidth));
    p.drawRoundedRect(track, 23.5, 23.5);

    // 2. Бегунок
    const int thumbWidth = 60;
    const int thumbHeight = 40;
    const int marginY = (height() - thumbHeight) / 2;
    const int marginX = 5;
    const qreal availableWidth = width() - thumbWidth - (marginX * 2);
    const qreal xPos = marginX + (availableWidth * m_thumbPosition);
    const QRectF thumbRect(xPos + 1.5, marginY + 1.5, thumbWidth - 3, thumbHeight - 3);

    p.setBrush(m_thumbColor);
    p.setPen(QPen(m_borderColor, penWidth));
    p.drawRoundedRect(thumbRect, 18.5, 18.5);

    // 3. Иконки темы (солнце / луна) с плавным переходом прозрачности
    if (!m_sunIcon.isNull() && !m_moonIcon.isNull()) {
        const int iconSize = 24;
        const QRectF iconRect(thumbRect.center().x() - iconSize / 2.0,
                              thumbRect.center().y() - iconSize / 2.0,
                              iconSize, iconSize);

        if (m_thumbPosition < 0.5) {
            p.setOpacity(1.0 - (m_thumbPosition * 2.0));
            p.drawPixmap(iconRect.toRect(), m_sunIcon);
        } else {
            p.setOpacity((m_thumbPosition - 0.5) * 2.0);
            p.drawPixmap(iconRect.toRect(), m_moonIcon);
        }

        p.setOpacity(1.0);
    }
}

