// The race's HUD at the wide picture's sides (RT64's Aspect Ratio Expand): what the game draws at the left of its 4:3
// frame is placed from the window's left, what it draws at the right from its right, and what it draws in the middle
// (the countdown, the finish) stays there. The sides are those of the picture RecompFrontend's HUD Placement gives the
// HUD (16:9 by default); at 4:3, or with Aspect Ratio Original, RT64 places everything as the game does. One player's
// race is placed so, and two players' one above the other, whose views span the window as one player's does
// (src/game/widescreen.cpp): each view's pieces at the left go to the left side and those at the right to the right.
// The other split screens' HUDs belong to their views, which stay as the game has them.
//
// As Mario Golf: Recompiled does for its course, the commands the game adds to the frame's display list for the HUD
// are put back with RT64's alignments between them. us.toml hooks render_draw_race on both sides of its HUD (the
// minimap, then event_draw_hud for each view): eb_hud_begin notes where the list stands (gdl, in $fp there), and
// eb_hud_end reads what was added since. The HUD is texture rectangles, fill rectangles and the temperature gauge's
// needle (a model in an orthographic projection), so the commands are followed as the RSP would (the matrices, the
// viewport, the vertices, the display lists they call) to know where on the screen each draws, and they are split into
// pieces: a rectangle joins the piece before it when it lies within a few pixels of it, so a number stays with its
// label and the minimap with its riders' dots, and each model is a piece of its own; then pieces of rectangles that
// lie near each other are placed as one, since a line of text is drawn out of order. Pieces join only those drawn under
// the same scissor, which the game sets before each part of its HUD: render_draw_race before event_draw_hud (once the
// minimap is drawn), and event_draw_hud before its pause menus, whose lines are centred on the view. A line of text is
// drawn in one font_render, under one scissor. Hill Climb's minimap reaches past the screen's first third, so the pause
// menu's lines came within a few pixels of it, and so did each of 3, 2 and 1 in its two frames between 118 and 128
// pixels wide (at 512): the minimap was placed with them in the middle, at its 4:3 place, the whole pause and two frames
// of each number. A piece across the middle of the screen, or near it, stays where the game draws it; one left of it is
// placed from the left side and one right of it from the right (gEXSetRectAlign for its rectangles, gEXSetViewportAlign
// and the viewport again for its models). A piece placed from a side draws under the game's scissor widened to the
// picture: the view spans the screen's width (src/game/widescreen.cpp), so the 3D fills the picture and covers what the
// HUD drew the frame before. A piece left in the middle keeps the game's own scissor, which RT64 stretches with a
// rectangle that spans its width.
//
// The screen is 512x240, or 640x480 in the high-resolution mode, so its sizes are read from the game (gScreenWidth)
// each frame. The commands go to buffers of this file's at 0x80C00000: RDRAM past the 8 MB the game uses (all of it,
// with the Expansion Pak) and below the mods' (0x81000000, which the runtime's heap follows), where the patches' own
// data ends at 0x80801040. The first command the game wrote is replaced by a branch to the buffer, which branches back
// to where the game goes on. Eight buffers in turn, since the renderer may read a list a frame or more after the game
// sends it, and the game keeps two lists. The menus are drawn elsewhere and stay in the middle.
//
// The finish's checkerboard, which event_draw_hud draws over the winner's view as fill rectangles, makes no piece: it
// is drawn again over the whole view and out to the window's sides by src/game/checkerboard.cpp, and as a piece
// across the middle it held the HUD's pieces near it (the times, the minimap, the gauge) in the 4:3 frame.
//
// Rider Select draws over a race's scene too (shell_draw_screen's SCREEN_TYPE_RIDER_SELECT), and with one player, in a
// window wider than 4:3, its pieces are placed so as well: the bio's panels and the name plate from the left side, the
// stats card and the C buttons from the right, as rider_origin says, so each slides off its own side as Z opens and
// closes the bio. us.toml hooks shell_draw_screen at the player's first scissor (eb_rider_select_begin) and after the
// C buttons' font_render (eb_rider_select_end). Its text is queued as the player is drawn and drawn later a texture
// page at a time, a line's glyphs among the others', so each rectangle is a piece of its own, placed by where it lies in
// the game's layout, as the intro's are. Its scissors span the screen and src/game/stats_card.cpp makes them out to the
// window's sides, so they pass as they are: a piece at a side never needs one widened here. At 4:3, or with Aspect
// Ratio Original, it stays as the game draws it.
//
// The countdown (event_draw_countdown) is one texture rectangle centred on the view, READY, 3, 2, 1 and GO!, each
// grown or shrunk a frame at a time: GO! grows from half its picture's size to 2.75 times it over its 15 frames, and
// in its last it lay within a few pixels of every corner's piece, so for that frame the minimap, the place, the times
// and the gauge were placed as one piece across the middle, at their 4:3 places, the gauge's needle (a model) alone
// at the side. So a rectangle centred on the screen's middle and wider than a quarter of it is a piece of its own that
// nothing joins, and stays in the middle: a glyph of a line of text is never that wide.

#include <cstdint>
#include <algorithm>
#include <cmath>
#include <cstring>

#define F3DEX_GBI_2
#include "rt64_extended_gbi.h"

#include "eb.h"

