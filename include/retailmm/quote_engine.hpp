#pragma once

#include "retailmm/types.hpp"

namespace retailmm {

struct QuoteConfig {
    double base_spread_bps{30.0};          // Full bid-to-ask spread.
    double maker_fee_bps_per_side{0.0};
    double adverse_selection_bps_per_side{5.0};
    double volatility_buffer_bps_per_side{5.0};
    double max_inventory_skew_bps{20.0};
    double max_inventory_value_inr{4000.0};
    double tick_size_inr{1.0};
    double order_quantity_btc{0.00005};
};

struct QuotePair {
    double fair_value{0.0};
    double quote_center{0.0};
    double total_spread_bps{0.0};
    Quote bid{};
    Quote ask{};
};

class QuoteEngine {
public:
    explicit QuoteEngine(QuoteConfig config);

    [[nodiscard]] bool calculate(
        const MarketSnapshot& market,
        const Inventory& inventory,
        QuotePair& output) const;

private:
    QuoteConfig config_;
};

} // namespace retailmm
