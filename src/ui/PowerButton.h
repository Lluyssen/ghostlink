#pragma once

#include <QAbstractButton>
#include <QVariantAnimation>

namespace ghostlink {

// Large round connect button drawn with QPainter. A rotating arc shows the
// "connecting" state; the colour follows the connection state.
class PowerButton : public QAbstractButton
{
    Q_OBJECT
public:
    enum class State { Disconnected, Connecting, Connected };

    explicit PowerButton(QWidget *parent = nullptr);

    void setState(State s);
    State state() const { return m_state; }

    QSize sizeHint() const override { return {164, 164}; }
    QSize minimumSizeHint() const override { return {136, 136}; }

protected:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void leaveEvent(QEvent *) override;

private:
    State m_state = State::Disconnected;
    QVariantAnimation m_spin;
    qreal m_angle = 0;
    bool m_hover = false;
};

} // namespace ghostlink
