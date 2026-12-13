#include "core/iogate.h"
#include "sessionwatcher.h"

#include <QSignalSpy>
#include <QTest>

// Drives the watcher's D-Bus slots directly; start() isn't called, so the session
// and system buses aren't followed.
class TestSessionWatcher : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void lockReportsOnlyChanges()
    {
        SessionWatcher watcher;
        QSignalSpy spy(&watcher, &SessionWatcher::lockedChanged);
        QVERIFY(QMetaObject::invokeMethod(&watcher, "setLocked", Q_ARG(bool, true)));
        QVERIFY(QMetaObject::invokeMethod(&watcher, "setLocked", Q_ARG(bool, true)));
        QCOMPARE(spy.count(), 1);
        QVERIFY(watcher.locked());
        QVERIFY(QMetaObject::invokeMethod(&watcher, "setLocked", Q_ARG(bool, false)));
        QCOMPARE(spy.count(), 2);
        QCOMPARE(spy.last().at(0).toBool(), false);
    }

    // The app stops playback and saves while reads still run; they pause only after.
    void readsPauseAfterTheSleepHandlers()
    {
        SessionWatcher watcher;
        bool pausedDuringHandler = true;
        connect(&watcher, &SessionWatcher::sleepStarting, this, [&] {
            pausedDuringHandler = IoGate::instance().paused();
        });
        bool pausedAfterResume = true;
        connect(&watcher, &SessionWatcher::sleepEnded, this, [&] {
            pausedAfterResume = IoGate::instance().paused();
        });

        QVERIFY(QMetaObject::invokeMethod(&watcher, "prepareForSleep", Q_ARG(bool, true)));
        QVERIFY(!pausedDuringHandler);
        QVERIFY(IoGate::instance().paused());

        QVERIFY(QMetaObject::invokeMethod(&watcher, "prepareForSleep", Q_ARG(bool, false)));
        QVERIFY(!pausedAfterResume);
        QVERIFY(!IoGate::instance().paused());
    }
};

QTEST_GUILESS_MAIN(TestSessionWatcher)
#include "tst_sessionwatcher.moc"
