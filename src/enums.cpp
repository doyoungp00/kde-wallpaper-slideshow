#include "enums.h"
#include "profilesettings.h"

namespace
{
// Each mirror enum has the kcfg enum's choices, in the same order.
template<typename Mirror, typename Kcfg>
constexpr bool same(Mirror mirror, Kcfg kcfg)
{
    return int(mirror) == int(kcfg);
}

using P = ProfileSettings;
using namespace Enums;

static_assert(same(ScaleMode::Cover, P::EnumScaleMode::Cover) && same(ScaleMode::Fit, P::EnumScaleMode::Fit)
              && same(ScaleMode::Stretch, P::EnumScaleMode::Stretch) && P::EnumScaleMode::COUNT == 3);
static_assert(same(PlaylistCorner::TopLeft, P::EnumPlaylistCorner::TopLeft) && same(PlaylistCorner::TopRight, P::EnumPlaylistCorner::TopRight)
              && same(PlaylistCorner::BottomLeft, P::EnumPlaylistCorner::BottomLeft)
              && same(PlaylistCorner::BottomRight, P::EnumPlaylistCorner::BottomRight) && P::EnumPlaylistCorner::COUNT == 4);
static_assert(same(PlaylistTheme::System, P::EnumPlaylistTheme::System) && same(PlaylistTheme::Light, P::EnumPlaylistTheme::Light)
              && same(PlaylistTheme::Dark, P::EnumPlaylistTheme::Dark) && P::EnumPlaylistTheme::COUNT == 3);
static_assert(same(PlaylistDoubleClick::Nothing, P::EnumPlaylistDoubleClick::Nothing)
              && same(PlaylistDoubleClick::ShowInFileManager, P::EnumPlaylistDoubleClick::ShowInFileManager)
              && same(PlaylistDoubleClick::OpenWithDefaultApplication, P::EnumPlaylistDoubleClick::OpenWithDefaultApplication)
              && P::EnumPlaylistDoubleClick::COUNT == 3);
static_assert(same(PlaylistSearchScope::FullPath, P::EnumPlaylistSearchScope::FullPath)
              && same(PlaylistSearchScope::FileNames, P::EnumPlaylistSearchScope::FileNames)
              && same(PlaylistSearchScope::Subfolders, P::EnumPlaylistSearchScope::Subfolders) && P::EnumPlaylistSearchScope::COUNT == 3);
}
