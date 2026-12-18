#include "overlay/local_vs_screen.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <format>
#include <string>
#include <vector>

#include "imgui.h"

namespace tox2 {
namespace {

constexpr float kBaseFontSize = 13.0f;  // the overlay's font size before DPI scaling
constexpr float kPanelWidth = 760.0f;   // in base units

constexpr ImU32 rgba(int r, int g, int b, float a = 1.0f) {
    return IM_COL32(r, g, b, static_cast<int>(a * 255.0f + 0.5f));
}

// The start screen's colors, so both screens look like one menu.
constexpr ImU32 kGold = rgba(0xf0, 0xb4, 0x29);
constexpr ImU32 kBannerGold = rgba(0xff, 0xd9, 0x4d);
constexpr ImU32 kText = rgba(0xd8, 0xd2, 0xea);
constexpr ImU32 kMuted = rgba(0xb9, 0xa8, 0xd9);
constexpr ImU32 kWarning = rgba(0xff, 0xb3, 0x47);
constexpr std::array<ImU32, 2> kPlayerColor = {rgba(0x4d, 0xb8, 0xfa), rgba(0xf5, 0x5c, 0x9e)};

void boldText(ImDrawList* draw, float size, ImVec2 at, ImU32 color, const char* text) {
    draw->AddText(ImGui::GetFont(), size, at, color, text);
    draw->AddText(ImGui::GetFont(), size, ImVec2(at.x + 1.0f, at.y), color, text);
}

ImVec2 textSize(float size, const char* text) { return ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text); }

float centredLine(ImDrawList* draw, float size, float left, float right, float y, ImU32 color, const char* text,
                  bool bold) {
    const ImVec2 extent = textSize(size, text);
    const ImVec2 at(left + (right - left - extent.x) * 0.5f, y);
    if (bold) {
        boldText(draw, size, at, color, text);
    } else {
        draw->AddText(ImGui::GetFont(), size, at, color, text);
    }
    return y + extent.y;
}

// One player's half: the rows, the cursor and the Ready state. Returns the half's height.
float drawHalf(ImDrawList* draw, const PlayerPick& pick, int player, ImVec2 from, float width, float unit) {
    const float font = ImGui::GetFontSize();
    const float row_height = font * 1.9f;
    const ImU32 color = kPlayerColor[player];
    struct Row {
        SelectRow row;
        const char* label;
        std::string value;
    };
    std::vector<Row> rows;
    rows.push_back({SelectRow::Character, "Character", characterName(pick.character)});
    rows.push_back({SelectRow::Level, "Level", std::format("{}", pick.level())});
    if (pick.character == kLudger) {
        const auto taken = pick.ludgerWeapons();
        rows.push_back({SelectRow::Weapon, "Artes on",
                        std::format("{} + {}", ludgerWeaponName(taken[0]), ludgerWeaponName(taken[1]))});
    }
    rows.push_back(
            {SelectRow::Ready, pick.ready ? "READY" : "Ready", pick.ready ? "waiting for the other player" : ""});

    const float header = font * 1.6f + 10.0f * unit;
    const float height = header + row_height * static_cast<float>(rows.size()) + 12.0f * unit;
    const ImVec2 to(from.x + width, from.y + height);
    const float rounding = 8.0f * unit;
    draw->AddRectFilled(from, to, rgba(0xff, 0xff, 0xff, 0.03f), rounding);
    draw->AddRect(from, to, pick.ready ? kGold : color, rounding, 0, (pick.ready ? 2.5f : 1.5f) * unit);

    const float pad = 12.0f * unit;
    boldText(draw, font * 1.4f, ImVec2(from.x + pad, from.y + 8.0f * unit), color, player == 0 ? "P1" : "P2");
    float y = from.y + header;
    for (const Row& row : rows) {
        const bool lit = !pick.ready && pick.row == row.row;
        const ImVec2 row_from(from.x + 6.0f * unit, y);
        const ImVec2 row_to(to.x - 6.0f * unit, y + row_height - 4.0f * unit);
        if (lit) {
            draw->AddRectFilled(row_from, row_to, rgba(0xff, 0xff, 0xff, 0.07f), 5.0f * unit);
            draw->AddRect(row_from, row_to, kGold, 5.0f * unit, 0, 1.5f * unit);
        }
        const float text_y = y + (row_height - 4.0f * unit - font) * 0.5f;
        const bool is_ready_row = row.row == SelectRow::Ready;
        const ImU32 label_color = is_ready_row && pick.ready ? kGold : (lit ? IM_COL32_WHITE : kMuted);
        boldText(draw, font, ImVec2(from.x + pad, text_y), label_color, row.label);
        if (!row.value.empty()) {
            // Arrows show that left and right change the value.
            const std::string shown = !is_ready_row && lit ? "<  " + row.value + "  >" : row.value;
            const ImVec2 extent = textSize(font, shown.c_str());
            draw->AddText(ImGui::GetFont(), font, ImVec2(to.x - pad - extent.x, text_y), lit ? IM_COL32_WHITE : kText,
                          shown.c_str());
        }
        y += row_height;
    }
    return height;
}

}  // namespace

