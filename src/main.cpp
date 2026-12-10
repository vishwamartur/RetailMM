#include "retailmm/risk_manager.hpp"

#include <iostream>

int main() {
    using namespace retailmm;

    std::cout << "RetailMM v0.1.0 - PAPER MODE ONLY\n";
    std::cout << "Live exchange connectivity and order submission are disabled.\n";

    RiskLimits limits{};
    RiskManager risk(limits);

    // Synthetic snapshot for a local smoke demonstration only.
    const MarketSnapshot market{
        .best_bid = 9000000.0,
        .best_ask = 9001000.0,
        .last_trade = 9000500.0,
        .exchange_timestamp_ms = 10000,
        .received_timestamp_ms = 10000,
        .valid = true
    };
    const Inventory inventory{
        .base_asset_quantity = 0.0001,
        .quote_balance_inr = 19000.0,
        .marked_value_inr = 900.0
    };
    const Quote quote{Side::Buy, 9000000.0, 0.00001};
    const RiskState state{
        .realized_pnl_today_inr = 0.0,
        .peak_equity_today_inr = 20000.0,
        .current_equity_inr = 20000.0,
        .now_ms = 10000
    };

    const auto decision = risk.can_quote(market, inventory, quote, state);
    std::cout << "Synthetic quote risk check: "
              << (decision.allowed ? "ALLOW" : "BLOCK")
              << " - " << decision.reason << '\n';
    return decision.allowed ? 0 : 1;
}