namespace {

// F3DEX2's commands and flags this reads (the decomp's include/PR/gbi.h).
constexpr uint32_t G_VTX = 0x01, G_DL = 0xDE, G_ENDDL = 0xDF, G_MTX = 0xDA, G_POPMTX = 0xD8, G_MOVEMEM = 0xDC;
constexpr uint32_t G_TEXRECT = 0xE4, G_TEXRECTFLIP = 0xE5, G_RDPHALF_1 = 0xE1, G_RDPHALF_2 = 0xF1, G_FILLRECT = 0xF6, G_SETSCISSOR = 0xED;
constexpr uint32_t G_SETOTHERMODE_L = 0xE2, G_SETCOMBINE = 0xFC, G_TEXTURE = 0xD7, G_SETPRIMCOLOR = 0xFA;
constexpr uint32_t G_MV_VIEWPORT = 8, G_DL_NOPUSH = 1, G_SC_NON_INTERLACE = 0;
constexpr uint32_t G_MTX_PUSH = 1, G_MTX_LOAD = 2, G_MTX_PROJECTION = 4;
// gSPViewport's first word.
constexpr uint32_t G_VIEWPORT_W0 = 0xDC080008;

// The game's data this reads (USA Rev 1).
constexpr uint32_t EB_SCREEN_WIDTH = 0x800F1D8C;    // gScreenWidth: 512, or 640 in the high-resolution mode
constexpr uint32_t EB_SCREEN_HEIGHT = 0x800F1D90;   // gScreenHeight: 240 or 480
constexpr uint32_t EB_SCREEN_VIEWPORT = 0x800C2F28; // gScreenViewport, the whole screen's
constexpr uint32_t EB_NUM_VIEWS = 0x800C2ED4;       // gNumViews
constexpr uint32_t EB_VIEW_RECTS = 0x800E2038;      // gViewRects: the first, one player's x, y, width and height
constexpr uint32_t EB_GAME_MODE = 0x800F075C;       // gGame.mode (gGame 0x800F0710, +0x4C): GAME_MODE_SEASON is 1
constexpr uint32_t EB_INSET_VIEW = 0x800C2CC4;      // gInsetViewActive
constexpr uint32_t EB_SPLIT_VERTICAL = 0x800C2CC8;  // gSplitVertical
constexpr uint32_t EB_GAME_FLAGS = 0x800F0710;      // gGame.flags: GAME_FLAG_PLAYER_READY(0) is 0x400
constexpr uint32_t EB_PLAYER_READY = 0x400;
constexpr uint32_t EB_NUM_PLAYERS = 0x800F074C;     // gGame.numPlayers (+0x3C)
constexpr uint32_t EB_GAME_FRAMES = 0x800F0AA0;     // gGame.frames (+0x390): Img, 8 bytes each, its width (in 8s) first
constexpr uint32_t EB_RIDER_SELECT_ANIM = 0x800F0B18;  // gGame.riderSelectAnim[0] (+0x408)
constexpr uint32_t EB_RIDER_SELECT_STATE = 0x800F0B1C; // gGame.riderSelectState[0] (+0x40C): 1 opening, 2 shown, 3 closing

// The screen's width and middle, set each frame, and the zones below in its pixels: Mario Golf's at 320 wide, scaled.
int SCREEN_WIDTH = 512;
int SCREEN_MIDDLE = 256;
// A piece whose middle is this close to the screen's stays in the middle (40 of 320).
int MIDDLE_ZONE = 64;
// What lies within this many pixels of a piece joins it (12 of 320).
int PIECE_GAP = 19;

constexpr uint32_t BUFFER_BASE = 0x80C00000;
constexpr uint32_t BUFFER_SIZE = 0x8000;
constexpr uint32_t BUFFER_COUNT = 8;
// The commands read from the game, at most: more than this and the HUD is left as the game drew it.
constexpr uint32_t MAX_COMMANDS = 3000;

uint8_t* g_rdram;

// RDRAM below 16 MB: the game's 8 MB and this file's buffers.
uint32_t rd_w(uint32_t addr) {
    return *reinterpret_cast<uint32_t*>(g_rdram + ((addr & 0xFFFFFF) & ~3u));
}

int16_t rd_h(uint32_t addr) {
    uint32_t w = rd_w(addr);
    return int16_t((addr & 2) ? (w & 0xFFFF) : (w >> 16));
}

void wr_w(uint32_t addr, uint32_t value) {
    *reinterpret_cast<uint32_t*>(g_rdram + ((addr & 0xFFFFFF) & ~3u)) = value;
}

// A KSEG0 or segment 0 address in RDRAM (the game's lists use KSEG0 addresses, segment 0); 0 for any other segment.
uint32_t resolve(uint32_t seg_addr) {
    if ((seg_addr & 0x0F000000) != 0) {
        return 0;
    }
    return 0x80000000u | (seg_addr & 0xFFFFFF);
}

struct Mat {
    float m[4][4];
};

Mat identity() {
    Mat r{};
    for (int i = 0; i < 4; i++) {
        r.m[i][i] = 1.0f;
    }
    return r;
}

// a * b, row vectors (v * a * b), as the RSP multiplies.
Mat mul(const Mat& a, const Mat& b) {
    Mat r{};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            float s = 0.0f;
            for (int k = 0; k < 4; k++) {
                s += a.m[i][k] * b.m[k][j];
            }
            r.m[i][j] = s;
        }
    }
    return r;
}

// An N64 fixed-point Mtx: sixteen integer halves, then sixteen fraction halves.
Mat read_mtx(uint32_t addr) {
    Mat r{};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            int idx = i * 4 + j;
            uint32_t whole = uint16_t(rd_h(addr + idx * 2));
            uint32_t frac = uint16_t(rd_h(addr + 32 + idx * 2));
            r.m[i][j] = float(int32_t((whole << 16) | frac)) / 65536.0f;
        }
    }
    return r;
}

