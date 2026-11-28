#include "ArtworkVisuals.h"
#include <QBuffer>
#include <QElapsedTimer>
#include <QImageReader>
#include <QPainter>
#include <QRunnable>
#include <array>
#include <cmath>
namespace {
// Separable sliding-window box filter, clamped edges. Three passes approximate
// a Gaussian without a full-size kernel or a per-frame shader/blur render pass.
void boxPass(const QImage &src, QImage &dst, int radius, bool horizontal) {
    const int length = horizontal ? src.width() : src.height();
    const int lines = horizontal ? src.height() : src.width();
    const int divisor = 2 * radius + 1;
    for (int line = 0; line < lines; ++line) {
        auto pixel = [&](int pos) {
            int x = horizontal ? qBound(0, pos, length - 1) : line;
            int y = horizontal ? line : qBound(0, pos, length - 1);
            return reinterpret_cast<const QRgb *>(src.constScanLine(y))[x];
        };
        int r = 0, g = 0, b = 0;
        for (int p = -radius; p <= radius; ++p) {
            QRgb c = pixel(p);
            r += qRed(c);
            g += qGreen(c);
            b += qBlue(c);
        }
        for (int p = 0; p < length; ++p) {
            int x = horizontal ? p : line, y = horizontal ? line : p;
            reinterpret_cast<QRgb *>(dst.scanLine(y))[x] =
                qRgb(r / divisor, g / divisor, b / divisor);
            const auto remove = pixel(p - radius), add = pixel(p + radius + 1);
            r += qRed(add) - qRed(remove);
            g += qGreen(add) - qGreen(remove);
            b += qBlue(add) - qBlue(remove);
        }
    }
}
qreal shadeFor(const QImage &image) {
    static const auto linear = [] {
        std::array<float, 256> lut{};
        for (int i = 0; i < 256; ++i) {
            float v = i / 255.f;
            lut[i] = v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f);
        }
        return lut;
    }();
    for (qreal shade = .28; shade <= .681; shade += .04) {
        float maxL = 0;
        const qreal scale = 1 - shade;
        for (int y = 0; y < image.height(); y += 2) {
            const auto *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); x += 2) {
                auto c = row[x];
                maxL = qMax(maxL, .2126f * linear[int(qRed(c) * scale)] +
                                      .7152f * linear[int(qGreen(c) * scale)] +
                                      .0722f * linear[int(qBlue(c) * scale)]);
            }
        }
        if (maxL <= .14f)
            return shade;
    }
    return .68;
}
} // namespace
ProcessedArtwork ArtworkVisuals::process(const QByteArray &jpeg) {
    QElapsedTimer time;
    time.start();
    ProcessedArtwork out;
    if (jpeg.isEmpty() || jpeg.size() > 160 * 1024)
        return out;
    QBuffer buffer;
    buffer.setData(jpeg);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer, "jpeg");
    const auto size = reader.size();
    if (size.width() < 1 || size.height() < 1 || size.width() > 400 || size.height() > 400)
        return out;
    out.cover = reader.read();
    if (out.cover.isNull())
        return out;
    // Crop in source coordinates first: extreme panoramas must not allocate a
    // huge enlarged temporary just to discard its edges afterwards.
    qreal cropWidth = out.cover.width(), cropHeight = cropWidth * 96. / 160.;
    if (cropHeight > out.cover.height()) {
        cropHeight = out.cover.height();
        cropWidth = cropHeight * 160. / 96.;
    }
    QImage image(160, 96, QImage::Format_RGB32);
    image.fill(Qt::black);
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(QRectF(0, 0, 160, 96), out.cover,
                          QRectF((out.cover.width() - cropWidth) / 2.,
                                 (out.cover.height() - cropHeight) / 2., cropWidth, cropHeight));
    }
    QImage scratch(image.size(), QImage::Format_RGB32);
    for (int pass = 0; pass < 3; ++pass) {
        boxPass(image, scratch, 10, true);
        boxPass(scratch, image, 10, false);
    }
    out.background = image;
    out.shade = shadeFor(image);
    out.processingUs = time.nsecsElapsed() / 1000;
    return out;
}
ArtworkVisuals::ArtworkVisuals(QObject *parent) : QObject(parent) {
    m_pool.setMaxThreadCount(1);
    m_pool.setExpiryTimeout(5000);
}
ArtworkVisuals::~ArtworkVisuals() { m_pool.waitForDone(); }
void ArtworkVisuals::setController(MediaReceiver *c) {
    if (c == m_controller)
        return;
    if (m_controller)
        disconnect(m_controller, nullptr, this, nullptr);
    m_controller = c;
    if (c)
        connect(c, &MediaReceiver::changed, this, &ArtworkVisuals::refresh);
    refresh();
    emit controllerChanged();
}
void ArtworkVisuals::setActive(bool active) {
    if (active == m_active)
        return;
    m_active = active;
    emit activeChanged();
    if (active)
        launch();
}
void ArtworkVisuals::refresh() {
    if (!m_controller) {
        request({}, {});
        return;
    }
    const auto uri = m_controller->artwork();
    // A new track can announce its hash before the JPEG arrives. Keep the old
    // texture until the replacement is decoded, instead of flashing a blank frame.
    const auto expected = m_controller->current().value("artwork_id").toString();
    if (uri.isEmpty() && !expected.isEmpty()) {
        if (expected != m_wanted) {
            m_wanted = expected;
            m_pending.clear();
            ++m_serial;
        }
        return;
    }
    request(uri.section('/', -1), m_controller->artworkBytes());
}
void ArtworkVisuals::request(const QString &key, const QByteArray &jpeg) {
    if (key == m_wanted && (jpeg.isEmpty() || !m_pending.isEmpty()))
        return;
    m_wanted = key;
    m_pending = jpeg;
    ++m_serial;
    if (key.isEmpty()) {
        m_rendered.clear();
        m_images = {};
        emit imagesChanged();
        return;
    }
    launch();
}
void ArtworkVisuals::launch() {
    if (!m_active || m_busy || m_wanted.isEmpty() || m_pending.isEmpty() || m_wanted == m_rendered)
        return;
    m_busy = true;
    const auto key = m_wanted;
    const auto serial = m_serial;
    const auto bytes = m_pending;
    m_pool.start(QRunnable::create([this, key, serial, bytes] {
        auto images = process(bytes);
        QMetaObject::invokeMethod(
            this,
            [this, key, serial, images = std::move(images)]() mutable {
                m_busy = false;
                ++m_count;
                if (serial == m_serial && key == m_wanted) {
                    m_rendered = key;
                    m_images = std::move(images);
                    emit imagesChanged();
                }
                emit statisticsChanged();
                launch();
            },
            Qt::QueuedConnection);
    }));
}
