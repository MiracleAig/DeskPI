#pragma once
#include <QPainter>
#include <QPainterPath>
#include <QQuickPaintedItem>

// Local vectors in a 32-unit view box. No icon font, theme or SVG plugin required.
class PlaybackIcon : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QString symbol READ symbol WRITE setSymbol NOTIFY changed)
    Q_PROPERTY(QColor tint READ tint WRITE setTint NOTIFY changed)
  public:
    explicit PlaybackIcon(QQuickItem *parent = nullptr) : QQuickPaintedItem(parent) {
        setAntialiasing(true);
        setImplicitSize(32, 32);
    }
    QString symbol() const { return m_symbol; }
    QColor tint() const { return m_tint; }
    void setSymbol(QString s) {
        if (s == m_symbol)
            return;
        m_symbol = s;
        update();
        emit changed();
    }
    void setTint(QColor c) {
        if (c == m_tint)
            return;
        m_tint = c;
        update();
        emit changed();
    }
    void paint(QPainter *p) override {
        p->setRenderHint(QPainter::Antialiasing);
        const qreal scale = qMin(width(), height()) / 32.;
        p->translate((width() - 32 * scale) / 2, (height() - 32 * scale) / 2);
        p->scale(scale, scale);
        p->setPen(Qt::NoPen);
        p->setBrush(m_tint);
        auto triangle = [p](qreal x, bool right) {
            QPainterPath path;
            path.moveTo(x + (right ? 0 : 11), 7);
            path.lineTo(x + (right ? 11 : 0), 16);
            path.lineTo(x + (right ? 0 : 11), 25);
            path.closeSubpath();
            p->drawPath(path);
        };
        if (m_symbol == "pause") {
            p->drawRoundedRect(QRectF(8, 6, 5, 20), 1, 1);
            p->drawRoundedRect(QRectF(19, 6, 5, 20), 1, 1);
        } else if (m_symbol == "previous") {
            p->drawRoundedRect(QRectF(5, 7, 3, 18), .6, .6);
            triangle(9, false);
            triangle(18, false);
        } else if (m_symbol == "next") {
            triangle(3, true);
            triangle(12, true);
            p->drawRoundedRect(QRectF(24, 7, 3, 18), .6, .6);
        } else {
            QPainterPath path;
            path.moveTo(9, 5);
            path.lineTo(26, 16);
            path.lineTo(9, 27);
            path.closeSubpath();
            p->drawPath(path);
        }
    }
  signals:
    void changed();

  private:
    QString m_symbol = "play";
    QColor m_tint = Qt::white;
};
