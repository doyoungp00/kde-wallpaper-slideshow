#pragma once

#include <QFile>
#include <QStandardPaths>

// Switches QStandardPaths to its test locations (~/.qttest) and deletes this app's
// config there, so every run starts from the defaults instead of what an earlier
// run saved. Must run before any settings object opens the config; a test class
// calls it from the initializer of its first member.
inline bool useFreshTestConfig()
{
    QStandardPaths::setTestModeEnabled(true);
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kde-wallpaper-slideshowrc"));
    return true;
}
