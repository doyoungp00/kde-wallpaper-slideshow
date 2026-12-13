#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QVariantList>

// Calls a D-Bus method and waits for the reply. Unlike QDBusInterface, it doesn't
// first introspect the remote object, which is another blocking round trip.
inline QDBusMessage callDBus(const QString &service,
                             const QString &path,
                             const QString &interface,
                             const QString &method,
                             const QVariantList &args = {},
                             const QDBusConnection &bus = QDBusConnection::sessionBus())
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(args);
    return bus.call(message);
}
