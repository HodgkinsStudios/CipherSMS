#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ciphersms {
// Internal-only ZIP ROM reader; the stable C ABI remains path-based.
// No archive entries are written to disk.
bool loadRomFromZip(const std::filesystem::path& file,
                    std::vector<std::uint8_t>& rom,
                    std::string& error);
}
