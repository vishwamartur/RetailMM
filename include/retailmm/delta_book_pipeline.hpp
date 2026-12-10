#pragma once

#include "retailmm/delta_book_decoder.hpp"
#include "retailmm/delta_raw_order_book.hpp"
#include "retailmm/order_book.hpp"

#include <cstddef>
#include <string>

namespace retailmm {

// Publishes strategy-facing levels only after the exchange's raw checksum passes.
class DeltaBookPipeline {
public:
    explicit DeltaBookPipeline(std::size_t strategy_depth = 50);

    // Ignore messages are harmless and return true. Any unusable book message
    // invalidates both mirrors so callers cannot quote from uncertain state.
    [[nodiscard]] bool apply(const DeltaBookMessage& message, std::string& error);
    void invalidate() noexcept;

    [[nodiscard]] bool is_valid() const noexcept;
    [[nodiscard]] const OrderBook& strategy_book() const noexcept { return strategy_book_; }
    [[nodiscard]] const DeltaRawOrderBook& raw_book() const noexcept { return raw_book_; }

private:
    DeltaRawOrderBook raw_book_;
    OrderBook strategy_book_;
};

} // namespace retailmm
