#pragma once

#include <string>
#include <string_view>

#include "imgui.h"
#include "overlay/local_vs_model.h"

namespace tox2 {

// Large fonts for the screen; either may be null, then ImGui's default font is used.
struct LocalVsFonts {
    ImFont* regular = nullptr;
    ImFont* bold = nullptr;
};

// The Local VS character select, full screen: P1's half on the left, P2's on the right, each driven by its own
// pad. `status` is a line under the halves (an error from applying the picks), empty for none. `enter` and `back`
// name the buttons that confirm and go back. Sized for the screen height (laid out at 1080p and scaled). Between
// ImGui::NewFrame and ImGui::Render.
void drawLocalVsScreen(const LocalVsModel& model, const std::string& status, std::string_view enter,
                       std::string_view back, const LocalVsFonts& fonts);

}  // namespace tox2