struct Box {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    bool empty() const { return x1 < x0; }
    void add(float x, float y) {
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
    }
    void add(const Box& b) {
        if (!b.empty()) {
            add(b.x0, b.y0);
            add(b.x1, b.y1);
        }
    }
    bool near(const Box& b) const {
        return !empty() && !b.empty() && b.x0 <= x1 + PIECE_GAP && x0 <= b.x1 + PIECE_GAP && b.y0 <= y1 + PIECE_GAP &&
               y0 <= b.y1 + PIECE_GAP;
    }
};

// The RSP's state as far as where things land on the screen.
struct Rsp {
    Mat proj = identity();
    Mat mv[10];
    int depth = 0;
    float vp_scale_x = 160.0f, vp_scale_y = 120.0f, vp_trans_x = 160.0f, vp_trans_y = 120.0f;

    Rsp() { mv[0] = identity(); }

    void viewport(uint32_t vp) {
        vp_scale_x = rd_h(vp + 0) / 4.0f;
        vp_scale_y = rd_h(vp + 2) / 4.0f;
        vp_trans_x = rd_h(vp + 8) / 4.0f;
        vp_trans_y = rd_h(vp + 10) / 4.0f;
    }

    void matrix(uint32_t w0, uint32_t w1) {
        uint32_t addr = resolve(w1);
        if (addr == 0) {
            return;
        }
        uint32_t params = (w0 & 0xFF) ^ G_MTX_PUSH;
        Mat m = read_mtx(addr);
        if (params & G_MTX_PROJECTION) {
            proj = (params & G_MTX_LOAD) ? m : mul(m, proj);
            return;
        }
        if ((params & G_MTX_PUSH) && depth < 9) {
            mv[depth + 1] = mv[depth];
            depth++;
        }
        mv[depth] = (params & G_MTX_LOAD) ? m : mul(m, mv[depth]);
    }

    void pop(uint32_t w1) {
        int n = int(w1 / 64);
        depth = depth > n ? depth - n : 0;
    }

    // Where a vertex load's vertices land.
    Box vertices(uint32_t w0, uint32_t w1) {
        Box box;
        uint32_t addr = resolve(w1);
        uint32_t n = (w0 >> 12) & 0xFF;
        if (addr == 0) {
            return box;
        }
        Mat mvp = mul(mv[depth], proj);
        for (uint32_t i = 0; i < n && i < 64; i++) {
            float v[4] = { float(rd_h(addr + i * 16)), float(rd_h(addr + i * 16 + 2)), float(rd_h(addr + i * 16 + 4)), 1.0f };
            float c[4];
            for (int j = 0; j < 4; j++) {
                c[j] = v[0] * mvp.m[0][j] + v[1] * mvp.m[1][j] + v[2] * mvp.m[2][j] + v[3] * mvp.m[3][j];
            }
            if (c[3] <= 0.0f) {
                continue;
            }
            box.add(vp_trans_x + c[0] / c[3] * vp_scale_x, vp_trans_y - c[1] / c[3] * vp_scale_y);
        }
        return box;
    }

    // Where a called display list draws, followed with this state (and changing it, as the RSP would).
    Box call(uint32_t addr, int level) {
        Box box;
        for (int i = 0; i < 2000 && addr != 0 && level < 8; i++, addr += 8) {
            uint32_t w0 = rd_w(addr), w1 = rd_w(addr + 4);
            switch (w0 >> 24) {
                case G_VTX: box.add(vertices(w0, w1)); break;
                case G_MTX: matrix(w0, w1); break;
                case G_POPMTX: pop(w1); break;
                case G_MOVEMEM:
                    if ((w0 & 0xFF) == G_MV_VIEWPORT && resolve(w1) != 0) {
                        viewport(resolve(w1));
                    }
                    break;
                case G_DL:
                    box.add(call(resolve(w1), level + 1));
                    if (((w0 >> 16) & 0xFF) == G_DL_NOPUSH) {
                        return box;
                    }
                    break;
                case G_ENDDL: return box;
            }
        }
        return box;
    }
};

// A command as read, and what is put before it.
struct Cmd {
    uint32_t w0, w1;
    int piece; // the piece it starts drawing for, or -1
    uint32_t board_end; // for the first command of the finish's checkerboard, the index past its last; else 0
    uint32_t split; // for a rectangle of the track's intro across its top, where it is cut in two (quarter pixels); else 0
};

struct Piece {
    Box box;
    bool models = false;
    bool alone = false; // a wide rectangle centred on the middle (the countdown's): joins no other piece
    int scissor = 0; // how many scissors the game set before it: a piece joins only those drawn under the same one
    uint32_t origin = G_EX_ORIGIN_NONE;
};

Cmd g_cmds[MAX_COMMANDS];
Piece g_pieces[MAX_COMMANDS];
// The pieces placed as one (below): each piece's parent in its group, and a group's box at its root.
int g_group[MAX_COMMANDS];
Box g_group_box[MAX_COMMANDS];

uint32_t g_start;
bool g_open = false;
uint32_t g_rider_start;
bool g_rider_open = false;
uint32_t g_next_buffer = 0;

