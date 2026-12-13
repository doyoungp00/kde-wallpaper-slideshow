#include "sessionwatcher.h"
#include "core/iogate.h"
#include "dbuscall.h"

#include <QDBusReply>

namespace
{
// Takes or releases a freedesktop Inhibit(application, reason) / UnInhibit(cookie) inhibition.
void inhibit(const QString &service, const QString &path, bool on, uint &cookie)
{
    if (on == (cookie != 0)) {
        return;
    }
    if (on) {
        const QDBusReply<uint> reply = callDBus(service, path, service, QStringLiteral("Inhibit"), {QStringLiteral("Wallpaper Slideshow"), QStringLiteral("Playing a slideshow")});
        if (reply.isValid()) {
            cookie = reply.value();
        } else {
            qWarning("Cannot inhibit %s: %s", qPrintable(service), qPrintable(reply.error().message()));
        }
    } else {
        const QDBusMessage reply = callDBus(service, path, service, QStringLiteral("UnInhibit"), {cookie});
        if (reply.type() == QDBusMessage::ErrorMessage) {
            qWarning("Cannot release the %s inhibition: %s", qPrintable(service), qPrintable(reply.errorMessage()));
        }
        cookie = 0;
    }
}
}

SessionWatcher::SessionWatcher(QObject *parent)
    : QObject(parent)
{
}

void SessionWatcher::start()
{
    QDBusConnection::sessionBus().connect(QStringLiteral("org.freedesktop.ScreenSaver"),
                                          QStringLiteral("/ScreenSaver"),
                                          QStringLiteral("org.freedesktop.ScreenSaver"),
                                          QStringLiteral("ActiveChanged"),
                                          this,
                                          SLOT(setLocked(bool)));
    QDBusConnection::systemBus().connect(QStringLiteral("org.freedesktop.login1"),
                                         QStringLiteral("/org/freedesktop/login1"),
                                         QStringLiteral("org.freedesktop.login1.Manager"),
                                         QStringLiteral("PrepareForSleep"),
                                         this,
                                         SLOT(prepareForSleep(bool)));
    takeSleepLock();
}

void SessionWatcher::setInhibited(bool sleep, bool screen)
{
    // Plasma's screensaver inhibition also keeps the screen from dimming and turning
    // off. The power management one only blocks idle sleep, not sleep the user asks for.
    inhibit(QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"), screen, m_screenInhibit);
    inhibit(QStringLiteral("org.freedesktop.PowerManagement.Inhibit"), QStringLiteral("/org/freedesktop/PowerManagement/Inhibit"), sleep, m_sleepInhibit);
}

void SessionWatcher::setLocked(bool locked)
{
    if (m_locked != locked) {
        m_locked = locked;
        Q_EMIT lockedChanged(locked);
    }
}

void SessionWatcher::takeSleepLock()
{
    const QDBusReply<QDBusUnixFileDescriptor> lock = callDBus(QStringLiteral("org.freedesktop.login1"),
                                                              QStringLiteral("/org/freedesktop/login1"),
                                                              QStringLiteral("org.freedesktop.login1.Manager"),
                                                              QStringLiteral("Inhibit"),
                                                              {QStringLiteral("sleep"),
                                                               QStringLiteral("Wallpaper Slideshow"),
                                                               QStringLiteral("Finishing reads from the library folders"),
                                                               QStringLiteral("delay")},
                                                              QDBusConnection::systemBus());
    if (lock.isValid()) {
        m_sleepLock = lock.value();
    } else {
        qWarning("Cannot take a sleep delay lock: %s", qPrintable(lock.error().message()));
    }
}

void SessionWatcher::prepareForSleep(bool start)
{
    if (start) {
        Q_EMIT sleepStarting();
        // logind waits at most InhibitDelayMaxSec, 5 s by default.
        if (!IoGate::instance().pause(std::chrono::milliseconds(4000))) {
            qWarning("A read from the library folders is still in flight; sleep may fail");
        }
        m_sleepLock = QDBusUnixFileDescriptor();
    } else {
        IoGate::instance().resume();
        Q_EMIT sleepEnded();
        takeSleepLock();
    }
}
