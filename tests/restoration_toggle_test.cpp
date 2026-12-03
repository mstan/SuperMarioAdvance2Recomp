#include "mod_runtime.h"
#include "sha1.h"
#include "smw_restoration.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {
struct Activation { const char* id; GBAModActivationCallback callback; } activations[8];
unsigned activation_count, asset_requests;
GBAModActivationCallback reset_callback;
}

extern "C" int gba_mod_register_activation_plugin(const char* id, GBAModActivationCallback callback) {
    if (activation_count == 8) std::abort();
    activations[activation_count++] = {id, callback};
    return 1;
}
extern "C" int gba_mod_register_reset_callback(GBAModActivationCallback callback) {
    reset_callback = callback;
    return 1;
}
// A fresh installation has no selected restoration archives. Enabled features
// must request their inputs and reject missing data without changing the image.
namespace gbarecomp {
bool mod_runtime_read_required_asset(const std::string&, const std::string&,
    std::vector<std::uint8_t>*, std::string* error, const ModAssetMember*) {
    ++asset_requests;
    if (error) *error = "Missing required input";
    return false;
}
}

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

int main() {
    CHECK(activation_count == 2 && reset_callback);
    const char* ids[] = {"super-mario-world.restore-palettes", "super-mario-world.restore-instruments"};
    std::vector<std::uint8_t> original(0x400000);
    for (std::size_t i = 0; i < original.size(); ++i) original[i] = std::uint8_t(i * 37u + 19u);
    using Result = gbarecomp::ModRomDataResult;
    // Return to Off after each enabled combination to catch stale activation.
    for (unsigned mode : {0u, 1u, 0u, 2u, 0u, 3u, 0u}) {
        reset_callback();
        for (unsigned feature = 0; feature < 2; ++feature) {
            if (!(mode & (1u << feature))) continue;
            bool found = false;
            for (const auto& activation : activations) {
                if (activation.id && !std::strcmp(activation.id, ids[feature])) {
                    activation.callback(); found = true;
                }
            }
            CHECK(found);
        }
        auto image = original;
        const char* error = nullptr;
        const unsigned prior_requests = asset_requests;
        CHECK(smw::prepare_restoration_rom_data(image.data(), image.size(), &error) ==
              (mode ? Result::Failed : Result::Unchanged));
        CHECK(image == original);
        CHECK(mode ? error && asset_requests > prior_requests : !error && asset_requests == prior_requests);
    }
    std::puts("PASS: independent restoration toggles, reset/Off and unchanged image when required inputs are absent");
}