void drawLocalVsScreen(const LocalVsModel& model, const std::string& status, std::string_view enter,
                       std::string_view back) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float font = ImGui::GetFontSize();
    const float unit = font / kBaseFontSize;
    const float pad = 16.0f * unit;
    const float width = std::min(kPanelWidth * unit, viewport->Size.x - 2.0f * pad);

    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.05f, 0.024f, 0.125f, 0.88f));
    ImGui::Begin("##localvs", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoInputs);
    ImDrawList* draw = ImGui::GetWindowDrawList();

    // The panel's height depends on whether a half shows Ludger's weapon row, so it is measured from the rows.
    const float row_height = font * 1.9f;
    auto rowsOf = [](const PlayerPick& pick) { return pick.character == kLudger ? 4.0f : 3.0f; };
    const float half_height = font * 1.6f + 10.0f * unit +
                              row_height * std::max(rowsOf(model.pick(0)), rowsOf(model.pick(1))) + 12.0f * unit;
    const float banner_size = font * 1.35f;
    const float small_size = font * 0.9f;
    const float height = pad + banner_size + 4.0f * unit + font + 14.0f * unit + half_height + 14.0f * unit +
                         small_size * 3.0f + 10.0f * unit + pad;
    const ImVec2 from(viewport->Pos.x + (viewport->Size.x - width) * 0.5f,
                      viewport->Pos.y + std::max(pad, (viewport->Size.y - height) * 0.5f));
    const ImVec2 to(from.x + width, from.y + height);
    const float rounding = 10.0f * unit;
    const ImU32 top = rgba(0x25, 0x12, 0x44);
    const ImU32 bottom = rgba(0x13, 0x08, 0x26);
    draw->AddRectFilled(from, to, bottom, rounding);
    draw->AddRectFilledMultiColor(ImVec2(from.x, from.y + rounding), ImVec2(to.x, to.y - rounding), top, top, bottom,
                                  bottom);
    draw->AddRectFilled(from, ImVec2(to.x, from.y + rounding * 2.0f), top, rounding, ImDrawFlags_RoundCornersTop);
    draw->AddRect(from, to, kGold, rounding, 0, 2.0f * unit);

    const float left = from.x + pad;
    const float right = to.x - pad;
    float y = from.y + pad;
    y = centredLine(draw, banner_size, left, right, y, kBannerGold, "L O C A L   V S", true);
    y += 4.0f * unit;
    y = centredLine(draw, font, left, right, y, IM_COL32_WHITE, "Pick your fighter. Best of 5.", false);
    y += 14.0f * unit;

    const float gap = 14.0f * unit;
    const float half_width = (right - left - gap) * 0.5f;
    drawHalf(draw, model.pick(0), 0, ImVec2(left, y), half_width, unit);
    drawHalf(draw, model.pick(1), 1, ImVec2(left + half_width + gap, y), half_width, unit);
    y += half_height + 14.0f * unit;

    if (!status.empty()) {
        y = centredLine(draw, small_size, left, right, y, kWarning, status.c_str(), true);
    } else if (model.pick(0).character == kLudger || model.pick(1).character == kLudger) {
        // Ludger keeps all three weapons in battle; the pick only decides which two carry his artes.
        y = centredLine(draw, small_size, left, right, y, kWarning,
                        "Ludger keeps all 3 weapons, but the one you leave out has no artes.", true);
    } else {
        y = centredLine(draw, small_size, left, right, y, kMuted,
                        "Gear and artes: set them in the game's own menus afterwards (All Gear is on).", false);
    }
    y += 2.0f * unit;
    y = centredLine(draw, small_size, left, right, y, kMuted,
                    "Each player uses their own controller. Up/down: row \xc2\xb7 left/right: change", false);
    // The pad names are lower case ("circle"); the screen writes them like the game's own help line.
    const auto capitalised = [](std::string_view name) {
        std::string text(name);
        if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
        return text;
    };
    const std::string buttons =
            std::format("{}: next / ready \xc2\xb7 {}: back, or leave from the top row \xc2\xb7 F6 closes",
                        capitalised(enter), capitalised(back));
    centredLine(draw, small_size, left, right, y, kMuted, buttons.c_str(), false);

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

}  // namespace tox2
