#include "overlay/local_vs_model.h"

namespace tox2 {

const char* characterName(std::uint32_t character) {
    static constexpr std::array<const char*, 10> kNames = {"?",     "Jude", "Milla", "Alvin", "Elize",
                                                           "Rowen", "Leia", "Gaius", "Muzet", "Ludger"};
    return character < kNames.size() ? kNames[character] : "?";
}

const char* ludgerWeaponName(LudgerWeapon weapon) {
    switch (weapon) {
        case LudgerWeapon::DualSwords: return "Dual Swords";
        case LudgerWeapon::Hammer: return "Hammer";
        case LudgerWeapon::Guns: return "Guns";
    }
    return "?";
}

std::array<LudgerWeapon, 2> PlayerPick::ludgerWeapons() const {
    std::array<LudgerWeapon, 2> taken{};
    std::size_t count = 0;
    for (std::size_t i = 0; i < kLudgerWeaponCount && count < taken.size(); ++i) {
        const auto weapon = static_cast<LudgerWeapon>(i);
        if (weapon != left_home) taken[count++] = weapon;
    }
    return taken;
}

LocalVsModel::LocalVsModel() {
    picks_[0].character = kLudger;
    picks_[1].character = kFirstCharacter;
}

bool LocalVsModel::rowShown(const PlayerPick& pick, SelectRow row) const {
    return row != SelectRow::Weapon || pick.character == kLudger;
}

void LocalVsModel::moveRow(PlayerPick& pick, int step) {
    int row = static_cast<int>(pick.row);
    constexpr int kLast = static_cast<int>(SelectRow::Ready);
    do {
        row += step;
        if (row < 0 || row > kLast) return;  // the cursor stops at the ends
    } while (!rowShown(pick, static_cast<SelectRow>(row)));
    pick.row = static_cast<SelectRow>(row);
}

void LocalVsModel::change(int player, int step) {
    PlayerPick& pick = picks_[player];
    switch (pick.row) {
        case SelectRow::Character: {
            // The party holds each character once, so the other player's character is skipped.
            const std::uint32_t taken = picks_[1 - player].character;
            constexpr auto kCount = static_cast<int>(kLastCharacter - kFirstCharacter + 1);
            int index = static_cast<int>(pick.character - kFirstCharacter);
            do {
                index = (index + step + kCount) % kCount;
            } while (static_cast<std::uint32_t>(index) + kFirstCharacter == taken);
            pick.character = static_cast<std::uint32_t>(index) + kFirstCharacter;
            break;
        }
        case SelectRow::Level: {
            const auto count = static_cast<int>(kLocalVsLevels.size());
            pick.level_index = static_cast<std::size_t>((static_cast<int>(pick.level_index) + step + count) % count);
            break;
        }
        case SelectRow::Weapon: {
            const auto count = static_cast<int>(kLudgerWeaponCount);
            pick.left_home = static_cast<LudgerWeapon>((static_cast<int>(pick.left_home) + step + count) % count);
            break;
        }
        case SelectRow::Ready: break;
    }
}

void LocalVsModel::apply(int player, SelectAction action) {
    if (confirmed() || cancelled_) return;
    player = player == 0 ? 0 : 1;
    PlayerPick& pick = picks_[player];
    if (pick.ready) {
        // A ready player can only take it back.
        if (action == SelectAction::Back) pick.ready = false;
        return;
    }
    switch (action) {
        case SelectAction::Up: moveRow(pick, -1); break;
        case SelectAction::Down: moveRow(pick, 1); break;
        case SelectAction::Left: change(player, -1); break;
        case SelectAction::Right: change(player, 1); break;
        case SelectAction::Accept:
            if (pick.row == SelectRow::Ready) {
                pick.ready = true;
            } else {
                moveRow(pick, 1);
            }
            break;
        case SelectAction::Back:
            if (pick.row == SelectRow::Character) {
                cancelled_ = true;
            } else {
                pick.row = SelectRow::Character;
            }
            break;
    }
    // Leaving Ludger hides the weapon row; a cursor still on it moves down to Ready.
    if (!rowShown(pick, pick.row)) pick.row = SelectRow::Ready;
}

std::vector<SelectAction> SelectInput::update(const SelectSample& sample, Clock::time_point now) {
    const std::array<bool, 6> pressed = {sample.up, sample.down, sample.left, sample.right, sample.accept, sample.back};
    std::vector<SelectAction> actions;
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        Key& key = keys_[i];
        const auto action = static_cast<SelectAction>(i);
        const bool repeats = action != SelectAction::Accept && action != SelectAction::Back;
        if (!pressed[i]) {
            key.held = false;
            key.next_repeat = Clock::time_point::max();
            continue;
        }
        if (!key.held) {
            key.held = true;
            key.next_repeat = repeats ? now + kRepeatDelay : Clock::time_point::max();
            actions.push_back(action);
        } else if (now >= key.next_repeat) {
            key.next_repeat = now + kRepeatInterval;
            actions.push_back(action);
        }
    }
    return actions;
}

}  // namespace tox2