// The track's intro (eb_intro_begin), placed by the game's layout of it rather than by what lies near what: its top bar,
// the round cards and the bottom panel lie within a few pixels of each other, and joined they made one piece across the
// middle. In the screen's pixels: the left of the round cards' column, the top bar's bottom and the bottom panel's top.
// Only a season's intro has the round cards: the others centre "Press the A Button to Race" across their column.
struct Intro {
    bool on = false;
    bool season = false;
    float cards = 0, top = 0, panel = 0;
} g_intro;

// Where the intro's rectangle in `box` is placed from. The bottom panel and what lies on it stay in the middle, as do
// the lines between it and the top bar ("Press the A Button to Race"); the round cards and their names go to the
// right side, the top bar (the track's picture and name) to the left. The top bar's frame is one picture as wide as the
// game's view, a line along its top over the cards: a rectangle of it across the cards' left is cut there, the part
// left of it placed from the left side and the rest, the line alone, stretched from there to the right side.
uint32_t intro_origin(const Box& box, Cmd& cmd) {
    if (box.y0 >= g_intro.panel) {
        return G_EX_ORIGIN_NONE;
    }
    if (box.x0 >= g_intro.cards) {
        return g_intro.season ? G_EX_ORIGIN_RIGHT : G_EX_ORIGIN_NONE;
    }
    if (box.y1 > g_intro.top) {
        return G_EX_ORIGIN_NONE;
    }
    if (box.x1 <= g_intro.cards) {
        return G_EX_ORIGIN_LEFT;
    }
    if ((cmd.w0 >> 24) == G_TEXRECT) {
        cmd.split = uint32_t(g_intro.cards) * 4;
        return G_EX_ORIGIN_LEFT;
    }
    return G_EX_ORIGIN_NONE;
}

// Rider Select's one player (eb_rider_select_begin), placed by the game's layout of it too. The stats card, its labels
// and its bars lie in the card's box, from its top left corner (card_x, card_y) as shell_draw_screen places it, which
// slides right as the bio opens; the C buttons, their lines and "Hold Z Button for rider bio" lie right of `split` and
// above `top`: both placed from the right side. The rest lies at the left: the bio's panels, the name plate with its
// arrows and the rider's name, the bio's lines and the trick's buttons, placed from the left side. At 512x240 the card's
// frame starts 289 pixels in at rest, so near the bio's lines (whose right-aligned ones end at 270) that only its box
// tells them apart. Once the player is ready the game draws only the rider's name and "Press the A Button to Continue",
// centred, which stay in the middle, and the C buttons, which go on at the right.
struct RiderSelect {
    bool on = false;
    bool ready = false;
    float split = 0, top = 0;
    float card_x = 0, card_y = 0;
} g_rider;

uint32_t rider_origin(const Box& box) {
    if ((box.x0 >= g_rider.split && box.y1 <= g_rider.top) ||
        (!g_rider.ready && box.x0 >= g_rider.card_x - 1.0f && box.y0 >= g_rider.card_y - 1.0f)) {
        return G_EX_ORIGIN_RIGHT;
    }
    return g_rider.ready ? G_EX_ORIGIN_NONE : G_EX_ORIGIN_LEFT;
}

struct Writer {
    uint32_t pos, end;
    bool ok = true;
    void put(uint32_t w0, uint32_t w1) {
        if (pos + 8 > end) {
            ok = false;
            return;
        }
        wr_w(pos, w0);
        wr_w(pos + 4, w1);
        pos += 8;
    }
    void put(const GfxCommand* cmds, int n) {
        for (int i = 0; i < n; i++) {
            put(cmds[i].values.word0, cmds[i].values.word1);
        }
    }
};

void rect_align(Writer& out, uint32_t origin) {
    GfxCommand c[2];
    int offset = origin == G_EX_ORIGIN_RIGHT ? -SCREEN_WIDTH * 4 : 0;
    gEXSetRectAlign(c, origin, origin, offset, 0, offset, 0);
    out.put(c, 2);
}

void viewport_align(Writer& out, uint32_t origin, uint32_t viewport_w1) {
    GfxCommand c[2];
    int offset = origin == G_EX_ORIGIN_RIGHT ? -SCREEN_WIDTH * 4 : 0;
    gEXSetViewportAlign(c, origin, offset, 0);
    out.put(c, 2);
    // RT64 places a viewport by the alignment in effect when it is set.
    out.put(G_VIEWPORT_W0, viewport_w1);
}

void scissor(Writer& out, uint32_t mode, int ulx, int uly, int lrx, int lry) {
    GfxCommand c[2];
    uint32_t lorigin = ulx < SCREEN_MIDDLE ? G_EX_ORIGIN_LEFT : G_EX_ORIGIN_RIGHT;
    uint32_t rorigin = lrx <= SCREEN_MIDDLE ? G_EX_ORIGIN_LEFT : G_EX_ORIGIN_RIGHT;
    gEXSetScissor(c, mode, lorigin, rorigin, lorigin == G_EX_ORIGIN_RIGHT ? ulx - SCREEN_WIDTH : ulx, uly,
                  rorigin == G_EX_ORIGIN_RIGHT ? lrx - SCREEN_WIDTH : lrx, lry);
    out.put(c, 2);
}

// The game's scissor, unaligned: RT64 places it as the game's, and stretches it with a rectangle that spans it.
void game_scissor(Writer& out, uint32_t mode, int ulx, int uly, int lrx, int lry) {
    GfxCommand c[2];
    gEXSetScissor(c, mode, G_EX_ORIGIN_NONE, G_EX_ORIGIN_NONE, ulx, uly, lrx, lry);
    out.put(c, 2);
}

