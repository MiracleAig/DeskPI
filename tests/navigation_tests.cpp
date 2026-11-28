#include "QuickTestHelpers.h"
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest>
class NavigationTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QQmlEngine engine;
    std::unique_ptr<QQuickWindow> window;
    std::unique_ptr<QObject> nav;
    void drag(QPoint from, QPoint to, bool touch = false) {
        static auto *device = QTest::createTouchDevice();
        if (touch)
            QTest::touchEvent(window.get(), device).press(0, from, window.get()).commit();
        else
            QTest::mousePress(window.get(), Qt::LeftButton, Qt::NoModifier, from);
        for (int i = 1; i <= 6; ++i) {
            QPoint p = from + (to - from) * i / 6;
            if (touch)
                QTest::touchEvent(window.get(), device).move(0, p, window.get()).commit();
            else
                QTest::mouseMove(window.get(), p);
            QTest::qWait(8);
        }
        if (touch)
            QTest::touchEvent(window.get(), device).release(0, to, window.get()).commit();
        else
            QTest::mouseRelease(window.get(), Qt::LeftButton, Qt::NoModifier, to);
    }
    QObject *page() {
        return quickChild(qobject_cast<QQuickItem *>(nav.get()),
                          "applet-" + nav->property("currentId").toString())
            ->property("item")
            .value<QObject *>();
    }
  private slots:
    void init() {
        const auto fixture =
            QStringLiteral(DESKPI_SOURCE_DIR "/tests/fixtures/NavigationApplet.qml");
        window = std::make_unique<QQuickWindow>();
        window->resize(800, 480);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window.get()));
        QVariantList entries;
        for (int i = 0; i < 3; ++i)
            entries << QVariantMap{
                {"id", QString::number(i)}, {"order", i}, {"source", QUrl::fromLocalFile(fixture)}};
        QQmlComponent component(
            &engine, QUrl::fromLocalFile(QStringLiteral(DESKPI_SOURCE_DIR "/AppletNavigator.qml")));
        nav.reset(component.createWithInitialProperties(
            {{"applets", entries}, {"transitionDuration", 80}}));
        QVERIFY2(nav != nullptr, qPrintable(component.errorString()));
        auto *item = qobject_cast<QQuickItem *>(nav.get());
        item->setParentItem(window->contentItem());
        item->setSize(QSizeF(800, 480));
        QTRY_VERIFY(page() != nullptr);
    }
    void cleanup() {
        nav.reset();
        window.reset();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }
    void circularBothDirections() {
        QHash<QString, QObject *> instances;
        for (int i = 0; i < 9; ++i) {
            auto id = nav->property("currentId").toString();
            if (instances.contains(id))
                QCOMPARE(instances[id], page());
            else
                instances[id] = page();
            drag({650, 90}, {260, 90});
            QTRY_VERIFY(!nav->property("busy").toBool());
            QCOMPARE(nav->property("currentIndex").toInt(), (i + 1) % 3);
        }
        for (int i = 0; i < 9; ++i) {
            drag({180, 90}, {570, 90}, i == 0);
            QTRY_VERIFY(!nav->property("busy").toBool());
            QCOMPARE(nav->property("currentIndex").toInt(), (2 - i % 3 + 3) % 3);
        }
        QCOMPARE(instances.size(), 3);
    }
    void twoAppletsWrap() {
        auto entries = nav->property("applets").toList();
        entries.removeLast();
        nav->setProperty("applets", entries);
        for (int i = 0; i < 6; ++i) {
            drag({170, 90}, {580, 90});
            QTRY_VERIFY(!nav->property("busy").toBool());
            QCOMPARE(nav->property("currentIndex").toInt(), (i + 1) % 2);
        }
    }
    void snapBackAndVertical() {
        drag({500, 90}, {440, 90});
        QTRY_VERIFY(!nav->property("busy").toBool());
        QCOMPARE(nav->property("currentIndex").toInt(), 0);
        QCOMPARE(nav->property("offset").toReal(), 0.);
        drag({500, 90}, {500, 260});
        QTest::qWait(100);
        QCOMPARE(nav->property("currentIndex").toInt(), 0);
    }
    void diagonalVerticalDoesNotNavigate() {
        drag({450, 70}, {630, 400});
        QTRY_VERIFY(!nav->property("busy").toBool());
        QCOMPARE(nav->property("currentIndex").toInt(), 0);
    }
    void controlsKeepGestures() {
        auto *current = page();
        auto *button = current->findChild<QQuickItem *>("button");
        QVERIFY(button);
        QTest::mouseClick(window.get(), Qt::LeftButton, Qt::NoModifier,
                          button->mapToScene(QPointF(60, 32)).toPoint());
        QCOMPARE(current->property("clicks").toInt(), 1);
        QCOMPARE(nav->property("currentIndex").toInt(), 0);
        auto *slider = current->findChild<QQuickItem *>("slider");
        QVERIFY(slider);
        drag({400, 355}, {530, 355});
        QCOMPARE(nav->property("currentIndex").toInt(), 0);
        QVERIFY(slider->property("value").toReal() > 60);
        slider->setProperty("value", 50);
        drag({400, 355}, {520, 355}, true);
        QCOMPARE(nav->property("currentIndex").toInt(), 0);
        QVERIFY(slider->property("value").toReal() > 60);
        drag({650, 90}, {260, 90}, true);
        QTRY_VERIFY(!nav->property("busy").toBool());
        QCOMPARE(nav->property("currentIndex").toInt(), 1);
    }
    void automaticRequestWaitsForSnapBack() {
        QTest::mousePress(window.get(), Qt::LeftButton, Qt::NoModifier, {650, 90});
        QTest::mouseMove(window.get(), {620, 90});
        QTest::qWait(10);
        QTest::mouseMove(window.get(), {590, 90});
        QTest::qWait(10);
        QVERIFY(nav->property("dragging").toBool());
        QMetaObject::invokeMethod(nav.get(), "showApplet", Q_ARG(QVariant, "2"),
                                  Q_ARG(QVariant, "automatic"));
        QTest::mouseRelease(window.get(), Qt::LeftButton, Qt::NoModifier, {590, 90});
        QTRY_COMPARE(nav->property("currentId").toString(), QString("2"));
        QTRY_VERIFY(!nav->property("busy").toBool());
    }
    void intentionalSwipeWinsOverAutomaticRequest() {
        QTest::mousePress(window.get(), Qt::LeftButton, Qt::NoModifier, {650, 90});
        QTest::mouseMove(window.get(), {500, 90});
        QTest::qWait(10);
        QTest::mouseMove(window.get(), {300, 90});
        QTest::qWait(10);
        QMetaObject::invokeMethod(nav.get(), "showApplet", Q_ARG(QVariant, "2"),
                                  Q_ARG(QVariant, "automatic"));
        QTest::mouseRelease(window.get(), Qt::LeftButton, Qt::NoModifier, {300, 90});
        QTRY_VERIFY(!nav->property("busy").toBool());
        QTest::qWait(100);
        QCOMPARE(nav->property("currentId").toString(), QString("1"));
    }
    void rapidAndLifecycle() {
        auto *old = page();
        QVERIFY(old->property("appletVisible").toBool());
        QVERIFY(QMetaObject::invokeMethod(nav.get(), "navigate", Q_ARG(QVariant, 1),
                                          Q_ARG(QVariant, "swipe")));
        for (int i = 0; i < 10; ++i)
            QMetaObject::invokeMethod(nav.get(), "navigate", Q_ARG(QVariant, 1),
                                      Q_ARG(QVariant, "swipe"));
        QTRY_VERIFY(!nav->property("busy").toBool());
        QCOMPARE(nav->property("currentIndex").toInt(), 1);
        QVERIFY(!old->property("appletVisible").toBool());
        QVERIFY(page()->property("appletVisible").toBool());
    }
};
QTEST_MAIN(NavigationTests)
#include "navigation_tests.moc"
