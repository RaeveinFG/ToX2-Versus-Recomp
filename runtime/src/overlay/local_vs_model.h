// Decision logic of the Local VS character select: what each player has picked, which row their cursor is on,
// and when both are ready. Pure, with no ImGui, pad or game state, so it can be tested on its own. The screen
// (local_vs_screen.h) draws it and the overlay applies the result to the game.

#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace tox2 {

// Character ids as the game's party list has them: 1 Jude .. 9 Ludger.
inline constexpr std::uint32_t kFirstCharacter = 1;
inline constexpr std::uint32_t kLastCharacter = 9;
inline constexpr std::uint32_t kLudger = 9;
// The levels the runtime knows the EXP for (pvpLevelExp in core/guest_dump.h).
inline constexpr std::array<std::uint32_t, 3> kLocalVsLevels = {30, 50, 100};
// Ludger keeps all three weapons in battle; two are picked to carry his artes, the third has none.
enum class LudgerWeapon : std::uint8_t { DualSwords, Hammer, Guns };
inline constexpr std::size_t kLudgerWeaponCount = 3;

const char* characterName(std::uint32_t character);
const char* ludgerWeaponName(LudgerWeapon weapon);

enum class SelectAction : std::uint8_t { Up, Down, Left, Right, Accept, Back };

// The rows of one player's half, top to bottom. Weapon (which of Ludger's weapons stays home) shows only for Ludger.
enum class SelectRow : std::uint8_t { Character, Level, Weapon, Ready };

struct PlayerPick {
    std::uint32_t character = kFirstCharacter;
    std::size_t level_index = 0;  // into kLocalVsLevels
    LudgerWeapon left_home = LudgerWeapon::Guns;
    SelectRow row = SelectRow::Character;
    bool ready = false;

    std::uint32_t level() const { return kLocalVsLevels[level_index]; }
    // The two weapons Ludger takes, in LudgerWeapon order.
    std::array<LudgerWeapon, 2> ludgerWeapons() const;
};

class LocalVsModel {
public:
    // P1 starts on Ludger and P2 on Jude, so the two never start on the same character.
    LocalVsModel();

    // Applies one action of `player` (0 or 1). Ignored once the select is confirmed or cancelled.
    void apply(int player, SelectAction action);

    const PlayerPick& pick(int player) const { return picks_[player == 0 ? 0 : 1]; }
    // Both players are ready: the picks are final.
    bool confirmed() const { return picks_[0].ready && picks_[1].ready; }
    // Takes both players' Ready back, for when the picks could not be applied.
    void unready() { picks_[0].ready = picks_[1].ready = false; }
    // A player backed out of the screen from the top row before being ready.
    bool cancelled() const { return cancelled_; }

private:
    bool rowShown(const PlayerPick& pick, SelectRow row) const;
    void moveRow(PlayerPick& pick, int step);
    void change(int player, int step);

    std::array<PlayerPick, 2> picks_{};
    bool cancelled_ = false;
};

// What one pad holds this frame, already reduced to the select's six inputs (d-pad or left stick, Cross, Circle).
struct SelectSample {
    bool up = false, down = false, left = false, right = false;
    bool accept = false, back = false;
};

// Turns successive samples of one pad into actions: a press acts once, and a held direction repeats after a delay.
// Everything counts as held at construction, so a button still down when the screen opens acts only after it was
// released and pressed again.
class SelectInput {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr std::chrono::milliseconds kRepeatDelay{400};
    static constexpr std::chrono::milliseconds kRepeatInterval{120};

    std::vector<SelectAction> update(const SelectSample& sample, Clock::time_point now);

private:
    struct Key {
        bool held = true;
        Clock::time_point next_repeat = Clock::time_point::max();
    };
    std::array<Key, 6> keys_{};  // in SelectAction order
};

// The level table's file name, looked up in the working directory like pvp-pad-sites.txt.
inline constexpr const char* kLocalVsLevelsFile = "localvs-levels.txt";

// Record words to write for one character at one level: (offset in the character record, value).
using LevelFields = std::vector<std::pair<std::uint32_t, std::uint32_t>>;

// The Local VS level table, read from localvs-levels.txt next to the game. The values are captured from real
// level-ups in the game, so they are kept out of the source. One line per character and level:
//   <character id> <level> <offset>=<value> ...   (offset and value in hex, '#' starts a comment)
class LevelTable {
public:
    // Malformed lines are skipped and counted in skipped().
    static LevelTable parse(std::string_view text);

    std::optional<LevelFields> find(std::uint32_t character, int level) const;
    std::size_t size() const { return entries_.size(); }
    int skipped() const { return skipped_; }

private:
    struct Entry {
        std::uint32_t character;
        int level;
        LevelFields fields;
    };
    std::vector<Entry> entries_;
    int skipped_ = 0;
};

}  // namespace tox2
