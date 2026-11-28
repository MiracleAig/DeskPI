#include "media/ArtworkVisuals.h"
#include "media/Grapheme.h"
#include "media/PlaybackIcon.h"
#include "media/Protocol.h"
#include "ui/TextSupport.h"
#include <QBuffer>
#include <QGlyphRun>
#include <QPainter>
#include <QTextLayout>
#include <QtTest>
class VisualTests : public QObject {
    Q_OBJECT
    QByteArray jpeg(QColor c) {
        QImage im(400, 400, QImage::Format_RGB32);
        im.fill(c);
        QByteArray b;
        QBuffer out(&b);
        out.open(QIODevice::WriteOnly);
        im.save(&out, "JPEG", 82);
        return b;
    }
  private slots:
    void initTestCase() { TextSupport::configure(); }
    void multilingual_data() {
        QTest::addColumn<QString>("text");
        QTest::newRow("latin") << QString::fromUtf8("Beyoncé — Jóga, déjà vu, Straße");
        QTest::newRow("japanese") << QString::fromUtf8("宇多田ヒカル — 桜流し カタカナ ひらがな");
        QTest::newRow("chinese") << QString::fromUtf8("音乐与夢想 — 简体中文 繁體中文");
        QTest::newRow("korean") << QString::fromUtf8("아이유 — 밤편지 한국어");
        QTest::newRow("cyrillic") << QString::fromUtf8("Музыка — Прекрасное далёко");
        QTest::newRow("arabic") << QString::fromUtf8("فيروز — نسم علينا الهوى");
        QTest::newRow("devanagari") << QString::fromUtf8("संगीत — नमस्ते दुनिया");
        QTest::newRow("mixed") << QString::fromUtf8("東京 Beyoncé العربية हिन्दी 한국어 2026");
    }
    void multilingual() {
        QFETCH(QString, text);
        QFont font = QGuiApplication::font();
        font.setPixelSize(28);
        QTextLayout layout(text, font);
        layout.beginLayout();
        auto line = layout.createLine();
        line.setLineWidth(740);
        layout.endLayout();
        int glyphs = 0;
        for (const auto &run : layout.glyphRuns()) {
            for (auto index : run.glyphIndexes()) {
                QVERIFY2(index != 0, qPrintable("Missing glyph in " + text + " using " +
                                                run.rawFont().familyName()));
                ++glyphs;
            }
        }
        QVERIFY(glyphs > 0);
        auto wire = MediaProtocol::encode({{"version", 1}, {"type", "text"}, {"title", text}});
        QCOMPARE(MediaProtocol::parse(QString::fromUtf8(wire)).value("title").toString(), text);
        const auto folder = qEnvironmentVariable("DESKBUDDY_FONT_CAPTURE");
        if (!folder.isEmpty()) {
            QDir().mkpath(folder);
            QImage image(800, 100, QImage::Format_RGB32);
            image.fill(QColor("#182435"));
            QPainter p(&image);
            p.setPen(Qt::white);
            layout.draw(&p, QPointF(24, 25));
            p.end();
            QVERIFY(
                image.save(folder + "/" + QString::fromLatin1(QTest::currentDataTag()) + ".png"));
        }
    }
    void graphemes() {
        QCOMPARE(MediaText::bounded(QString(1023, 'a') + QString::fromUtf8("😀")),
                 QString(1023, 'a'));
        QCOMPARE(MediaText::bounded(QString(1023, 'a') + QString::fromUtf8("é")),
                 QString(1023, 'a'));
        auto base = QString(1020, 'a');
        QCOMPARE(MediaText::bounded(base + QString::fromUtf8("👨‍👩‍👧‍👦")), base);
        QVERIFY(!MediaText::bounded(QString(1023, 'a') + QString::fromUtf8("क्षि"))
                     .contains(QChar::ReplacementCharacter));
    }
    void boundedPrefixesRemainGraphemes() {
        const auto text =
            QString::fromUtf8(
                "桜é😀👨‍👩‍👧‍👦क्षि🇯🇵العربية")
                .repeated(60);
        QTextBoundaryFinder full(QTextBoundaryFinder::Grapheme, text);
        for (int limit = 0; limit < 1024; limit += 7) {
            auto prefix = MediaText::bounded(text, limit);
            QVERIFY(prefix.size() <= limit);
            QVERIFY(text.startsWith(prefix));
            full.setPosition(prefix.size());
            QVERIFY(full.isAtBoundary());
        }
    }
    void vectors() {
        QSet<QByteArray> hashes;
        for (auto symbol : {"previous", "play", "pause", "next"}) {
            PlaybackIcon icon;
            icon.setSize(QSizeF(32, 32));
            icon.setSymbol(symbol);
            QImage im(32, 32, QImage::Format_ARGB32_Premultiplied);
            im.fill(Qt::transparent);
            QPainter p(&im);
            icon.paint(&p);
            p.end();
            int filled = 0;
            for (int y = 0; y < 32; ++y)
                for (int x = 0; x < 32; ++x)
                    if (qAlpha(im.pixel(x, y)) > 128)
                        ++filled;
            QVERIFY(filled > 100);
            hashes.insert(QCryptographicHash::hash(
                QByteArray(reinterpret_cast<const char *>(im.constBits()), im.sizeInBytes()),
                QCryptographicHash::Sha256));
        }
        QCOMPARE(hashes.size(), 4);
    }
    void blur() {
        QImage art(400, 400, QImage::Format_RGB32);
        for (int y = 0; y < 400; ++y)
            for (int x = 0; x < 400; ++x)
                art.setPixelColor(x, y, x < 200 ? QColor("#ec6868") : QColor("#3864cb"));
        QByteArray data;
        QBuffer out(&data);
        out.open(QIODevice::WriteOnly);
        art.save(&out, "JPEG", 82);
        auto result = ArtworkVisuals::process(data);
        QCOMPARE(result.background.size(), QSize(160, 96));
        QCOMPARE(result.cover.size(), QSize(400, 400));
        auto left = result.background.pixelColor(60, 48),
             right = result.background.pixelColor(100, 48);
        QVERIFY(left.red() > right.red());
        auto center = result.background.pixelColor(80, 48);
        QVERIFY(center.red() > 60 && center.blue() > 60);
        QVERIFY(ArtworkVisuals::process(jpeg(Qt::white)).shade >= .56);
        QVERIFY(ArtworkVisuals::process(jpeg(Qt::black)).shade <= .32);
        QImage thin(400, 1, QImage::Format_RGB32);
        thin.fill(Qt::white);
        QByteArray thinData;
        QBuffer thinOut(&thinData);
        thinOut.open(QIODevice::WriteOnly);
        thin.save(&thinOut, "JPEG");
        QCOMPARE(ArtworkVisuals::process(thinData).background.size(), QSize(160, 96));
        QVERIFY(ArtworkVisuals::process("corrupt").background.isNull());
        qInfo() << "400px decode + 160x96 Gaussian-equivalent blur us" << result.processingUs;
    }
    void latestOnlyAndCache() {
        ArtworkVisuals visuals;
        auto red = jpeg(Qt::red), blue = jpeg(Qt::blue);
        QSignalSpy changed(&visuals, &ArtworkVisuals::imagesChanged);
        visuals.request("red", red);
        QTRY_COMPARE(visuals.processingCount(), 1);
        QVERIFY(!visuals.images().background.isNull());
        for (int i = 0; i < 30; ++i)
            visuals.request("red", red);
        QTest::qWait(20);
        QCOMPARE(visuals.processingCount(), 1);
        visuals.setActive(false);
        visuals.request("blue", blue);
        QTest::qWait(20);
        QCOMPARE(visuals.processingCount(), 1);
        visuals.setActive(true);
        QTRY_COMPARE(visuals.processingCount(), 2);
        QVERIFY(visuals.images().cover.pixelColor(20, 20).blue() > 240);
        int before = visuals.processingCount();
        for (int i = 0; i < 50; ++i)
            visuals.request(QString::number(i), i == 49 ? red : blue);
        QTRY_VERIFY(visuals.processingCount() > before);
        QTRY_VERIFY(visuals.images().cover.pixelColor(20, 20).red() > 240);
        QVERIFY(visuals.processingCount() <= before + 2);
        visuals.request("obsolete", blue);
        visuals.request({}, {});
        QTest::qWait(30);
        QVERIFY(visuals.images().background.isNull());
    }
};
QTEST_MAIN(VisualTests)
#include "visual_tests.moc"
