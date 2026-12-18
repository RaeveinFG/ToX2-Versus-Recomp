// Self-checking tests for the Local VS character select logic (overlay/local_vs_model.h). No game, pad or ImGui.

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

#include "overlay/local_vs_model.h"

namespace {

int g_passed = 0;
int g_failed = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (cond) {                                                       \
            ++g_passed;                                                   \
        } else {                                                          \
            ++g_failed;                                                   \
            std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                 \
    } while (false)

using tox2::LevelTable;
using tox2::LocalVsModel;
using tox2::SelectAction;
using tox2::SelectRow;

void startsOnDifferentCharacters() {
    const LocalVsModel model;
    CHECK(model.pick(0).character == tox2::kLudger);
    CHECK(model.pick(1).character == 1);
    CHECK(!model.confirmed() && !model.cancelled());
}

void characterSkipsTheOtherPlayers() {
    LocalVsModel model;
    // P1 on Ludger (9) going right wraps to 1, which P2 has, so it lands on 2.
    model.apply(0, SelectAction::Right);
    CHECK(model.pick(0).character == 2);
    // P2 on 1 going left wraps to 9, now free.
    model.apply(1, SelectAction::Left);
    CHECK(model.pick(1).character == 9);
    // P2 on 9 going right wraps to 1, then skips 2 (P1's).
    model.apply(1, SelectAction::Right);
    CHECK(model.pick(1).character == 1);
    model.apply(1, SelectAction::Right);
    CHECK(model.pick(1).character == 3);
}

void weaponRowOnlyForLudger() {
    LocalVsModel model;
    // P1 is Ludger: Character, Level, Weapon, Ready.
    model.apply(0, SelectAction::Down);
    model.apply(0, SelectAction::Down);
    CHECK(model.pick(0).row == SelectRow::Weapon);
    // P2 is Jude: Level is followed by Ready.
    model.apply(1, SelectAction::Down);
    model.apply(1, SelectAction::Down);
    CHECK(model.pick(1).row == SelectRow::Ready);
    // The cursor stops at the bottom.
    model.apply(1, SelectAction::Down);
    CHECK(model.pick(1).row == SelectRow::Ready);
}

void ludgerLeavesOneWeaponHome() {
    LocalVsModel model;
    CHECK(model.pick(0).left_home == tox2::LudgerWeapon::Guns);
    auto taken = model.pick(0).ludgerWeapons();
    CHECK(taken[0] == tox2::LudgerWeapon::DualSwords && taken[1] == tox2::LudgerWeapon::Hammer);
    model.apply(0, SelectAction::Down);
    model.apply(0, SelectAction::Down);
    model.apply(0, SelectAction::Right);  // Guns -> wraps to DualSwords staying home
    CHECK(model.pick(0).left_home == tox2::LudgerWeapon::DualSwords);
    taken = model.pick(0).ludgerWeapons();
    CHECK(taken[0] == tox2::LudgerWeapon::Hammer && taken[1] == tox2::LudgerWeapon::Guns);
}

void levelCycles() {
    LocalVsModel model;
    model.apply(1, SelectAction::Down);
    CHECK(model.pick(1).level() == 30);
    model.apply(1, SelectAction::Right);
    CHECK(model.pick(1).level() == 50);
    model.apply(1, SelectAction::Left);
    model.apply(1, SelectAction::Left);
    CHECK(model.pick(1).level() == 100);
}

void bothReadyConfirms() {
    LocalVsModel model;
    // Accept moves down a row until Ready, where it readies.
    for (int i = 0; i < 4; ++i) model.apply(0, SelectAction::Accept);
    CHECK(model.pick(0).ready);
    CHECK(!model.confirmed());
    // A ready player ignores everything but Back.
    model.apply(0, SelectAction::Left);
    CHECK(model.pick(0).character == tox2::kLudger);
    model.apply(0, SelectAction::Back);
    CHECK(!model.pick(0).ready);
    for (int i = 0; i < 4; ++i) model.apply(0, SelectAction::Accept);
    for (int i = 0; i < 3; ++i) model.apply(1, SelectAction::Accept);
    CHECK(model.confirmed());
    // After confirming, actions change nothing until unready().
    model.apply(1, SelectAction::Back);
    CHECK(model.confirmed());
    model.unready();
    CHECK(!model.confirmed() && !model.pick(0).ready && !model.pick(1).ready);
}

void backFromTopRowCancels() {
    LocalVsModel model;
    model.apply(1, SelectAction::Down);
    model.apply(1, SelectAction::Back);  // back to the top row first
    CHECK(model.pick(1).row == SelectRow::Character && !model.cancelled());
    model.apply(1, SelectAction::Back);
    CHECK(model.cancelled());
}

void inputActsOncePerPressAndRepeats() {
    using Clock = tox2::SelectInput::Clock;
    tox2::SelectInput input;
    const Clock::time_point t0{};
    tox2::SelectSample held;
    held.right = true;
    held.accept = true;
    // Held when the screen opened: nothing until released.
    CHECK(input.update(held, t0).empty());
    CHECK(input.update({}, t0).empty());
    std::vector<SelectAction> actions = input.update(held, t0);
    CHECK(actions.size() == 2);
    // Accept never repeats; Right repeats after the delay, then at the interval.
    CHECK(input.update(held, t0 + std::chrono::milliseconds(100)).empty());
    actions = input.update(held, t0 + tox2::SelectInput::kRepeatDelay);
    CHECK(actions.size() == 1 && actions[0] == SelectAction::Right);
    CHECK(input.update(held, t0 + tox2::SelectInput::kRepeatDelay + std::chrono::milliseconds(10)).empty());
    actions = input.update(held, t0 + tox2::SelectInput::kRepeatDelay + tox2::SelectInput::kRepeatInterval);
    CHECK(actions.size() == 1);
}

void levelTableParses() {
    const LevelTable table = LevelTable::parse(
            "# comment line\n"
            "9 30 c=1e 24=6ee\r\n"
            "1 50 c=32  # trailing comment\n"
            "\n"
            "10 30 c=1e\n"      // character out of range
            "9 30 c=1e 25=1\n"  // offset not a multiple of 4
            "9 x c=1\n"         // level not a number
            "9 50 c=zz\n"       // value not hex
            "1 50 c=33\n");     // replaces the earlier Jude 50 line
    CHECK(table.size() == 3);
    CHECK(table.skipped() == 4);
    const auto ludger = table.find(9, 30);
    const bool ludger_ok = ludger && ludger->size() == 2 && (*ludger)[0].first == 0x0cu &&
                           (*ludger)[0].second == 0x1eu && (*ludger)[1].first == 0x24u && (*ludger)[1].second == 0x6eeu;
    CHECK(ludger_ok);
    const auto jude = table.find(1, 50);
    CHECK(jude && jude->size() == 1 && (*jude)[0].second == 0x33);
    CHECK(!table.find(9, 100));
    CHECK(LevelTable::parse("").size() == 0);
}

}  // namespace

int main() {
    startsOnDifferentCharacters();
    characterSkipsTheOtherPlayers();
    weaponRowOnlyForLudger();
    ludgerLeavesOneWeaponHome();
    levelCycles();
    bothReadyConfirms();
    backFromTopRowCancels();
    inputActsOncePerPressAndRepeats();
    levelTableParses();
    std::printf("local vs tests: %d passed, %d failed\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
