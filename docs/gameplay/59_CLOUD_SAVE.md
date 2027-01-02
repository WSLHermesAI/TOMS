中文：[zh_TW/59_CLOUD_SAVE.md](zh_TW/59_CLOUD_SAVE.md)

# 59. Saves in the cloud (2027-01-02)

**State: built on Windows. It stays invisible until the game's Google ID is in `assets/data/cloud.json` (§4).** It was tried against a
made-up Google on the same computer (§6), not yet with the real one. The web and Android versions are not made.

The owner asked for a login that lets a save be used on any device, with the save in the player's own cloud.

## 1. What was decided (the owner, 2027-01-02)

| Question | Answer |
|---|---|
| Q327 Where is the save kept? | Always on the device, and copied to the player's own Google Drive |
| Q328 Facebook? | No: it keeps no files for a player |
| Q329 Register the game with Google? | Yes (§4) |
| Q330 Both sides changed? | The player decides, with the time played of each in front of him |

Google Drive gives each app a hidden folder in the player's own Drive: no server of ours, no cost. The game asks only for that folder
(`drive.appdata`) and cannot see the player's other files.

## 2. What the player sees

1. Settings > **Cloud save**: the browser opens, he agrees, and comes back to the game. Pressed again, it signs out.
2. **A changed save goes up 5 minutes after the first change**, as it is by then. Changed at 9:03 and again at 9:04: sent once, at 9:08.
   The next change after that starts the next 5 minutes.
3. **A save by hand goes up at once.** So does what still waits when the game ends: the window closes, and the game takes at most 4
   seconds more. What is not sent by then goes at the next start.
4. On another device he signs in, and the saves are there.
5. **Both sides went on?** A dialog shows both: time played, floor, level, date. The one played longer is marked, and he picks. Esc on the
   title decides later; in the game it means this device's.
6. With no network the game says so in Settings and under Save / Load, and tries again after 5 minutes. Playing never waits.

Only the cloud went on: its save is taken without a question, unless he is playing that slot right now. Then he is asked.
**Nothing is lost by a choice:** the save that is replaced, or not chosen, is kept in `save/replaced/slot<n>/` (the last one of each slot).

## 3. How it works

- **One packed file for each slot** (`slot1.json`), sent with its print (an MD5 of what it holds) and its save version in one request, so
  the two are never of different saves. Only changed slots are sent.
- **Who goes where** (`f_CloudStep`): the game remembers each slot's print from when both sides were last the same. This device's differs
  from it: up. The cloud's: down. Both: ask.
- A slot deleted here does not come back by itself. A save of a newer game in the cloud is left alone. A damaged one replaces nothing.
- The network has a thread of its own; the game's thread reads and writes the slots, through `cSaveStore` as always.
- The sign-in is Google's for installed apps: PKCE, and an answer to `127.0.0.1` that must carry this sign-in's own state. The game never
  sees a password. The key to the account is sealed for this Windows user (DPAPI) in `save/cloud.json`; copied to another computer, it is
  worth nothing.

| Part | Where |
|---|---|
| The rules: 5 minutes, the ID, Google's addresses | `assets/data/cloud.json` |
| The whole of it, and its thread | `cCloudSave` (`src/core/game/cloud/cloud_save.h`) |
| The 5 minutes | `cCloudClock` (`cloud_clock.h`) |
| Google's sign-in and Drive | `cGoogleDrive` (`google_drive.h`) |
| The network, the browser, the sealing | `cCloudPlatform` (`cloud_platform_win.cpp`): another platform writes its own |
| The game's side: slots, the question | `core/game_cloud.cpp` |

## 4. What only the owner can do

In the [Google Cloud console](https://console.cloud.google.com/):

1. Make a project, and switch on the **Google Drive API** for it.
2. Fill in the consent screen: type External, the game's name, a contact address; add the scope `.../auth/drive.appdata`.
3. **Publish the app.** While it says "Testing", only listed testers can sign in, and Google signs them out after 7 days.
4. Make a client ID of the type **Desktop app**.
5. Put its ID into `"googleClientId"` and its "client secret" into `"googleClientSecret"` in `assets/data/cloud.json`. Google does not
   treat a desktop app's "client secret" as secret, since every copy of the game carries it. **Never put an account's password there.**

Each other platform needs a client ID of its own, later.

## 5. Later

| Platform | Sign-in | Note |
|---|---|---|
| Web | Google's web sign-in | its address must be registered with Google |
| Android | Google's own | |
| iPhone | the browser | Apple may also ask for "Sign in with Apple"; to be checked then |

## 6. Tests

- `unit.cloud_save_test`: a made-up Google in memory: the 5 minutes, a save by hand, the sign-in and a forged answer to it, a second
  device, both sides changed, no network, a full Drive, damaged and newer files, a key that ended.
- `unit.cloud_platform_test`: the real network, page and sealing of Windows, without leaving the computer.
- `unit.sha256_test`.
- By hand: `toms_game.exe --cloud=<rules.json>` starts the cloud saves with other rules, such as another address and a shorter wait, in a
  scripted run too. Without it no test and no scripted run ever touches the cloud.

## Sources

- https://developers.google.com/workspace/drive/api/guides/appdata
- https://developers.google.com/workspace/drive/api/guides/api-specific-auth
- https://developers.google.com/accounts/docs/OAuth2InstalledApp
