#include "mod_runtime.h"
#include "host_platform.h"
#include "../smw_restoration.h"

namespace {
bool palette_enabled, instruments_enabled;
std::string preparation_error;
std::filesystem::path restoration_root = "restoration";
void reset() { palette_enabled = instruments_enabled = false; preparation_error.clear(); }
void palette() { palette_enabled = true; }
void instruments() { instruments_enabled = true; }

bool load(const char* directory,
          const gbarecomp::ModAssetMember& member,
          std::vector<std::vector<std::uint8_t>>* patches, const char** error) {
    preparation_error.clear();
    const auto path = (restoration_root / directory / member.name).u8string();
    auto bytes = gbarecomp::read_file(
        std::string(path.begin(), path.end()), &preparation_error);
    if (!preparation_error.empty() || bytes.size() != member.size ||
        gba::sha1(bytes.data(), bytes.size()).hex() != member.sha1) {
        preparation_error = "Bundled restoration data is missing or changed: " +
            std::string(member.name) + ". Reinstall the complete release package.";
        if (error) *error = preparation_error.c_str();
        return false;
    }
    patches->push_back(std::move(bytes));
    return true;
}
} // namespace

void smw::set_restoration_resource_root(const std::filesystem::path& root) {
    restoration_root = root / "restoration";
}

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
    if (palette_enabled && !load("color", colors, &patches, error)) return Result::Failed;
    if (instruments_enabled &&
        (!load("instruments", bongos, &patches, error) ||
         !load("instruments", horn, &patches, error))) return Result::Failed;
    return gbarecomp::apply_mod_ips(data, size, patches,
        "5101ddf223d1d918928fe1f306b63a42ada14a5e", nullptr, error)
        ? Result::Prepared : Result::Failed;
}
