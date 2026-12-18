// Turns the title menu's Download Shop entry (relabelled "Versus") into the way into Versus: its "Quit game and connect
// to PlayStation Store?" prompt is skipped, and in Vanilla the pick also switches the game to Versus.
//
// The title menu is a script; it calls natives by index through the dispatcher fn_003f4110 (call site 0x003f4370,
// index * 4 in r20). Found with a native trace (2026-12-18):
//   #546 fn_0046afa0  opens the Yes/No window; script arguments: two guest text pointers and flags 0x1400
//   #549 fn_0046af14  after the window closes: 1 = closed
//   #548 fn_0046aaf4  the option picked: 0 = Yes, 1 = No
// For the store prompt, #546 is not run, and the next #549 / #548 answer "closed" and "Yes".

#include "core/versus_title.h"

#include <atomic>
#include <cstdint>
#include <string>

#include "core/game_mode.h"
#include "core/log.h"

namespace tox2 {
namespace {

constexpr std::uint32_t kOpenPrompt = 546;
constexpr std::uint32_t kPromptClosed = 549;
constexpr std::uint32_t kPromptChoice = 548;
constexpr std::uint32_t kChoiceYes = 0;
constexpr std::uint32_t kTextMax = 256;

// Set when the store prompt was skipped; the two result natives then answer for it. Guest thread only, but atomic
// because a save load on another thread may reset it.
std::atomic<int> g_answers_pending{0};

std::string guestText(const std::uint8_t* base, std::uint32_t addr) {
    std::string text;
    if (addr == 0) return text;
    for (std::uint32_t i = 0; i < kTextMax; ++i) {
        const auto c = static_cast<char>(base[addr + i]);
        if (c == '\0') break;
        text.push_back(c);
    }
    return text;
}

bool isStorePrompt(const std::string& text) { return text.find("PlayStation") != std::string::npos; }

}  // namespace

bool handleScriptNative(Tox2PpuContext* ctx, std::uint8_t* base, std::uint32_t index) {
    if (index == kOpenPrompt) {
        const std::uint32_t args = tox2Read32(base, static_cast<std::uint32_t>(ctx->gpr[3]) + 0xc);
        const std::string first = guestText(base, tox2Read32(base, args));
        const std::string second = guestText(base, tox2Read32(base, args + 4));
        if (!isStorePrompt(first) && !isStorePrompt(second)) {
            logInfo("VERSUS: prompt kept: \"{}\" / \"{}\"", first, second);
            return false;
        }
        // The entry reads "Versus" in both modes, so in Vanilla it switches the game to Versus (every Versus feature
        // checks the mode while running) and then opens the Versus menu as usual. Back to Vanilla takes a restart.
        if (!versusMode()) {
            setGameMode(GameMode::Versus);
            logInfo("VERSUS: title entry picked in Vanilla, switched to Versus");
        }
        logInfo("VERSUS: store prompt skipped, answering Yes");
        g_answers_pending.store(2);
        ctx->gpr[3] = 0;
        return true;
    }
    if ((index == kPromptClosed || index == kPromptChoice) && g_answers_pending.load() > 0) {
        g_answers_pending.fetch_sub(1);
        ctx->gpr[3] = index == kPromptClosed ? 1 : kChoiceYes;
        return true;
    }
    return false;
}

}  // namespace tox2
