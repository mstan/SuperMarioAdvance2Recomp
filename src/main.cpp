#include "game_entry.h"
#include "smw_extended_view.h"
#include "smw_restoration.h"

namespace {
void configure(gbarecomp::RunOptions& opts, bool mobile) {
    opts.bios_free_supported = true;
    opts.builtin_game_name = "Super Mario Advance 2: Super Mario World";
    opts.builtin_rom_sha1 = "5101ddf223d1d918928fe1f306b63a42ada14a5e";
    opts.builtin_rom_crc32 = 0x5206880Au;
    opts.mod_game_id = "super-mario-world-us";
    opts.prepare_mod_rom_data = smw::prepare_restoration_rom_data;
    opts.mod_owns_adaptive_view = true;

    // Super Mario World's renderer streams scrolling tile maps around the
    // native viewport. Adaptive view exposes the useful surrounding columns;
    // the Mods catalog retains a player's choice to use the original view.
    opts.max_view_width = 288;
    opts.max_resize_view_width = 288;
    opts.resize_driven_view = true;
    opts.launcher_expose_widescreen = false;
    opts.launcher_expose_adaptive_view = false;
    opts.extended_view_init = smw::install_extended_view;
    opts.extended_view_frame = smw::update_extended_view;

    opts.launcher_game_version = GBARECOMP_GAME_VERSION;
    opts.launcher_region = "USA";
    opts.launcher_game_config = "game.toml";
    opts.launcher_save_path = "saves/super_mario_world_usa.sav";
}

int prepare_arguments(std::vector<std::string>& args, gbarecomp::RunOptions&, bool mobile) {
    smw::set_restoration_resource_root(mobile || args.empty()
        ? std::filesystem::current_path()
        : std::filesystem::absolute(std::filesystem::u8path(args.front())).parent_path());
    return -1;
}

} // namespace

namespace gbarecomp {
GameEntry game_entry() { return {configure, prepare_arguments}; }
}
