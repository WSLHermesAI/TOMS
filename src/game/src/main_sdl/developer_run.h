// developer_run.h -- is this run a developer's? (the owner, 2026-12-28, Q313; docs/gameplay/49 §6.1): started from Visual Studio, or the web page
// opened on this computer (localhost, 127.0.0.1). Then a story marked "developerOpen" (tower_run.json) can be played at once.
#pragma once

namespace toms::next {

bool f_IsDeveloperRun();   // asked once, then remembered

}  // namespace toms::next