// RT64 places the left edge of a rectangle it stretches across the picture (one that spans the scissor's width) a pixel
// or two right of the stretched scissor's: Mario Golf's letterbox bars left a column of the course showing at their
// left ends. Such a rectangle starts at the screen's left instead, its texture moved with it, and the scissor cuts it.
// Its texture coordinates are the next command's (G_RDPHALF_1: s and t), its steps the one after (G_RDPHALF_2).
void spanning_rect_from_left(Cmd& rect, Cmd& half1, const Cmd& half2, int sc_ulx, int sc_lrx) {
    uint32_t ulx = (rect.w1 >> 12) & 0xFFF, lrx = (rect.w0 >> 12) & 0xFFF;
    if (ulx == 0 || ulx != uint32_t(sc_ulx) * 4 || lrx != uint32_t(sc_lrx) * 4 || (half1.w0 >> 24) != G_RDPHALF_1 ||
        (half2.w0 >> 24) != G_RDPHALF_2) {
        return;
    }
    // s is 10.5 fixed point, dsdx 5.10, ulx in quarter pixels.
    int32_t s = int16_t(half1.w1 >> 16);
    int32_t dsdx = int16_t(half2.w1 >> 16);
    s -= int32_t(ulx) * dsdx / 128;
    rect.w1 &= ~(0xFFFu << 12);
    half1.w1 = (uint32_t(uint16_t(s)) << 16) | (half1.w1 & 0xFFFF);
}

// The finish's checkerboard (src/game/checkerboard.cpp): event_draw_hud sets its render mode, combiner, texture off and
// the screen's scissor, then draws it as nothing but primitive colours and fill rectangles. The index past its last
// command when one starts at i, else 0.
uint32_t board_at(uint32_t i, uint32_t count) {
    if (i < 4 || (g_cmds[i].w0 >> 24) != G_SETPRIMCOLOR || (g_cmds[i - 1].w0 >> 24) != G_SETSCISSOR ||
        (g_cmds[i - 2].w0 >> 24) != G_TEXTURE || (g_cmds[i - 3].w0 >> 24) != G_SETCOMBINE ||
        (g_cmds[i - 4].w0 >> 24) != G_SETOTHERMODE_L) {
        return 0;
    }
    uint32_t k = i;
    int rects = 0;
    for (; k < count; k++) {
        const uint32_t op = g_cmds[k].w0 >> 24;
        if (op == G_FILLRECT) {
            rects++;
        }
        else if (op != G_SETPRIMCOLOR) {
            break;
        }
    }
    return rects >= 4 ? k : 0;
}

void put_writer(void* ctx, uint32_t w0, uint32_t w1);

