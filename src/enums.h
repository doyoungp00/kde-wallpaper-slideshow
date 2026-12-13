#pragma once

#include <QObject>
#include <QtQmlIntegration>

// Names for values QML compares: the choices of the profile's enum settings, and
// the kind of media an item is. kconfig_compiler's enums aren't visible to QML, so
// these mirror them; enums.cpp checks at compile time that the two match.
namespace Enums
{
Q_NAMESPACE
QML_ELEMENT
Q_CLASSINFO("RegisterEnumClassesUnscoped", "false")

enum class ScaleMode { Cover, Fit, Stretch };
Q_ENUM_NS(ScaleMode)

enum class PlaylistCorner { TopLeft, TopRight, BottomLeft, BottomRight };
Q_ENUM_NS(PlaylistCorner)

enum class PlaylistTheme { System, Light, Dark };
Q_ENUM_NS(PlaylistTheme)

enum class PlaylistDoubleClick { Nothing, ShowInFileManager, OpenWithDefaultApplication };
Q_ENUM_NS(PlaylistDoubleClick)

enum class PlaylistSearchScope { FullPath, FileNames, Subfolders };
Q_ENUM_NS(PlaylistSearchScope)

// What shows an item: None when there is no item.
enum class MediaKind { None, Image, Animated, Video };
Q_ENUM_NS(MediaKind)
}
