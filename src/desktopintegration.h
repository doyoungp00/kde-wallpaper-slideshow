#pragma once

class QObject;
class QString;
class QUrl;

// Hand-offs to the rest of the desktop: the default applications, the file
// manager and session autostart.
namespace DesktopIntegration
{
// Opens url in the user's default application for its type. Unlike
// QDesktopServices, which goes through the desktop portal in recent Qt, this
// skips the portal's application chooser and follows mimeapps.list directly.
void openWithDefaultApplication(const QUrl &url);
// Opens the file manager with path selected, or its folder when that fails. The
// reply is handled while context exists.
void revealFile(const QString &path, QObject *context);
// Adds this program to the session's autostart, or removes it.
void writeAutostart(bool enabled);
// arg as one argument of a desktop entry's Exec key, quoted and escaped as the
// Desktop Entry Specification requires.
QString execArgument(const QString &arg);
}