void anchor(uint32_t start, uint32_t end) {
    uint32_t count = (end - start) / 8;
    if (end <= start || count > MAX_COMMANDS || (start & 7) != 0) {
        return;
    }

    // Read the commands, and where each draws.
    Rsp rsp;
    rsp.viewport(EB_SCREEN_VIEWPORT);
    int pieces = 0;
    for (uint32_t i = 0; i < count; i++) {
        g_cmds[i].w0 = rd_w(start + i * 8);
        g_cmds[i].w1 = rd_w(start + i * 8 + 4);
    }
    uint32_t board_end = 0;
    int scissors = 0;
    for (uint32_t i = 0; i < count; i++) {
        Cmd& cmd = g_cmds[i];
        cmd.piece = -1;
        cmd.board_end = 0;
        cmd.split = 0;
        if ((cmd.w0 >> 24) == G_SETSCISSOR) {
            scissors++;
        }
        // The checkerboard makes no piece: it is drawn over the whole view (below), and as a piece across the middle
        // it took the HUD's pieces near it there with it.
        if (i >= board_end && (cmd.board_end = board_at(i, count)) != 0) {
            board_end = cmd.board_end;
        }
        if (i < board_end) {
            continue;
        }
        Box box;
        bool model = false;
        switch (cmd.w0 >> 24) {
            case G_TEXRECT:
            case G_TEXRECTFLIP:
            case G_FILLRECT:
                // w0 holds the lower right corner and w1 the upper left, in quarter pixels.
                box.add(float((cmd.w1 >> 12) & 0xFFF) / 4.0f, float(cmd.w1 & 0xFFF) / 4.0f);
                box.add(float((cmd.w0 >> 12) & 0xFFF) / 4.0f, float(cmd.w0 & 0xFFF) / 4.0f);
                break;
            case G_VTX:
                box = rsp.vertices(cmd.w0, cmd.w1);
                model = true;
                break;
            case G_DL:
                box = rsp.call(resolve(cmd.w1), 0);
                model = true;
                break;
            case G_MTX: rsp.matrix(cmd.w0, cmd.w1); break;
            case G_POPMTX: rsp.pop(cmd.w1); break;
            case G_MOVEMEM:
                if ((cmd.w0 & 0xFF) == G_MV_VIEWPORT && resolve(cmd.w1) != 0) {
                    rsp.viewport(resolve(cmd.w1));
                }
                break;
        }
        if (box.empty()) {
            continue;
        }
        // The intro and Rider Select draw only rectangles, each a piece of its own.
        if (g_intro.on || g_rider.on) {
            if (model) {
                return;
            }
            g_pieces[pieces] = Piece{};
            g_pieces[pieces].box = box;
            g_pieces[pieces].origin = g_intro.on ? intro_origin(box, cmd) : rider_origin(box);
            cmd.piece = pieces++;
            continue;
        }
        // Rectangles join the piece before them when they lie near it under the same scissor (the header). A model
        // (the gauge's needle) is a piece of its own: Mario Golf's small models lay within a few pixels of each other,
        // and joined made one piece across the middle. So is the countdown's rectangle (the header).
        const bool alone = !model && box.x1 - box.x0 > SCREEN_WIDTH / 4 &&
                           std::abs((box.x0 + box.x1) * 0.5f - float(SCREEN_MIDDLE)) <= 1.0f;
        if (pieces > 0 && !model && !alone && !g_pieces[pieces - 1].models && !g_pieces[pieces - 1].alone &&
            g_pieces[pieces - 1].scissor == scissors && g_pieces[pieces - 1].box.near(box)) {
            g_pieces[pieces - 1].box.add(box);
            continue;
        }
        g_pieces[pieces] = Piece{};
        g_pieces[pieces].box = box;
        g_pieces[pieces].models = model;
        g_pieces[pieces].alone = alone;
        g_pieces[pieces].scissor = scissors;
        cmd.piece = pieces++;
    }
    if (pieces == 0) {
        return;
    }
    if (!g_intro.on && !g_rider.on) {
        // The game draws a line of text a glyph's texture at a time, not left to right: the finish's "Press START
        // to Continue" drew its i's and its e after the rest, and alone they were placed from the right side and
        // "Press" from the left. So pieces of rectangles that lie near each other under the same scissor, whatever
        // order they were drawn in, are placed as one, by the box of them all (a HUD makes a few dozen pieces; past a
        // few hundred each is placed alone, as the join below is a pass over every pair).
        for (int p = 0; p < pieces; p++) {
            g_group[p] = p;
            g_group_box[p] = g_pieces[p].box;
        }
        auto root = [](int p) {
            while (g_group[p] != p) {
                p = g_group[p] = g_group[g_group[p]];
            }
            return p;
        };
        for (bool joined = pieces <= 256; joined;) {
            joined = false;
            for (int a = 0; a < pieces; a++) {
                for (int b = a + 1; b < pieces; b++) {
                    const int ra = root(a), rb = root(b);
                    if (ra == rb || g_pieces[a].models || g_pieces[b].models || g_pieces[a].alone ||
                        g_pieces[b].alone || g_pieces[a].scissor != g_pieces[b].scissor ||
                        !g_group_box[ra].near(g_group_box[rb])) {
                        continue;
                    }
                    g_group[rb] = ra;
                    g_group_box[ra].add(g_group_box[rb]);
                    joined = true;
                }
            }
        }
        for (int p = 0; p < pieces; p++) {
            Piece& piece = g_pieces[p];
            const Box& box = g_group_box[root(p)];
            float middle = (box.x0 + box.x1) * 0.5f;
            bool across = box.x0 < SCREEN_MIDDLE && box.x1 > SCREEN_MIDDLE;
            if (across || (middle > SCREEN_MIDDLE - MIDDLE_ZONE && middle < SCREEN_MIDDLE + MIDDLE_ZONE)) {
                piece.origin = G_EX_ORIGIN_NONE;
            }
            else {
                piece.origin = middle < SCREEN_MIDDLE ? G_EX_ORIGIN_LEFT : G_EX_ORIGIN_RIGHT;
            }
        }
    }

    // Write them to the next buffer with the alignments.
    uint32_t buffer = BUFFER_BASE + BUFFER_SIZE * g_next_buffer;
    g_next_buffer = (g_next_buffer + 1) % BUFFER_COUNT;
    Writer out{ buffer, buffer + BUFFER_SIZE };
    GfxCommand c[2];
    gEXEnable(c);
    out.put(c, 1);
    // Rider Select's scissors pass as the game set them, out to the window's sides where they span the screen
    // (src/game/stats_card.cpp): what lies under them is placed from the sides, and the card slides on to the window's.
    const bool own_scissors = !g_rider.on;
    if (own_scissors) {
        gEXPushScissor(c);
        out.put(c, 1);
    }

    // The game's scissor as it last set it, and whether the one in effect is it widened (for a piece at a side).
    uint32_t sc_mode = G_SC_NON_INTERLACE;
    // render_draw_race sets the whole screen's before the HUD.
    int sc_ulx = 0, sc_uly = 0, sc_lrx = SCREEN_WIDTH - 1, sc_lry = int(rd_w(EB_SCREEN_HEIGHT)) - 1;
    bool sc_wide = false;
    auto set_scissor = [&]() {
        if (!own_scissors) {
            return;
        }
        if (sc_wide) {
            scissor(out, sc_mode, sc_ulx, sc_uly, sc_lrx, sc_lry);
        }
        else {
            game_scissor(out, sc_mode, sc_ulx, sc_uly, sc_lrx, sc_lry);
        }
    };
    set_scissor();

    uint32_t viewport_w1 = EB_SCREEN_VIEWPORT;
    uint32_t rect_origin = G_EX_ORIGIN_NONE;
    uint32_t vp_origin = G_EX_ORIGIN_NONE;
    const Cmd* last_scissor = nullptr;
    for (uint32_t i = 0; i < count; i++) {
        Cmd& cmd = g_cmds[i];
        if (cmd.board_end != 0) {
            // Its rectangles' box is the winner's view's (gViewRects).
            int32_t x0 = 0x7FFF, y0 = 0x7FFF, x1 = -0x7FFF, y1 = -0x7FFF;
            for (uint32_t k = i; k < cmd.board_end; k++) {
                if ((g_cmds[k].w0 >> 24) == G_FILLRECT) {
                    x0 = std::min<int32_t>(x0, ((g_cmds[k].w1 >> 12) & 0xFFF) / 4);
                    y0 = std::min<int32_t>(y0, (g_cmds[k].w1 & 0xFFF) / 4);
                    x1 = std::max<int32_t>(x1, ((g_cmds[k].w0 >> 12) & 0xFFF) / 4);
                    y1 = std::max<int32_t>(y1, (g_cmds[k].w0 & 0xFFF) / 4);
                }
            }
            const int32_t box[4] = { x0, y0, x1 - x0, y1 - y0 };
            if (eb::draw_checkerboard(g_rdram, box, put_writer, &out)) {
                set_scissor();
                i = cmd.board_end - 1;
                continue;
            }
        }
        if (cmd.piece >= 0) {
            const Piece& piece = g_pieces[cmd.piece];
            if (own_scissors && (piece.origin != G_EX_ORIGIN_NONE) != sc_wide) {
                sc_wide = !sc_wide;
                set_scissor();
            }
            if (piece.origin != rect_origin) {
                rect_align(out, piece.origin);
                rect_origin = piece.origin;
            }
            if (piece.models && piece.origin != vp_origin) {
                viewport_align(out, piece.origin, viewport_w1);
                vp_origin = piece.origin;
            }
        }
        uint32_t op = cmd.w0 >> 24;
        if (op == G_SETSCISSOR && own_scissors) {
            sc_mode = (cmd.w1 >> 24) & 0x3;
            sc_ulx = ((cmd.w0 >> 12) & 0xFFF) / 4;
            sc_uly = (cmd.w0 & 0xFFF) / 4;
            sc_lrx = ((cmd.w1 >> 12) & 0xFFF) / 4;
            sc_lry = (cmd.w1 & 0xFFF) / 4;
            set_scissor();
            last_scissor = &cmd;
            continue;
        }
        if (op == G_MOVEMEM && (cmd.w0 & 0xFF) == G_MV_VIEWPORT) {
            viewport_w1 = cmd.w1;
        }
        // An intro's rectangle cut in two (intro_origin): the part left of the cut placed from the left side, the rest
        // from there to the right side, its texture moved with it. Its texture coordinates are the next command's
        // (G_RDPHALF_1: s, 10.5 fixed point), its steps the one after (G_RDPHALF_2: dsdx, 5.10).
        if (cmd.split != 0 && i + 2 < count && (g_cmds[i + 1].w0 >> 24) == G_RDPHALF_1 &&
            (g_cmds[i + 2].w0 >> 24) == G_RDPHALF_2) {
            const uint32_t ulx = (cmd.w1 >> 12) & 0xFFF;
            const Cmd& half1 = g_cmds[i + 1];
            const Cmd& half2 = g_cmds[i + 2];
            out.put((cmd.w0 & ~(0xFFFu << 12)) | (cmd.split << 12), cmd.w1);
            out.put(half1.w0, half1.w1);
            out.put(half2.w0, half2.w1);
            gEXSetRectAlign(c, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_RIGHT, 0, 0, -SCREEN_WIDTH * 4, 0);
            out.put(c, 2);
            const int32_t s = int16_t(half1.w1 >> 16) + int32_t(cmd.split - ulx) * int16_t(half2.w1 >> 16) / 128;
            out.put(cmd.w0, (cmd.w1 & ~(0xFFFu << 12)) | (cmd.split << 12));
            out.put(half1.w0, (uint32_t(uint16_t(s)) << 16) | (half1.w1 & 0xFFFF));
            out.put(half2.w0, half2.w1);
            rect_align(out, rect_origin);
            i += 2;
            continue;
        }
        if (op == G_TEXRECT && own_scissors && !sc_wide && i + 2 < count) {
            spanning_rect_from_left(cmd, g_cmds[i + 1], g_cmds[i + 2], sc_ulx, sc_lrx);
        }
        out.put(cmd.w0, cmd.w1);
    }

    gEXSetRectAlign(c, G_EX_ORIGIN_NONE, G_EX_ORIGIN_NONE, 0, 0, 0, 0);
    out.put(c, 2);
    if (vp_origin != G_EX_ORIGIN_NONE) {
        viewport_align(out, G_EX_ORIGIN_NONE, viewport_w1);
    }
    if (own_scissors) {
        gEXPopScissor(c);
        out.put(c, 1);
        if (last_scissor != nullptr) {
            out.put(last_scissor->w0, last_scissor->w1);
        }
    }
    out.put((uint32_t(G_DL) << 24) | (G_DL_NOPUSH << 16), end & 0x1FFFFFFF);
    if (!out.ok) {
        return;
    }
    // The game's first command becomes the branch to the buffer.
    wr_w(start, (uint32_t(G_DL) << 24) | (G_DL_NOPUSH << 16));
    wr_w(start + 4, buffer & 0x1FFFFFFF);
}

