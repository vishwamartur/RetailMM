#include "retailmm/quote_engine.hpp"

#include <algorithm>
#include <cmath>

namespace retailmm {
namespace {

double floor_to_tick(double price, double tick) {
    return std::floor(price / tick) * tick;
}

double ceil_to_tick(double price, double tick) {
    return std::ceil(price / tick) * tick;
}

} // namespace

QuoteEngine::QuoteEngine(QuoteConfig config) : config_(config) {}

bool QuoteEngine::calculate(
    const MarketSnapshot& market,
    const Inventory& inventory,
    QuotePair& output) const {

    if (!market.valid || !std::isfinite(market.best_bid) ||
        !std::isfinite(market.best_ask) || market.best_bid <= 0.0 ||
        market.best_ask <= market.best_bid ||
        !std::isfinite(config_.tick_size_inr) || config_.tick_size_inr <= 0.0 ||
        !std::isfinite(config_.order_quantity_btc) ||
        config_.order_quantity_btc <= 0.0 ||
        config_.max_inventory_value_inr <= 0.0) {
        return false;
    }

    const double mid = (market.best_bid + market.best_ask) * 0.5;
    double fair = mid;

    // L1 microprice: the opposite-side queue weights each price.
    if (std::isfinite(market.best_bid_size) &&
        std::isfinite(market.best_ask_size) &&
        market.best_bid_size >= 0.0 && market.best_ask_size >= 0.0 &&
        (market.best_bid_size + market.best_ask_size) > 0.0) {
        fair = (market.best_ask * market.best_bid_size +
                market.best_bid * market.best_ask_size) /
               (market.best_bid_size + market.best_ask_size);
    }

    const double inventory_value = inventory.base_asset_quantity * mid;
    const double inventory_ratio = std::clamp(
        inventory_value / config_.max_inventory_value_inr, -1.0, 1.0);
    const double skew_bps = -inventory_ratio * config_.max_inventory_skew_bps;
    const double center = fair * (1.0 + skew_bps / 10000.0);

    const double cost_floor_bps = 2.0 * (
        config_.maker_fee_bps_per_side +
        config_.adverse_selection_bps_per_side +
        config_.volatility_buffer_bps_per_side);
    const double total_spread_bps = std::max(
        config_.base_spread_bps, cost_floor_bps);

    const double half_spread = total_spread_bps / 20000.0;
    const double raw_bid = center * (1.0 - half_spread);
    const double raw_ask = center * (1.0 + half_spread);
    const double bid = floor_to_tick(raw_bid, config_.tick_size_inr);
    const double ask = ceil_to_tick(raw_ask, config_.tick_size_inr);

    if (!std::isfinite(bid) || !std::isfinite(ask) ||
        bid <= 0.0 || ask <= bid) {
        return false;
    }

    output.fair_value = fair;
    output.quote_center = center;
    output.total_spread_bps = total_spread_bps;
    output.bid = Quote{Side::Buy, bid, config_.order_quantity_btc};
    output.ask = Quote{Side::Sell, ask, config_.order_quantity_btc};
    return true;
}

} // namespace retailmm
