// ui_model.h -- the UI's data model, "game": every UiState type registered with RmlUi under the names the .rml files use.
// A type is registered before the one that holds it, so cGameUi calls them in this order (f_RegisterTypes).
#pragma once

namespace Rml { class DataModelConstructor; }

namespace toms::next {

void f_RegisterCommonTypes(Rml::DataModelConstructor& l_oC);   // rows, banners, the title
void f_RegisterBattleTypes(Rml::DataModelConstructor& l_oC);   // the HUD, the battle, its mini games
void f_RegisterMenuTypes(Rml::DataModelConstructor& l_oC);     // dialogue, the player menu
void f_RegisterScreenTypes(Rml::DataModelConstructor& l_oC);   // saves, the store, stairs, stages, the main screen, the ending, the overlay

}  // namespace toms::next
