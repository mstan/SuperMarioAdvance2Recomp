#pragma once
#include "runtime.h"
#include <filesystem>
namespace smw {
void set_restoration_resource_root(const std::filesystem::path& root);
gbarecomp::ModRomDataResult prepare_restoration_rom_data(
    std::uint8_t* data, std::size_t size, const char** error);
}
