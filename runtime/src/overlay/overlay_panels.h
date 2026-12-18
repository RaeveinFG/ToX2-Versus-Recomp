#pragma once

#include <optional>
#include <string>

#include "overlay/local_vs_model.h"
#include "overlay/overlay_model.h"

namespace tox2 {

// Draws the overlay's single "tox2" window with its four sections (stats, settings, capture, RSX
// unimplemented). Must be called between ImGui::NewFrame and ImGui::Render, on the thread that owns
// `state`. User actions go through the provider callbacks in `sources` (a missing provider disables the
// control) and `state.dump_requested`; the cached values in `state` are refreshed by OverlayState::refresh.
void drawOverlayWindow(OverlayState& state, const OverlaySources& sources);
// The PvP window (F2).
void drawPvpWindow();
// The Vanilla game's F2 window: All Items, All Gear and the party pickers.
void drawTrainerWindow();
// The PvP HUD (F5): FPS, the 1v1 state, both players' HP and the rules switched on, in a window that takes no input.
void drawPvpHud(const OverlayState& state);
// F3: starts the 1v1 match as the PvP window's button does (in battle only), or ends a running one.
void togglePvpMatch();
// Local VS: whether a battle is running, and starting the 1v1 match the way F3 does (no effect outside battle).
bool pvpInBattle();
void startPvpMatch();
// Local VS: empties party positions 3 and 4 for the coming battle, so only the two players fight, keeping the list
// as it was; restoreLocalVsParty puts it back after the battle. False when the list could not be read or written.
bool trimLocalVsParty();
void restoreLocalVsParty();
// Local VS: puts P1's character in party position 1 and P2's in position 2 (trading places with whoever held
// them), raises both to the picked level and gives All Gear. Returns the reason when it could not, or nothing.
// Keeps the Local VS rules in force after the pick: empties L1 artes added to Balanced Ludger. Cheap when no
// rule is on; call it regularly (the overlay does every few frames).
void enforceLocalVsLocks();
// The weapons for the Local VS weapon row, read from localvs-weapons.txt next to the game; empty (no row) without it.
WeaponCatalog loadLocalVsWeapons();
std::optional<std::string> applyLocalVsPicks(const LocalVsModel& model);
// True once after a 1v1 started, so the overlay can open the HUD with it.
bool takePvpHudWanted();

}  // namespace tox2
