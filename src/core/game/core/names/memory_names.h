// memory_names.h -- the names of data/memory.json (docs/engine/33). Small headers by area: docs/project/17.
#pragma once

namespace toms::field {
inline constexpr const char g_pszKeepMinutes[] = "keepMinutes";
inline constexpr const char g_pszReleaseAtPercent[] = "releaseAtPercent";
inline constexpr const char g_pszAskAtPercent[] = "askAtPercent";
inline constexpr const char g_pszCalmAtPercent[] = "calmAtPercent";
inline constexpr const char g_pszReleaseAgainSeconds[] = "releaseAgainSeconds";
inline constexpr const char g_pszAskAgainMinutes[] = "askAgainMinutes";
}  // namespace toms::field
namespace toms::ui {
inline constexpr const char g_pszNoticeYes[] = "notice_yes";   // a news dialog's other button (sNotice::m_strYes)
}  // namespace toms::ui
