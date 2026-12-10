#include "retailmm/risk_manager.hpp"

#include <cmath>
#include <string>

namespace retailmm {

RiskManager::RiskManager(RiskLimits limits) : limits_(limits) {}

RiskDecision RiskManager::can_quote(
    const MarketSnapshot& market,
    const Inventory& inventory,
    const Quote& quote,
    const RiskState& state) const {

    if (!market.valid) return {false, "market snapshot is invalid"};
    if (market.best_bid <= 0.0 || market.best_ask <= 0.0 ||
        market.best_bid >= market.best_ask) {
        return {false, "invalid or crossed best bid/ask"};
    }
    if (state.now_ms < market.received_timestamp_ms ||
        state.now_ms - market.received_timestamp_ms > limits_.market_data_stale_after_ms) {
        return {false, "market data is stale or timestamp is invalid"};
    }
    if (!std::isfinite(quote.price) || !std::isfinite(quote.quantity) ||
        quote.price <= 0.0 || quote.quantity <= 0.0) {
        return {false, "quote price and quantity must be finite and positive"};
    }

    const double order_value = quote.price * quote.quantity;
    if (order_value > limits_.max_single_order_value_inr) {
        return {false, "single-order notional limit exceeded"};
    }
    if (state.realized_pnl_today_inr <= -limits_.daily_loss_limit_inr) {
        return {false, "daily realized-loss limit reached"};
    }
    if (state.peak_equity_today_inr > 0.0) {
        const double drawdown_pct =
            (state.peak_equity_today_inr - state.current_equity_inr) /
            state.peak_equity_today_inr * 100.0;
        if (drawdown_pct >= limits_.max_daily_drawdown_pct) {
            return {false, "daily drawdown limit reached"};
        }
    }

    const double projected_inventory_value =
        inventory.base_asset_quantity * market.best_ask;
    const double signed_order_value =
        quote.side == Side::Buy ? order_value : -order_value;
    const double projected_after_quote =
        projected_inventory_value + signed_order_value;

    if (quote.side == Side::Buy &&
        projected_after_quote > limits_.max_inventory_value_inr) {
        return {false, "maximum long inventory limit would be exceeded"};
    }
    if (quote.side == Side::Sell && projected_after_quote < 0.0) {
        return {false, "sell quote would create a short position"};
    }

    return {true, "risk checks passed"};
}

} // namespace retailmm
