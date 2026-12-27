#pragma once

// A gap in a window's frame where its title stands. The game draws a menu's title ("Commands", "Config", "Network") across
// the top edge of its window, over a tab of the frame's own picture. With the frame drawn as a plain line ([client]
// window.border.solid) that tab is all but gone and the line ran through the title's letters: it stops short of them now
// and goes on after.
namespace vanacore::titlegap {

// Around the game's drawing of `window` (chat.cpp's window draw; null none): its title read, and the gap told to the
// graphics layer for the frame it's about to draw. A window drawn at a scale of its own keeps its line whole.
struct Drawing {
    explicit Drawing(const void* window);
    ~Drawing();
    Drawing(const Drawing&) = delete;
    Drawing& operator=(const Drawing&) = delete;

private:
    bool told_ = false;
};

} // namespace vanacore::titlegap
