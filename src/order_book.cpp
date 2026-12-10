#include "retailmm/order_book.hpp"

#include <cmath>
#include <iterator>
#include <utility>

namespace retailmm {

OrderBook::OrderBook(std::size_t max_depth)
    : max_depth_(max_depth == 0 ? 1 : max_depth) {}

template <typename Levels>
bool OrderBook::apply_levels(Levels& side,
                             const std::vector<BookLevel>& changes) {
    for (const auto& level : changes) {
        if (!std::isfinite(level.price) || !std::isfinite(level.quantity) ||
            level.price <= 0.0 || level.quantity < 0.0) {
            return false;
        }
        if (level.quantity == 0.0) {
            side.erase(level.price);
        } else {
            side[level.price] = level.quantity;
        }
    }
    while (side.size() > max_depth_) {
        auto worst = std::prev(side.end());
        side.erase(worst);
    }
    return true;
}

bool OrderBook::structurally_valid(const BidLevels& bids,
                                   const AskLevels& asks) const noexcept {
    if (bids.empty() || asks.empty()) return false;
    const auto& [best_bid, bid_size] = *bids.begin();
    const auto& [best_ask, ask_size] = *asks.begin();
    return std::isfinite(best_bid) && std::isfinite(best_ask) &&
           std::isfinite(bid_size) && std::isfinite(ask_size) &&
           best_bid > 0.0 && best_ask > best_bid &&
           bid_size > 0.0 && ask_size > 0.0;
}

bool OrderBook::load_snapshot(const BookSnapshot& snapshot) {
    invalidate();
    if (snapshot.update_id <= 0 || snapshot.received_timestamp_ms < 0 ||
        snapshot.bids.empty() || snapshot.asks.empty()) {
        return false;
    }

    BidLevels bids;
    AskLevels asks;
    if (!apply_levels(bids, snapshot.bids) ||
        !apply_levels(asks, snapshot.asks) ||
        !structurally_valid(bids, asks)) {
        return false;
    }

    bids_ = std::move(bids);
    asks_ = std::move(asks);
    last_update_id_ = snapshot.update_id;
    received_timestamp_ms_ = snapshot.received_timestamp_ms;
    valid_ = true;
    return true;
}

bool OrderBook::apply_delta(const BookDelta& delta) {
    if (!valid_ || delta.update_id != last_update_id_ + 1 ||
        delta.previous_update_id != last_update_id_ ||
        delta.received_timestamp_ms < received_timestamp_ms_) {
        invalidate();
        return false;
    }

    auto bids = bids_;
    auto asks = asks_;
    if (!apply_levels(bids, delta.bids) ||
        !apply_levels(asks, delta.asks) ||
        !structurally_valid(bids, asks)) {
        invalidate();
        return false;
    }

    bids_ = std::move(bids);
    asks_ = std::move(asks);
    last_update_id_ = delta.update_id;
    received_timestamp_ms_ = delta.received_timestamp_ms;
    return true;
}

void OrderBook::invalidate() noexcept {
    valid_ = false;
    bids_.clear();
    asks_.clear();
    last_update_id_ = 0;
    received_timestamp_ms_ = 0;
}

bool OrderBook::is_valid() const noexcept {
    return valid_;
}

std::int64_t OrderBook::last_update_id() const noexcept {
    return last_update_id_;
}

bool OrderBook::is_stale(std::int64_t now_ms,
                         std::int64_t max_age_ms) const noexcept {
    if (!valid_ || now_ms < received_timestamp_ms_ || max_age_ms < 0) {
        return true;
    }
    return now_ms - received_timestamp_ms_ > max_age_ms;
}

bool OrderBook::top(MarketSnapshot& output) const noexcept {
    if (!valid_ || bids_.empty() || asks_.empty()) return false;
    const auto& [bid, bid_size] = *bids_.begin();
    const auto& [ask, ask_size] = *asks_.begin();

    output.best_bid = bid;
    output.best_ask = ask;
    output.best_bid_size = bid_size;
    output.best_ask_size = ask_size;
    output.exchange_timestamp_ms = 0; // Adapter may set exchange event time separately.
    output.received_timestamp_ms = received_timestamp_ms_;
    output.valid = true;
    return true;
}

} // namespace retailmm
