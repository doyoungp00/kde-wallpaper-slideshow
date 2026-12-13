#pragma once

#include <QString>
#include <QStringView>

#include <optional>
#include <strings.h>

// The file types the library takes, and how each is shown. The indexer and the
// player both read this list, so a new format is added here only.
namespace MediaTypes
{
enum class Kind { Image, Animated, Video };

struct Type {
    const char *extension; // lowercase, without the dot
    Kind kind;
};

inline constexpr Type All[] = {
    {"png", Kind::Image},
    {"jpg", Kind::Image},
    {"jpeg", Kind::Image},
    {"gif", Kind::Animated}, // may hold one frame; Library probes it
    {"webp", Kind::Animated},
    {"mp4", Kind::Video},
    {"webm", Kind::Video},
};

// The kind of a file with extension ext, compared case-insensitively.
inline std::optional<Kind> kindOfExtension(const char *ext)
{
    for (const Type &type : All) {
        if (strcasecmp(ext, type.extension) == 0) {
            return type.kind;
        }
    }
    return std::nullopt;
}

inline std::optional<Kind> kindOfExtension(QStringView ext)
{
    for (const Type &type : All) {
        if (ext.compare(QLatin1StringView(type.extension), Qt::CaseInsensitive) == 0) {
            return type.kind;
        }
    }
    return std::nullopt;
}
}
