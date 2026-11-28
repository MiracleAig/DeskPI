#pragma once
#include "media/ArtworkBackdrop.h"
#include "media/PlaybackIcon.h"
#include "media/RoundedArtwork.h"
#include <qqml.h>
inline void registerDeskBuddyUi() {
    qmlRegisterType<ArtworkVisuals>("DeskBuddy.Media", 1, 0, "ArtworkVisuals");
    qmlRegisterType<ArtworkBackdrop>("DeskBuddy.Media", 1, 0, "ArtworkBackdrop");
    qmlRegisterType<RoundedArtwork>("DeskBuddy.Media", 1, 0, "RoundedArtwork");
    qmlRegisterType<PlaybackIcon>("DeskBuddy.Media", 1, 0, "PlaybackIcon");
}