void put_writer(void* ctx, uint32_t w0, uint32_t w1) {
    static_cast<Writer*>(ctx)->put(w0, w1);
}

} // namespace

// Before the HUD, in render_draw_race, with gdl (in $fp there).
extern "C" void eb_hud_begin(uint8_t* rdram, uint32_t gdl) {
    g_rdram = rdram;
    g_open = false;
    int width = int(rd_w(EB_SCREEN_WIDTH));
    const uint32_t views = rd_w(EB_NUM_VIEWS);
    const bool split_horizontal = views == 2 && rd_w(EB_INSET_VIEW) == 0 && rd_w(EB_SPLIT_VERTICAL) == 0;
    if ((views != 1 && !split_horizontal) || (width != 512 && width != 640)) {
        return;
    }
    SCREEN_WIDTH = width;
    SCREEN_MIDDLE = width / 2;
    MIDDLE_ZONE = width / 8;
    PIECE_GAP = width * 12 / 320;
    g_start = gdl;
    g_open = true;
}

// After it, with gdl where the game goes on.
extern "C" void eb_hud_end(uint8_t* rdram, uint32_t gdl) {
    if (!g_open) {
        return;
    }
    g_open = false;
    g_rdram = rdram;
    anchor(g_start, gdl);
}

// Before render_draw_race's call to hud_draw_track_intro, with gdl ($fp there), once src/game/widescreen.cpp's
// eb_intro_rect has put the game's own one-player view in place, which the intro lays itself out by (gViewRects' first).
extern "C" void eb_intro_begin(uint8_t* rdram, uint32_t gdl) {
    g_rdram = rdram;
    g_open = false;
    const int width = int(rd_w(EB_SCREEN_WIDTH)), height = int(rd_w(EB_SCREEN_HEIGHT));
    if ((width != 512 && width != 640) || height <= 0) {
        return;
    }
    SCREEN_WIDTH = width;
    SCREEN_MIDDLE = width / 2;
    const float vx = float(int32_t(rd_w(EB_VIEW_RECTS))), vy = float(int32_t(rd_w(EB_VIEW_RECTS + 4)));
    const float vw = float(int32_t(rd_w(EB_VIEW_RECTS + 8))), vh = float(int32_t(rd_w(EB_VIEW_RECTS + 12)));
    // At 512x240 (the view 20, 16, 472, 208): the round cards' column from 328, the top bar down to 43 and the bottom
    // panel from 186.
    const float sx = float(width) / 512.0f, sy = float(height) / 240.0f;
    g_intro.cards = vx + vw - 170.0f * sx;
    g_intro.top = vy + 40.0f * sy;
    g_intro.panel = vy + vh - 40.0f * sy;
    g_intro.season = rd_w(EB_GAME_MODE) == 1;
    g_start = gdl;
    g_open = true;
}

