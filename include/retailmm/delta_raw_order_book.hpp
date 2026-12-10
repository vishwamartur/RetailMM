#pragma once
#include "retailmm/delta_checksum.hpp"
#include "retailmm/delta_book_decoder.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <string>
namespace retailmm {
class DeltaRawOrderBook {
public:
    [[nodiscard]] bool apply(const DeltaBookMessage& message, std::string& error);
    void invalidate() noexcept;
    [[nodiscard]] bool is_valid() const noexcept { return valid_; }
    [[nodiscard]] std::int64_t last_update_id() const noexcept { return last_update_id_; }
    [[nodiscard]] std::uint32_t checksum() const noexcept { return checksum_; }
    [[nodiscard]] std::string checksum_payload() const;
private:
    using AskMap = std::map<double, DeltaRawLevel, std::less<double>>;
    using BidMap = std::map<double, DeltaRawLevel, std::greater<double>>;
    AskMap asks_; BidMap bids_;
    std::int64_t last_update_id_{0}; std::uint32_t checksum_{0}; bool valid_{false};
};
} // namespace retailmm
