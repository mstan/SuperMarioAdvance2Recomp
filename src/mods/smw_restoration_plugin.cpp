#include "mod_runtime.h"
#include "../smw_restoration.h"

namespace {
bool palette_enabled, instruments_enabled;
std::string preparation_error;
void reset() { palette_enabled = instruments_enabled = false; preparation_error.clear(); }
void palette() { palette_enabled = true; }
void instruments() { instruments_enabled = true; }

bool load(const char* package, const char* asset,
          const gbarecomp::ModAssetMember& member,
          std::vector<std::vector<std::uint8_t>>* patches, const char** error) {
    std::vector<std::uint8_t> bytes;
    if (!gbarecomp::mod_runtime_read_required_asset(package, asset, &bytes,
            &preparation_error, &member)) {
        if (error) *error = preparation_error.c_str();
        return false;
    }
    patches->push_back(std::move(bytes));
    return true;
}
} // namespace

GBA_MOD_CONSTRUCTOR(smw_register_restoration_plugins) {
    (void)gba_mod_register_reset_callback(reset);
    (void)gba_mod_register_activation_plugin("super-mario-world.restore-palettes", palette);
    (void)gba_mod_register_activation_plugin("super-mario-world.restore-instruments", instruments);
}

gbarecomp::ModRomDataResult smw::prepare_restoration_rom_data(
        std::uint8_t* data, std::size_t size, const char** error) {
    using Result = gbarecomp::ModRomDataResult;
    if (!palette_enabled && !instruments_enabled) return Result::Unchanged;
    std::vector<std::vector<std::uint8_t>> patches;
    constexpr gbarecomp::ModAssetMember colors{
        "smwcr091u.ips", 5975, "984f5bd9c612e567a4b5412927b64ab65b9e2d48"};
    constexpr gbarecomp::ModAssetMember bongos{
        "(US)sma2_restored_bongo.ips", 4040, "b83352df126919706e3618ba4976471a32c5fc99"};
    constexpr gbarecomp::ModAssetMember horn{
        "(US)sma2_restored_horn.ips", 15, "96480df7633dd760dd47efe08470867fcc209482"};
    if (palette_enabled && !load("super-mario-world.enhancement.palette-restoration",
            "color-restoration-archive", colors, &patches, error)) return Result::Failed;
    if (instruments_enabled &&
        (!load("super-mario-world.enhancement.instrument-restoration",
               "instrument-restoration-archive", bongos, &patches, error) ||
         !load("super-mario-world.enhancement.instrument-restoration",
               "instrument-restoration-archive", horn, &patches, error))) return Result::Failed;
    return gbarecomp::apply_mod_ips(data, size, patches,
        "5101ddf223d1d918928fe1f306b63a42ada14a5e", nullptr, error)
        ? Result::Prepared : Result::Failed;
}
