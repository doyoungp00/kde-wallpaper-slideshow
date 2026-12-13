#include "dbusinterface.h"
#include "app.h"
#include "playbackcontroller.h"

#include <QDBusConnection>

DBusInterface::DBusInterface(App *app)
    : QObject(app)
    , m_app(app)
{
    QDBusConnection::sessionBus().registerObject(QStringLiteral("/Slideshow"), this, QDBusConnection::ExportScriptableSlots);
}

void DBusInterface::next()
{
    m_app->withPrimary(&PlaybackController::next);
}

void DBusInterface::previous()
{
    m_app->withPrimary(&PlaybackController::previous);
}

void DBusInterface::first()
{
    m_app->withPrimary(&PlaybackController::first);
}

void DBusInterface::last()
{
    m_app->withPrimary(&PlaybackController::last);
}

void DBusInterface::togglePause()
{
    m_app->togglePause();
}

void DBusInterface::toggleHidden()
{
    m_app->toggleHidden();
}

void DBusInterface::jumpTo(int n)
{
    m_app->withPrimary([n](PlaybackController *c) {
        c->jumpTo(n - 1);
    });
}

void DBusInterface::showSettings()
{
    m_app->showSettings();
}

void DBusInterface::quit()
{
    m_app->quit();
}

void DBusInterface::setFullscreenActive(bool active)
{
    m_app->setFullscreenActive(active);
}
