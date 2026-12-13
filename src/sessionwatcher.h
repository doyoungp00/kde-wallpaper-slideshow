#pragma once

#include <QDBusUnixFileDescriptor>
#include <QObject>

// The session's screen lock and the system's sleep, and the inhibitions the app
// holds against them.
//
// A thread blocked reading a network share can't be frozen, which makes suspend
// and hibernate fail. So the watcher holds a logind delay lock: before sleep it
// emits sleepStarting, whose handlers stop playback and save, then waits for reads
// of the library folders to finish and pauses new ones, and only then lets logind
// go ahead.
class SessionWatcher : public QObject
{
    Q_OBJECT

public:
    explicit SessionWatcher(QObject *parent = nullptr);

    // Follows the lock and sleep signals and takes the sleep delay lock.
    void start();

    bool locked() const
    {
        return m_locked;
    }
    // Holds or releases the idle sleep inhibition and the screen-off/lock one.
    void setInhibited(bool sleep, bool screen);

Q_SIGNALS:
    void lockedChanged(bool locked);
    // Before sleep. Reads of the library folders are paused and sleep goes ahead
    // once the handlers return.
    void sleepStarting();
    // After resume, with reads allowed again.
    void sleepEnded();

private Q_SLOTS:
    void setLocked(bool locked);
    void prepareForSleep(bool start);

private:
    void takeSleepLock();

    bool m_locked = false;
    // logind delay lock: sleep waits until it is released.
    QDBusUnixFileDescriptor m_sleepLock;
    // Cookies of the idle sleep and screen-off/lock inhibitions; 0 when not held.
    uint m_sleepInhibit = 0;
    uint m_screenInhibit = 0;
};
