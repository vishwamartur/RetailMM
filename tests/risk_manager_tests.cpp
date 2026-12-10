#include "retailmm/risk_manager.hpp"

#include <cstdlib>
#include <iostream>

namespace {
void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}
}

int main() {
    using namespace retailmm;

    RiskLimits limits{};
    RiskManager manager(limits);
    MarketSnapshot market{100.0, 101.0, 100.5, 1000, 1000, true};
    Inventory inventory{0.0, 20000.0, 0.0};
    RiskState state{0.0, 20000.0, 20000.0, 1000};

    auto valid = manager.can_quote(market, inventory, Quote{Side::Buy, 100.0, 1.0}, state);
    expect(valid.allowed, "valid quote should pass");

    auto oversized = manager.can_quote(
        market, inventory, Quote{Side::Buy, 100.0, 6.0}, state);
    expect(!oversized.allowed, "oversized quote should be blocked");

    auto stale_market = market;
    stale_market.received_timestamp_ms = 0;
    state.now_ms = 5000;
    auto stale = manager.can_quote(
        stale_market, inventory, Quote{Side::Buy, 100.0, 1.0}, state);
    expect(!stale.allowed, "stale market data should be blocked");

    state.now_ms = 1000;
    state.realized_pnl_today_inr = -200.0;
    auto loss_limited = manager.can_quote(
        market, inventory, Quote{Side::Buy, 100.0, 1.0}, state);
    expect(!loss_limited.allowed, "daily loss limit should block quotes");

    std::cout << "All risk manager tests passed.\n";
    return 0;
}
