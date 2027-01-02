// cloud_names.h -- the names of the saves in the player's Google Drive (docs/gameplay/59_CLOUD_SAVE.md): data/cloud.json, the save
// folder's cloud.json, the packed slot, and Google's own. Small headers by area: docs/project/17.
#pragma once

namespace toms::field {
inline constexpr const char g_pszSyncMinutes[]   = "syncMinutes";    // data/cloud.json
inline constexpr const char g_pszCloudClientId[] = "googleClientId";
inline constexpr const char g_pszCloudClientKey[] = "googleClientSecret";
inline constexpr const char g_pszCloudAuthUrl[]  = "authUrl";
inline constexpr const char g_pszCloudTokenUrl[] = "tokenUrl";
inline constexpr const char g_pszCloudRevokeUrl[] = "revokeUrl";
inline constexpr const char g_pszCloudDriveUrl[] = "driveUrl";
inline constexpr const char g_pszCloudLogin[]    = "login";          // save/cloud.json: the sealed key to the account
inline constexpr const char g_pszCloudSlots[]    = "slots";          // ...and each slot's print when both sides were last the same
inline constexpr const char g_pszCloudHeader[]   = "header";         // a packed slot
inline constexpr const char g_pszCloudParts[]    = "parts";
inline constexpr const char g_pszLonger[]        = "longer";         // the question's text: {longer}, {saved}
inline constexpr const char g_pszSaved[]         = "saved";
}  // namespace toms::field

namespace toms::cloud {
inline constexpr const char g_pszStateFile[] = "cloud.json";         // in the save folder
inline constexpr const char g_pszKeptFolder[] = "replaced";          // ...the save that was not chosen: replaced/slotN
inline constexpr const char g_pszFileStart[] = "slot";               // a slot's file in the Drive: slotN.json
inline constexpr const char g_pszFileEnd[]   = ".json";
}  // namespace toms::cloud

namespace toms::google {   // names Google gives (OAuth 2.0 for installed apps, Drive API v3)
inline constexpr const char g_pszScope[]       = "https://www.googleapis.com/auth/drive.appdata";
inline constexpr const char g_pszFolder[]      = "appDataFolder";
inline constexpr const char g_pszAccessToken[] = "access_token";
inline constexpr const char g_pszRefreshToken[] = "refresh_token";
inline constexpr const char g_pszExpiresIn[]   = "expires_in";
inline constexpr const char g_pszScopeField[]  = "scope";
inline constexpr const char g_pszError[]       = "error";
inline constexpr const char g_pszInvalidGrant[] = "invalid_grant";
inline constexpr const char g_pszCode[]        = "code";
inline constexpr const char g_pszState[]       = "state";
inline constexpr const char g_pszFiles[]       = "files";
inline constexpr const char g_pszNextPage[]    = "nextPageToken";
inline constexpr const char g_pszId[]          = "id";
inline constexpr const char g_pszName[]        = "name";
inline constexpr const char g_pszParents[]     = "parents";
inline constexpr const char g_pszProps[]       = "appProperties";
inline constexpr const char g_pszPropPrint[]   = "print";            // ours: the packed save's print, and its format
inline constexpr const char g_pszPropVersion[] = "saveVersion";
inline constexpr const char g_pszQuota[]       = "storageQuotaExceeded";
}  // namespace toms::google
