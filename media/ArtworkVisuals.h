#pragma once
#include "MediaReceiver.h"
#include <QThreadPool>

struct ProcessedArtwork {
    QImage cover, background;
    qreal shade = 0.4;
    qint64 processingUs = 0;
};
class ArtworkVisuals : public QObject {
    Q_OBJECT
    Q_PROPERTY(
        MediaReceiver *controller READ controller WRITE setController NOTIFY controllerChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int processingCount READ processingCount NOTIFY statisticsChanged)
  public:
    explicit ArtworkVisuals(QObject *parent = nullptr);
    ~ArtworkVisuals() override;
    MediaReceiver *controller() const { return m_controller; }
    void setController(MediaReceiver *controller);
    bool active() const { return m_active; }
    void setActive(bool active);
    int processingCount() const { return m_count; }
    const ProcessedArtwork &images() const { return m_images; }
    static ProcessedArtwork process(const QByteArray &jpeg);
    // Also used by fixture tests; latest-only queue, no unbounded historical cache.
    void request(const QString &key, const QByteArray &jpeg);
  signals:
    void imagesChanged();
    void controllerChanged();
    void activeChanged();
    void statisticsChanged();

  private:
    MediaReceiver *m_controller = nullptr;
    QThreadPool m_pool;
    ProcessedArtwork m_images;
    QByteArray m_pending;
    QString m_wanted, m_rendered;
    quint64 m_serial = 0;
    bool m_active = true, m_busy = false;
    int m_count = 0;
    void refresh();
    void launch();
};
