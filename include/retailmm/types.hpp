#pragma once

#include <cstdint>
#include <string>

namespace retailmm {

struct MarketSnapshot {
    double best_bid{0.0};
    double best_ask{0.0};
    double last_trade{0.0};
    std::int64_t exchange_timestamp_ms{0};
    std::int64_t received_timestamp_ms{0};
    bool valid{false};
    double best_bid_size{0.0};
    double best_ask_size{0.0};
};

struct Inventory {
    double base_asset_quantity{0.0};
    double quote_balance_inr{0.0};
    double marked_value_inr{0.0};
};

enum class Side { Buy, Sell };

struct Quote {
    Side side{Side::Buy};
    double price{0.0};
    double quantity{0.0};
};

struct RiskLimits {
    double max_inventory_value_inr{4000.0};
    double max_single_order_value_inr{500.0};
    double daily_loss_limit_inr{200.0};
    double max_daily_drawdown_pct{1.0};
    std::int64_t market_data_stale_after_ms{1000};
};

struct RiskState {
    double realized_pnl_today_inr{0.0};
    double peak_equity_today_inr{20000.0};
    double current_equity_inr{20000.0};
    std::int64_t now_ms{0};
};

struct RiskDecision {
    bool allowed{false};
    std::string reason;
};

} // namespace retailmm
