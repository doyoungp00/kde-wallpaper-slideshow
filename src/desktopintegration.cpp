#include "desktopintegration.h"

#include <KIO/OpenUrlJob>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace DesktopIntegration
{
QString execArgument(const QString &arg)
{
    static const QString reserved = QStringLiteral(" \t\n\"'\\><~|&;$*?#()`");
    QString quoted = arg;
    if (std::any_of(arg.cbegin(), arg.cend(), [](QChar c) {
            return reserved.contains(c);
        })) {
        quoted.clear();
        for (const QChar c : arg) {
            if (c == QLatin1Char('"') || c == QLatin1Char('`') || c == QLatin1Char('$') || c == QLatin1Char('\\')) {
                quoted += QLatin1Char('\\');
            }
            quoted += c;
        }
        quoted = QLatin1Char('"') + quoted + QLatin1Char('"');
    }
    quoted.replace(QLatin1Char('%'), QStringLiteral("%%"));
    // The key's value is itself a string value, which escapes backslashes once more.
    quoted.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    quoted.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    quoted.replace(QLatin1Char('\t'), QStringLiteral("\\t"));
    return quoted;
}

void openWithDefaultApplication(const QUrl &url)
{
    auto *job = new KIO::OpenUrlJob(url);
    QObject::connect(job, &KJob::result, job, [url](KJob *job) {
        if (job->error()) {
            qWarning("Cannot open %s: %s", qPrintable(url.toDisplayString()), qPrintable(job->errorString()));
        }
    });
    job->start();
}

void revealFile(const QString &path, QObject *context)
{
    const QUrl url = QUrl::fromLocalFile(path);
    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.FileManager1"),
                                                          QStringLiteral("/org/freedesktop/FileManager1"),
                                                          QStringLiteral("org.freedesktop.FileManager1"),
                                                          QStringLiteral("ShowItems"));
    message << QStringList{url.toString()} << QString();
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [url](QDBusPendingCallWatcher *call) {
        if (call->isError()) {
            qWarning("Cannot reveal %s: %s", qPrintable(url.toLocalFile()), qPrintable(call->error().message()));
            openWithDefaultApplication(url.adjusted(QUrl::RemoveFilename));
        }
        call->deleteLater();
    });
}

void writeAutostart(bool enabled)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/autostart");
    const QString path = dir + QLatin1Char('/') + QGuiApplication::desktopFileName() + QStringLiteral(".desktop");
    if (!enabled) {
        QFile::remove(path);
        return;
    }
    QDir().mkpath(dir);
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QStringLiteral("[Desktop Entry]\n"
                                  "Type=Application\n"
                                  "Name=Wallpaper Slideshow\n"
                                  "Exec=%1\n"
                                  "Icon=preferences-desktop-wallpaper\n"
                                  "X-KDE-autostart-phase=2\n")
                       .arg(execArgument(QCoreApplication::applicationFilePath()))
                       .toUtf8());
    }
}
}
