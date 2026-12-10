#include "retailmm/delta_checksum.hpp"

#include <algorithm>

namespace retailmm {

std::string delta_checksum_payload(const std::vector<DeltaRawLevel>& asks,
                                   const std::vector<DeltaRawLevel>& bids,
                                   std::size_t depth) {
    std::string payload;
    const auto append_side = [&payload, depth](const auto& levels) {
        const auto count = std::min(depth, levels.size());
        for (std::size_t i = 0; i < count; ++i) {
            if (!payload.empty()) payload.push_back(',');
            payload += levels[i].first;
            payload.push_back(':');
            payload += levels[i].second;
        }
    };

    append_side(asks);
    payload.push_back('|');
    append_side(bids);
    return payload;
}

std::uint32_t delta_crc32(std::string_view payload) noexcept {
    std::uint32_t crc = 0xFFFFFFFFU;
    for (const unsigned char byte : payload) {
        crc ^= static_cast<std::uint32_t>(byte);
        for (int bit = 0; bit < 8; ++bit) {
            const std::uint32_t mask = 0U - (crc & 1U);
            crc = (crc >> 1U) ^ (0xEDB88320U & mask);
        }
    }
    return crc ^ 0xFFFFFFFFU;
}

bool delta_checksum_matches(std::string_view payload,
                            std::uint32_t expected) noexcept {
    return delta_crc32(payload) == expected;
}

} // namespace retailmm
