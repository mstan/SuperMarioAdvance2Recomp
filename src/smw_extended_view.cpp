#include "smw_extended_view.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"
#include "runtime.h"

extern "C" unsigned g_ws_extra_left;

namespace smw {
namespace {

int (*g_previous_tilemap_provider)(int, int, int, std::uint16_t*) = nullptr;
int (*g_previous_bg_x_provider)(int, int, int, int*) = nullptr;
int g_view_width = 240;

// Screens whose layers are drawn for exactly 240 pixels. Their tile maps hold
// leftovers beyond that, so each one says what its margins show.
enum class Screen { Streamed, FirstTitle, TitleFrame, WorldMapFrame, GameSelect };
Screen g_screen = Screen::Streamed;

unsigned io16(const std::uint8_t* io, unsigned offset) {
    return unsigned(io[offset]) | (unsigned(io[offset + 1]) << 8);
}

// One entry of a regular BG's map, by tile column and row of the map itself.
std::uint16_t map_entry(gba::GbaBus* bus, int bg, unsigned column, unsigned row) {
    const unsigned control = io16(bus->io().raw(), 0x08u + unsigned(bg) * 2u);
    const unsigned columns = (control & 0x4000u) ? 64u : 32u;
    const unsigned rows = (control & 0x8000u) ? 64u : 32u;
    column &= columns - 1u;
    row &= rows - 1u;
    const unsigned block = (row / 32u) * (columns / 32u) + column / 32u;
    const unsigned at = ((control >> 8) & 31u) * 0x800u + block * 0x800u +
        ((row & 31u) * 32u + (column & 31u)) * 2u;
    if (at + 1u >= 0x18000u) return 0;
    const std::uint8_t* vram = bus->vram_ptr();
    return static_cast<std::uint16_t>(vram[at] | (vram[at + 1] << 8));
}

Screen recognize_screen(gba::GbaBus* bus) {
    const std::uint8_t* io = bus->io().raw();
    const unsigned display = io16(io, 0x00);
    if (display & 7u) return Screen::Streamed;
    if (display == 0x1600u && io16(io, 0x0A) == 0x2E01u &&
        io16(io, 0x0C) == 0x5C88u) return Screen::FirstTitle;
    if ((display & 0x0700u) == 0x0700u && io16(io, 0x08) == 0x3002u &&
        io16(io, 0x0A) == 0x5101u && io16(io, 0x0C) == 0x5301u)
        return Screen::GameSelect;
    // Both frames live on an unscrolled BG3 of 64 columns.
    if (!(display & 0x0800u) || !(io16(io, 0x0E) & 0x4000u) ||
        io16(io, 0x1C) != 0 || io16(io, 0x1E) != 0) return Screen::Streamed;
    const auto cell = [&](unsigned column, unsigned row) {
        return map_entry(bus, 3, column, row);
    };
    // The title's wooden frame: its two side posts.
    if (cell(0, 2) == 0x0055u && cell(1, 2) == 0x0056u &&
        cell(28, 2) == 0x0456u && cell(29, 2) == 0x0455u)
        return Screen::TitleFrame;
    // The world map's paper border: the corners of the black outline.
    if (cell(1, 3) == 0x1092u && cell(28, 3) == 0x1492u &&
        cell(1, 18) == 0x1892u && cell(28, 18) == 0x1C92u)
        return Screen::WorldMapFrame;
    return Screen::Streamed;
}

// The wooden title frame moves out to the edges of the view, with the logo and
// the copyright line staying centered and the level showing between them. The
// top and bottom planks grow by whole repeats of their own grain (three tiles),
// inserted just before the next joint so no seam shows.
int title_frame_x(int output_x, int screen_y, int left, int* out_hw_x) {
    constexpr int kPost = 16, kGrain = 24;
    const int extra = g_view_width - 240;
    const bool top = screen_y < 16, bottom = screen_y >= 144;
    if (top || bottom) {
        const int grain = top ? 48 : 80, joint = top ? 120 : 152;
        if (output_x < joint) *out_hw_x = output_x;
        else if (output_x < joint + extra)
            *out_hw_x = grain + (output_x - grain) % kGrain;
        else *out_hw_x = output_x - extra;
        return 1;
    }
    if (output_x < kPost) *out_hw_x = output_x;
    else if (output_x >= g_view_width - kPost) *out_hw_x = output_x - extra;
    else {
        const int x = output_x - left;
        if (x < kPost || x >= 240 - kPost) return -1;
        *out_hw_x = x;
    }
    return 1;
}

// The first title is one painting, exactly as wide as the hardware screen,
// behind the logo and the menu. Its margins mirror the painting alone.
int first_title_x(int bg, int output_x, int left, int* out_hw_x) {
    const int x = output_x - left;
    if (x >= 0 && x < 240) return 0;
    if (bg != 1) return -1;
    *out_hw_x = x < 0 ? -1 - x : 479 - x;
    return 1;
}

// "Choose a game": the bricks repeat every four tiles; the upper panel runs to
// the left edge of the screen and the lower one to the right, sliding in along
// their maps, so each continues its outermost column there.
int game_select_x(int bg, int output_x, int left, const std::uint8_t* io,
                  int* out_hw_x) {
    const int x = output_x - left;
    if (x >= 0 && x < 240) return 0;
    if (bg == 0) {
        *out_hw_x = x < 0 ? ((x % 32) + 32) % 32 : x - 32 * ((x - 240) / 32 + 1);
        return 1;
    }
    const int scroll = int(io16(io, 0x10u + unsigned(bg) * 4u) & 511u);
    // The lower panel's map ends just past the screen and wraps to its start.
    const int map_x = x + scroll;
    if (bg == 1 && (map_x < 0 || map_x >= 512 - 64)) {
        *out_hw_x = -scroll;
        return 1;
    }
    if (bg == 2 && map_x >= 256 + 240) {
        *out_hw_x = 256 + 239 - scroll;
        return 1;
    }
    return 0;
}

// The margins take the window control of the screen edge they continue, so the
// opening and closing circle covers them exactly as far as it covers the edge.
int edge_window_x(int native_x, int, int* out_window_x) {
    if (native_x >= 0 && native_x < 240) return 0;
    *out_window_x = native_x < 0 ? 0 : 239;
    return 1;
}

// The "Choose a game" tab hangs off the left edge of the screen.
bool game_select_tab(std::uint16_t attr2) {
    switch (attr2 & 0x3FFu) {
    case 0x018: case 0x01C: case 0x058: case 0x05C: case 0x078: case 0x07F:
    case 0x0B8: case 0x0DC: case 0x0DD: case 0x11F: case 0x1BB: case 0x1BE:
        return true;
    default: return false;
    }
}

// The game keeps sprites in OAM until they are 16 pixels past the hardware
// screen, where X no longer reads as positive in nine bits. No sprite is wide
// enough to reach the left margin from there, so these belong to the right one.
int margin_obj_x(int, std::uint16_t attr0, std::uint16_t attr1,
                 std::uint16_t attr2, int* out_x) {
    const int x = attr1 & 0x1FF;
    const int left = gba::g_ws_native_view_left >= 0
        ? gba::g_ws_native_view_left : static_cast<int>(g_ws_extra_left);
    if (g_screen == Screen::GameSelect && x < 112 && game_select_tab(attr2)) {
        *out_x = x - left;
        return 1;
    }
    if (x < 256 || x >= g_view_width - left) return 0;
    // The engine parks one spare tile exactly here for the whole game.
    if (attr0 == 0x0020u && attr1 == 0x0D00u && attr2 == 0x0002u) return 0;
    *out_x = x;
    return 1;
}

bool title_layout(const std::uint8_t* io) {
    const std::uint16_t dispcnt = static_cast<std::uint16_t>(
        io[0] | (static_cast<std::uint16_t>(io[1]) << 8));
    return dispcnt == 0x1600u;
}

void trace_scene_once() {
    static unsigned long long last_frame = ~0ull;
    if (last_frame == g_runtime_vblank_starts) return;
    last_frame = g_runtime_vblank_starts;
    const char* trace = std::getenv("GBARECOMP_SMW_WS_TRACE");
    if (!trace || !*trace || *trace == '0') return;
    static const unsigned long long target = std::strtoull(trace, nullptr, 0);
    if (target > 1 && target != g_runtime_vblank_starts) return;
    gba::GbaBus* bus = gbarecomp::active_bus();
    if (!bus) return;
    const std::uint8_t* io = bus->io().raw();
    auto read16 = [&](unsigned offset) {
        return static_cast<unsigned>(io[offset] |
            (static_cast<unsigned>(io[offset + 1]) << 8));
    };
    std::fprintf(stderr,
        "[smw:extended-view] frame=%llu DISPCNT=%04X "
        "BG=%04X/%04X/%04X/%04X WIN=%04X/%04X/%04X/%04X "
        "authored=%d pillarbox=%d/%d/%d native_left=%d\n",
        g_runtime_vblank_starts, read16(0x00), read16(0x08),
        read16(0x0A), read16(0x0C), read16(0x0E), read16(0x40),
        read16(0x42), read16(0x48), read16(0x4A),
        gba::g_ws_authored_margin_layers, gba::g_ws_pillarbox,
        gba::g_ws_pillarbox_left, gba::g_ws_pillarbox_right,
        gba::g_ws_native_view_left);
}

int streamed_tilemap_provider(int bg, int hw_x, int screen_y,
                              std::uint16_t* out_entry) {
    trace_scene_once();
    // SMA2 maintains its scrolling regular backgrounds as hardware tile maps
    // and streams new rows/columns through UpdateVramTileMaps (08001838).
    // Explicitly accepting the renderer's computed map entry also authorizes
    // those background layers outside native WIN0/WIN1 rectangles.
    if (bg >= 0 && bg < 4 && (hw_x < 0 || hw_x >= 240)) {
        if (bg == 3 && g_screen == Screen::WorldMapFrame) {
            // Continue the starred paper from its two columns just past the
            // hardware screen, moved down a little for each repeat.
            if (hw_x >= 240 && hw_x < 256) return gba::kWsTilemapKeepWrapped;
            gba::GbaBus* bus = gbarecomp::active_bus();
            if (!bus || !out_entry || screen_y < 0) return gba::kWsTilemapUnavailable;
            const int column = hw_x < 0 ? (hw_x - 7) / 8 : hw_x / 8;
            const int repeat = column < 0 ? (1 - column) / 2 : (column - 30) / 2;
            *out_entry = map_entry(bus, 3, 30u + unsigned(column & 1),
                unsigned(screen_y / 8 + repeat * 5) % 21u);
            return gba::kWsTilemapReplace;
        }
        return gba::kWsTilemapKeepWrapped;
    }
    return g_previous_tilemap_provider
        ? g_previous_tilemap_provider(bg, hw_x, screen_y, out_entry)
        : gba::kWsTilemapUnavailable;
}

int bounded_bg_x(int bg, int output_x, int screen_y, int* out_hw_x) {
    auto fallback = [&]() {
        return g_previous_bg_x_provider
            ? g_previous_bg_x_provider(bg, output_x, screen_y, out_hw_x) : 0;
    };
    if (!out_hw_x || bg < 0 || bg >= 4) return fallback();

    gba::GbaBus* bus = gbarecomp::active_bus();
    if (!bus) return fallback();
    const std::uint8_t* io = bus->io().raw();
    const unsigned cnt_offset = 0x08u + static_cast<unsigned>(bg) * 2u;
    const std::uint16_t bgcnt = static_cast<std::uint16_t>(
        io[cnt_offset] | (static_cast<std::uint16_t>(io[cnt_offset + 1]) << 8));

    // A 256-pixel-wide BG has no room for a complete 24-pixel margin on both
    // sides. Sampling beyond its ring can leak stale tiles (the title screen's
    // left edge is the visible example), so extend its authentic edge pixel.
    // 512-pixel maps retain the normal off-screen continuation.
    const int centered_left = static_cast<int>(g_ws_extra_left);
    const int world_left = gba::g_ws_native_view_left >= 0
        ? gba::g_ws_native_view_left : centered_left;
    if (g_screen == Screen::TitleFrame && bg == 3)
        return title_frame_x(output_x, screen_y, world_left, out_hw_x);
    if (g_screen == Screen::FirstTitle)
        return first_title_x(bg, output_x, world_left, out_hw_x);
    if (g_screen == Screen::GameSelect)
        return game_select_x(bg, output_x, world_left, io, out_hw_x);
    // The status bar is two tile rows of BG3, not world geometry. Keep its
    // original centered placement while all world layers and OBJ use the
    // renderer's single native-view origin, including its clipping bounds.
    if (bg == 3 && screen_y < 16 && world_left != centered_left) {
        *out_hw_x = std::clamp(output_x - centered_left, 0, 239);
        return 1;
    }
    if ((bgcnt & 0x4000u) == 0) {
        const int left = world_left;
        if (output_x < left) {
            *out_hw_x = 0;
            return 1;
        }
        if (output_x >= left + 240) {
            *out_hw_x = 239;
            return 1;
        }
    }
    return fallback();
}

}  // namespace

void update_extended_view(const gbarecomp::ExtendedViewFrameInfo* frame) {
    // Presentation state only: never change the guest camera, tile stream or
    // actor coordinates. The shared renderer applies this origin to BG/OBJ,
    // hardware windows and expanded culling together; native width ignores it.
    gba::g_ws_native_view_left = -1;
    gba::g_ws_pillarbox = 0;
    g_screen = Screen::Streamed;
    g_view_width = 240;
    auto* bus = gbarecomp::active_bus();
    if (!frame || !bus) return;
    g_view_width = int(frame->view_width);
    if (frame->view_width > 240) g_screen = recognize_screen(bus);
    if (g_screen == Screen::Streamed && title_layout(bus->io().raw())) {
        gba::g_ws_pillarbox = 1;
        return;
    }
    if (frame->view_width <= 240) return;
    const auto* ram = bus->iwram_ptr();
    auto read16 = [&](unsigned at) {
        return unsigned(ram[at]) | (unsigned(ram[at + 1]) << 8);
    };
    auto read32 = [&](unsigned at) {
        return read16(at) | (read16(at + 2) << 16);
    };
    // USA AA2E: the main game owns a dynamically allocated level block.
    // Normal gameplay is state24; menus and transitions retain their own view.
    if (ram[0x79F8] != 1 || ram[0x2BC6] != 0x24) return;
    const auto level = read32(0x3F98);
    if (level < 0x03000000u || level > 0x03008000u - 0x1176u) return;
    const auto offset = level - 0x03000000u;
    const unsigned screens = ram[offset + 0x1175];
    const bool vertical = (read16(offset + 0x1E) & 1u) != 0;
    // A fixed single-screen room has no complete authored wide viewport.
    // Keep its authentic native framing, also for vertical-only layouts whose
    // horizontal camera bounds are not described by the screen count.
    if (vertical || screens == 1) {
        gba::g_ws_pillarbox = 1;
        return;
    }
    if (screens < 2 || screens > 32) return;
    const int width = int(screens * 256u);
    const int camera = int(read16(0x2C04));
    if (camera < 0 || camera > width - 240) return;
    const int desired_origin = camera - int(frame->extra_left);
    const int world_origin = std::clamp(desired_origin, 0,
        std::max(0, width - int(frame->view_width)));
    gba::g_ws_native_view_left = camera - world_origin;
}

void install_extended_view(std::uint32_t, std::uint32_t) {
    g_previous_tilemap_provider = gba::g_ws_tilemap_provider;
    g_previous_bg_x_provider = gba::g_ws_bg_x_provider;
    gba::g_ws_tilemap_provider = streamed_tilemap_provider;
    gba::g_ws_bg_x_provider = bounded_bg_x;
    gba::g_ws_window_x_provider = edge_window_x;
    gba::g_ws_obj_attr_x_provider = margin_obj_x;
    gba::g_ws_authored_margin_layers = 1;
    gba::g_ws_pillarbox = 0;
    gba::g_ws_pillarbox_left = 0;
    gba::g_ws_pillarbox_right = 0;
}

}  // namespace smw
