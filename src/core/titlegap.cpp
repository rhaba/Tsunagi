#include "titlegap.hpp"

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "../gfx/vanacore_gfx.h"
#include "buttons.hpp"
#include "chatfont.hpp"
#include "hudwin.hpp"

namespace vanacore::titlegap {
namespace {

// A window's pieces and rect (hudwin.cpp's, buttonfit.cpp's): a title is a button piece with no bars on the window's top
// edge (its shape at +4, its place at +2Ah), or letters at the top of the frame piece's picture (at +8, placed at the
// window's own corner). A shape's quads as labeltext.cpp's: the letters' sheets, their size and place on them, their corners.
constexpr std::ptrdiff_t kWinPieces = 0x14, kWinRect = 0x3A, kNodeItem = 0x10, kNodeOut = 0x14;
constexpr std::ptrdiff_t kPieceShape = 4, kPiecePicture = 8, kPiecePlace = 0x2A, kPieceTall = 0x30, kPieceShown = 0x3C;
constexpr std::ptrdiff_t kShapeQuads = 4, kShapeCount = 0x14;
constexpr std::ptrdiff_t kQuadPlace = 0x0C, kQuadBlend = 0x2E, kQuadName = 0x32, kQuadX = 0xC0, kQuadY = 0xC8;
constexpr char kLetterSheet[] = "font    font    ", kCaptionSheet[] = "menu    menu2fon";
constexpr short kFramePiece = 0, kButtonPiece = 1;
constexpr int kTakenAway = 2; // a shadow copy's blending
constexpr int kPiecesMost = 256, kQuadsMost = 128, kLettersMost = 48;
constexpr int kTitleNear = 4, kTitleTall = 16; // a title this near the window's top, no taller than this
constexpr int kSpace = 3;                      // a gap this wide between two letters is a space (labeltext.cpp's)
constexpr float kRoom = 2.0f;                  // the line stops this short of the letters on each side

struct Letter {
    int left, right;
    char c; // 0: not a letter known
};
struct Title {
    Letter letters[kLettersMost];
    int count;
};

template <typename T> T at(const void* base, std::ptrdiff_t offset)
{
    T value;
    std::memcpy(&value, static_cast<const char*>(base) + offset, sizeof value);
    return value;
}

// `quad`'s letter, its shape placed at x, y, if it's one across the window's top edge
void take(const char* quad, int x, int y, int top, Title& title)
{
    const bool caption = std::memcmp(quad + kQuadName, kCaptionSheet, 16) == 0;
    if ((!caption && std::memcmp(quad + kQuadName, kLetterSheet, 16) != 0) || at<std::uint8_t>(quad, kQuadBlend) == kTakenAway)
        return;
    short xs[4], ys[4];
    std::memcpy(xs, quad + kQuadX, sizeof xs);
    std::memcpy(ys, quad + kQuadY, sizeof ys);
    if (y + *std::min_element(ys, ys + 4) > top || y + *std::max_element(ys, ys + 4) < top || title.count == kLettersMost)
        return;
    Letter& l = title.letters[title.count++];
    l.left = x + *std::min_element(xs, xs + 4), l.right = x + *std::max_element(xs, xs + 4);
    const int u = at<std::uint16_t>(quad, kQuadPlace), v = at<std::uint16_t>(quad, kQuadPlace + 2);
    int base = 0;
    if (!(caption ? chatfont::caption_letter(u, v, l.c, base) : chatfont::label_letter(u, v, l.c, base)))
        l.c = 0;
}

void take_shape(const char* shape, int x, int y, int top, Title& title)
{
    if (shape == nullptr)
        return;
    const int quads = std::min(at<int>(shape, kShapeCount), kQuadsMost);
    const char* node = at<const char*>(shape, kShapeQuads);
    for (int i = 0; i < quads && node != nullptr; ++i, node = at<const char*>(node, 0))
        if (const char* quad = at<const char*>(node, kNodeItem); quad != nullptr)
            take(quad, x, y, top, title);
}

// The title of `window` across its top edge
void read(const char* window, const short (&rect)[4], Title& title)
{
    const char* node = at<const char*>(window, kWinPieces);
    for (int i = 0; node != nullptr && i < kPiecesMost; ++i, node = at<const char*>(node, 0)) {
        const char* piece = at<const char*>(node, kNodeItem);
        if (piece == nullptr || at<std::uint8_t>(node, kNodeOut) != 0)
            continue;
        const short kind = at<short>(piece, 0);
        if (kind == kFramePiece) {
            take_shape(at<const char*>(piece, kPiecePicture), rect[0], rect[1], rect[1], title);
        } else if (kind == kButtonPiece && at<char>(piece, kPieceShown) != 0) {
            const char* shape = at<const char*>(piece, kPieceShape);
            const int x = at<short>(piece, kPiecePlace), y = at<short>(piece, kPiecePlace + 2);
            if (shape != nullptr && std::abs(y - rect[1]) <= kTitleNear && at<short>(piece, kPieceTall) <= kTitleTall &&
                !buttons::has_bars(shape))
                take_shape(shape, x, y, rect[1], title);
        }
    }
}

// Where the title's letters end as they're drawn: with True Font each word from the game's place for it at the font's own
// widths, narrower than the game's
float drawn_end(const Title& title)
{
    char word[kLettersMost + 1];
    float end = 0.0f;
    for (int i = 0; i < title.count;) {
        int n = 0;
        bool known = chatfont::area_on(VANA_FONT_TITLES);
        const int first = i;
        do {
            known = known && title.letters[i].c != 0;
            word[n++] = title.letters[i++].c;
        } while (i < title.count && title.letters[i].left - title.letters[i - 1].right < kSpace);
        word[n] = '\0';
        end = std::max(end, known ? static_cast<float>(title.letters[first].left) + chatfont::text_width(VANA_FONT_TITLES, word)
                                  : static_cast<float>(title.letters[i - 1].right));
    }
    return end;
}

bool find_gap(const void* window, float (&gap)[3])
{
    static Title title;
    title.count = 0;
    short rect[4] = {};
    __try {
        std::memcpy(rect, static_cast<const char*>(window) + kWinRect, sizeof rect);
        if (rect[2] > rect[0] && rect[3] > rect[1])
            read(static_cast<const char*>(window), rect, title);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    if (title.count == 0)
        return false;
    std::sort(title.letters, title.letters + title.count, [](const Letter& a, const Letter& b) { return a.left < b.left; });
    gap[0] = static_cast<float>(title.letters[0].left) - kRoom, gap[1] = drawn_end(title) + kRoom;
    gap[2] = static_cast<float>(rect[1]);
    return gap[1] > gap[0];
}

} // namespace

Drawing::Drawing(const void* window)
{
    double scale = 1.0, x = 0.0, y = 0.0;
    float gap[3];
    if (window == nullptr || hudwin::scaled(window, scale, x, y) || !find_gap(window, gap))
        return;
    vanacore_gfx_set_title_gap(gap[0], gap[1], gap[2]);
    told_ = true;
}

Drawing::~Drawing()
{
    if (told_)
        vanacore_gfx_set_title_gap(0.0f, 0.0f, 0.0f);
}

} // namespace vanacore::titlegap
