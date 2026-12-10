#include "retailmm/quote_engine.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {
void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\\n';
        std::exit(1);
    }
}
}

int main() {
    using namespace retailmm;

    QuoteConfig config{};
    config.tick_size_inr = 1.0;
    config.order_quantity_btc = 0.00005;
    QuoteEngine engine(config);

    MarketSnapshot market{10000000.0, 10001000.0, 10000500.0, 1000, 1000, true};
    market.best_bid_size = 2.0;
    market.best_ask_size = 1.0;

    QuotePair flat{};
    expect(engine.calculate(market, Inventory{}, flat),
           "valid book should produce quotes");
    expect(flat.bid.price < market.best_bid,
           "bid should be below current best bid with positive spread");
    expect(flat.ask.price > market.best_ask,
           "ask should be above current best ask with positive spread");
    expect(flat.ask.price > flat.bid.price,
           "ask must remain above bid");

    Inventory long_inventory{};
    long_inventory.base_asset_quantity = 0.0003;
    QuotePair skewed{};
    expect(engine.calculate(market, long_inventory, skewed),
           "long inventory should still produce a quote pair");
    expect(skewed.quote_center < flat.quote_center,
           "long inventory should skew quote center downward");

    QuoteConfig expensive{};
    expensive.base_spread_bps = 10.0;
    expensive.maker_fee_bps_per_side = 5.0;
    expensive.adverse_selection_bps_per_side = 4.0;
    expensive.volatility_buffer_bps_per_side = 3.0;
    QuoteEngine cost_aware(expensive);
    QuotePair cost_pair{};
    expect(cost_aware.calculate(market, Inventory{}, cost_pair),
           "cost-aware quote should calculate");
    expect(cost_pair.total_spread_bps >= 24.0,
           "spread must cover two-sided costs and buffers");

    MarketSnapshot crossed = market;
    crossed.best_ask = crossed.best_bid;
    QuotePair rejected{};
    expect(!engine.calculate(crossed, Inventory{}, rejected),
           "crossed book must be rejected");

    std::cout << "All quote engine tests passed.\\n";
    return 0;
}
