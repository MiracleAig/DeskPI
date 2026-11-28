#pragma once
#include "ArtworkVisuals.h"
#include <QPainter>
#include <QPainterPath>
#include <QQuickPaintedItem>
class RoundedArtwork : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(ArtworkVisuals *visuals READ visuals WRITE setVisuals NOTIFY changed)
    Q_PROPERTY(bool showArtwork READ showArtwork WRITE setShowArtwork NOTIFY changed)
  public:
    explicit RoundedArtwork(QQuickItem *parent = nullptr) : QQuickPaintedItem(parent) {
        setAntialiasing(true);
    }
    ArtworkVisuals *visuals() const { return m_visuals; }
    void setVisuals(ArtworkVisuals *v) {
        if (v == m_visuals)
            return;
        if (m_visuals)
            disconnect(m_visuals, nullptr, this, nullptr);
        m_visuals = v;
        if (v)
            connect(v, &ArtworkVisuals::imagesChanged, this, [this] { update(); });
        update();
        emit changed();
    }
    bool showArtwork() const { return m_show; }
    void setShowArtwork(bool show) {
        if (show == m_show)
            return;
        m_show = show;
        update();
        emit changed();
    }
    void paint(QPainter *p) override {
        p->setRenderHint(QPainter::Antialiasing);
        QPainterPath clip;
        clip.addRoundedRect(boundingRect(), 22, 22);
        p->setClipPath(clip);
        p->fillRect(boundingRect(), QColor("#2e3544"));
        const auto image = m_visuals && m_show ? m_visuals->images().cover : QImage();
        if (!image.isNull()) {
            p->setRenderHint(QPainter::SmoothPixmapTransform);
            auto size =
                image.size().scaled(boundingRect().size().toSize(), Qt::KeepAspectRatioByExpanding);
            p->drawImage(QRectF((width() - size.width()) / 2., (height() - size.height()) / 2.,
                                size.width(), size.height()),
                         image);
        } else {
            p->translate(width() / 2, height() / 2);
            auto scale = qMin(width(), height()) / 140;
            p->scale(scale, scale);
            QPen pen(QColor("#b5becb"), 5, Qt::SolidLine, Qt::RoundCap);
            p->setPen(pen);
            p->drawLine(QPointF(-10, 18), QPointF(-10, -27));
            p->drawLine(QPointF(-10, -27), QPointF(22, -34));
            p->drawLine(QPointF(22, -34), QPointF(22, 10));
            p->setPen(Qt::NoPen);
            p->setBrush(QColor("#b5becb"));
            p->drawEllipse(QRectF(-28, 10, 20, 13));
            p->drawEllipse(QRectF(4, 2, 20, 13));
        }
    }
  signals:
    void changed();

  private:
    ArtworkVisuals *m_visuals = nullptr;
    bool m_show = true;
};
