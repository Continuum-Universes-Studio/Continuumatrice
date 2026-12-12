#ifndef ART_VISIBILITY_H
#define ART_VISIBILITY_H

#include <QString>
#include <QStringView>

// A local display preference. It is never sent as part of match state or a replay.
enum class ArtVisibility
{
    Streamer,
    Canonical,
    Mature
};

inline QString artVisibilityKey(ArtVisibility visibility)
{
    switch (visibility) {
        case ArtVisibility::Mature:
            return QStringLiteral("mature");
        case ArtVisibility::Canonical:
            return QStringLiteral("canonical");
        case ArtVisibility::Streamer:
            return QStringLiteral("streamer");
    }
    return QStringLiteral("streamer");
}

inline ArtVisibility artVisibilityFromKey(QStringView key)
{
    if (key == QStringLiteral("mature")) {
        return ArtVisibility::Mature;
    }
    if (key == QStringLiteral("canonical")) {
        return ArtVisibility::Canonical;
    }
    return ArtVisibility::Streamer;
}

#endif // ART_VISIBILITY_H
