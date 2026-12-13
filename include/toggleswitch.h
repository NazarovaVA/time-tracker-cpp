#ifndef TOGGLESWITCH_H
#define TOGGLESWITCH_H

#include <QCheckBox>
#include <QColor>
#include <QPixmap>
#include <QPropertyAnimation>

/**
 * @brief Кастомный анимированный переключатель темы (светлая / тёмная).
 */
class ToggleSwitch : public QCheckBox {
    Q_OBJECT
    Q_PROPERTY(qreal thumbPosition READ thumbPosition WRITE setThumbPosition)

public:
    explicit ToggleSwitch(QWidget *parent = nullptr);
    QSize sizeHint() const override;

    qreal thumbPosition() const { return m_thumbPosition; }
    void setThumbPosition(qreal pos);

    void setThemeColors(const QColor& track, const QColor& thumb, const QColor& border);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool hitButton(const QPoint &pos) const override;

private:
    qreal m_thumbPosition = 0.0; // 0.0 — светлая тема, 1.0 — тёмная тема
    QPropertyAnimation *m_animation = nullptr;

    QPixmap m_sunIcon;
    QPixmap m_moonIcon;

    QColor m_trackColor;
    QColor m_thumbColor;
    QColor m_borderColor;
};

#endif // TOGGLESWITCH_H
