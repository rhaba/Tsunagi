#pragma once

#include <cstdint>

// When a character has logged out, and when the next one is in ([addons] reload.login, addon_relog.h): not a zone change,
// which keeps its addons. The game's state comes in as arguments, so test\relog_test.cpp can play it out.
namespace vanacore::relog {

// How long (ms) a character must be gone, not between zones, for a logout the server never announced (a lost connection)
constexpr std::uint64_t kGoneFor = 3000;
// How long after an announced logout a character who never went counts as still in play
constexpr std::uint64_t kNeverLeft = 30000;

struct Now {
    std::uint64_t at;   // ms, any start
    std::uint32_t id;   // the character in the world, 0 none
    bool zoning;        // between zones: gone, but coming back
    bool logout_packet; // the server's logout (0x00B, type 1) came since the last step
};

enum class Step { None, Left, Entered };

class Watch {
public:
    // Once a frame. Left: the character logged out (as the packet comes, it's still there and addons can save as it).
    // Entered: a character is in after that. The first character of a game start is neither: boot.txt's own start has it.
    Step step(const Now& now)
    {
        if (!out_)
            return in_play(now);
        if (now.id == 0) {
            seen_gone_ = true;
            return Step::None;
        }
        if (!seen_gone_ && now.id == id_ && now.at - since_ < kNeverLeft)
            return Step::None; // the one who logged out, not gone yet
        out_ = false;
        id_ = now.id;
        gone_since_ = 0;
        return Step::Entered;
    }

private:
    Step in_play(const Now& now)
    {
        if (id_ == 0) { // nobody yet
            id_ = now.id;
            return Step::None;
        }
        if (now.logout_packet || (now.id != 0 && now.id != id_)) // (another character, the last one's end never seen)
            return leave(now);
        if (now.id != 0 || now.zoning) {
            gone_since_ = 0;
            return Step::None;
        }
        if (gone_since_ == 0)
            gone_since_ = now.at;
        return now.at - gone_since_ >= kGoneFor ? leave(now) : Step::None;
    }

    Step leave(const Now& now)
    {
        out_ = true;
        seen_gone_ = now.id == 0;
        since_ = now.at;
        return Step::Left;
    }

    std::uint32_t id_ = 0;
    bool out_ = false, seen_gone_ = false;
    std::uint64_t since_ = 0, gone_since_ = 0;
};

} // namespace vanacore::relog
