#pragma once
#include "ArtworkVisuals.h"
#include <QPainter>
#include <QQuickPaintedItem>
#include <QVariantAnimation>
class ArtworkBackdrop : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(ArtworkVisuals *visuals READ visuals WRITE setVisuals NOTIFY changed)
    Q_PROPERTY(bool animations READ animations WRITE setAnimations NOTIFY changed)
    Q_PROPERTY(bool artworkEnabled READ artworkEnabled WRITE setArtworkEnabled NOTIFY changed)
  public:
    explicit ArtworkBackdrop(QQuickItem *parent = nullptr) : QQuickPaintedItem(parent) {
        setOpaquePainting(true);
        m_fade.setDuration(320);
        m_fade.setStartValue(0.);
        m_fade.setEndValue(1.);
        connect(&m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            m_blend = v.toReal();
            update();
        });
        connect(&m_fade, &QVariantAnimation::finished, this, [this] {
            m_previous = {};
            update();
        });
        const auto visibility = [this] {
            if (!isVisible() || !isEnabled()) {
                m_fade.stop();
                m_previous = {};
                m_blend = 1;
            }
            update();
        };
        connect(this, &QQuickItem::visibleChanged, this, visibility);
        connect(this, &QQuickItem::enabledChanged, this, visibility);
    }
    ArtworkVisuals *visuals() const { return m_visuals; }
    void setVisuals(ArtworkVisuals *v) {
        if (v == m_visuals)
            return;
        if (m_visuals)
            disconnect(m_visuals, nullptr, this, nullptr);
        m_visuals = v;
        if (v)
            connect(v, &ArtworkVisuals::imagesChanged, this, &ArtworkBackdrop::refresh);
        refresh();
        emit changed();
    }
    bool animations() const { return m_animations; }
    void setAnimations(bool value) {
        m_animations = value;
        if (!value) {
            m_fade.stop();
            m_previous = {};
            m_blend = 1;
            update();
        }
        emit changed();
    }
    bool artworkEnabled() const { return m_enabled; }
    void setArtworkEnabled(bool value) {
        if (value == m_enabled)
            return;
        m_enabled = value;
        update();
        emit changed();
    }
    void paint(QPainter *p) override {
        p->fillRect(boundingRect(), QColor("#17202d"));
        if (!m_enabled)
            return;
        p->setRenderHint(QPainter::SmoothPixmapTransform);
        auto draw = [&](const QImage &im, qreal opacity) {
            if (im.isNull())
                return;
            const auto s =
                im.size().scaled(boundingRect().size().toSize(), Qt::KeepAspectRatioByExpanding);
            p->setOpacity(opacity);
            p->drawImage(QRectF((width() - s.width()) / 2, (height() - s.height()) / 2, s.width(),
                                s.height()),
                         im);
        };
        draw(m_previous, m_current.isNull() ? 1 - m_blend : 1);
        draw(m_current, m_blend);
        p->setOpacity(1);
        p->fillRect(boundingRect(), QColor(0, 0, 0,
                                           int(255 * (m_fade.state() == QAbstractAnimation::Running
                                                          ? qMax(m_previousShade, m_shade)
                                                          : m_shade))));
    }
  signals:
    void changed();

  private:
    ArtworkVisuals *m_visuals = nullptr;
    QImage m_current, m_previous;
    QVariantAnimation m_fade;
    qreal m_blend = 1, m_shade = .4, m_previousShade = .4;
    bool m_animations = true, m_enabled = true;
    void refresh() {
        m_fade.stop();
        m_previousShade = m_shade;
        m_previous = m_current;
        m_current = m_visuals ? m_visuals->images().background : QImage();
        m_shade = m_visuals ? m_visuals->images().shade : .4;
        if (m_animations && isVisible() && isEnabled() &&
            (!m_previous.isNull() || !m_current.isNull())) {
            m_blend = 0;
            m_fade.start();
        } else {
            m_previous = {};
            m_blend = 1;
            update();
        }
    }
};