// After it, with the gdl it returned ($v0 there).
extern "C" void eb_intro_end(uint8_t* rdram, uint32_t gdl) {
    if (!g_open) {
        return;
    }
    g_open = false;
    g_rdram = rdram;
    g_intro.on = true;
    anchor(g_start, gdl);
    g_intro.on = false;
}

// Rider Select's one player, in a window wider than 4:3: in shell_draw_screen, just after it sets the scissor of the
// player's view (its command at `gdl`, $a2 there, which src/game/stats_card.cpp's eb_stats_card_scissor has made a call
// of one out to the window's sides), before anything of the player's is drawn.
extern "C" void eb_rider_select_begin(uint8_t* rdram, uint32_t gdl) {
    g_rdram = rdram;
    g_rider.on = false;
    const int width = int(rd_w(EB_SCREEN_WIDTH)), height = int(rd_w(EB_SCREEN_HEIGHT));
    if (rd_w(EB_NUM_PLAYERS) != 1 || eb::window_wide() <= 1.0f || (width != 512 && width != 640) || height <= 0) {
        return;
    }
    SCREEN_WIDTH = width;
    SCREEN_MIDDLE = width / 2;
    // At 512x240 the bio's lines end at 270 and the C buttons start at 320, their lines and "Hold Z" ending above 72.
    g_rider.split = 296.0f * float(width) / 512.0f;
    g_rider.top = 80.0f * float(height) / 240.0f;
    // The card (gGame.frames[8]) at the bottom right of the view, statsSlideX right of it: the bio's slide down, bioY,
    // times 1.9 (shell_draw_screen's SCREEN_TYPE_RIDER_SELECT).
    const uint32_t state = rd_w(EB_RIDER_SELECT_STATE) >> 24;
    const int32_t anim = rd_h(EB_RIDER_SELECT_ANIM);
    const int32_t bio_y = state == 1 ? (62 - anim) * 2 : state == 2 ? 124 : state == 3 ? anim * 2 : 0;
    const uint32_t card = rd_w(EB_GAME_FRAMES) + 8 * 8;
    const uint32_t card_size = rd_w(card);
    const int32_t vx = int32_t(rd_w(EB_VIEW_RECTS)), vy = int32_t(rd_w(EB_VIEW_RECTS + 4));
    const int32_t vw = int32_t(rd_w(EB_VIEW_RECTS + 8)), vh = int32_t(rd_w(EB_VIEW_RECTS + 12));
    g_rider.card_x = float(bio_y * 190 / 100 + vx + vw - int32_t(card_size >> 24) * 8);
    g_rider.card_y = float(vy + vh - int32_t((card_size >> 16) & 0xFF));
    g_rider.ready = (rd_w(EB_GAME_FLAGS) & EB_PLAYER_READY) != 0;
    g_rider_start = gdl;
    g_rider_open = true;
}

// After the C buttons' font_render, with the gdl it returned ($v0 there). Other screens go on through here too.
extern "C" void eb_rider_select_end(uint8_t* rdram, uint32_t gdl) {
    if (!g_rider_open) {
        return;
    }
    g_rider_open = false;
    g_rdram = rdram;
    g_rider.on = true;
    anchor(g_rider_start, gdl);
    g_rider.on = false;
}
