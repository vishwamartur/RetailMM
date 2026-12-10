#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace retailmm {

using DeltaRawLevel = std::pair<std::string, std::string>;

// Builds Delta's checksum input from already price-sorted full-book levels.
// The raw strings are preserved: do not round-trip through double.
[[nodiscard]] std::string delta_checksum_payload(
    const std::vector<DeltaRawLevel>& asks,
    const std::vector<DeltaRawLevel>& bids,
    std::size_t depth = 10);

[[nodiscard]] std::uint32_t delta_crc32(std::string_view payload) noexcept;
[[nodiscard]] bool delta_checksum_matches(std::string_view payload,
                                          std::uint32_t expected) noexcept;

} // namespace retailmm
