#pragma once

#include "retailmm/types.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace retailmm {

// Exchange-specific JSON messages must be normalized into these structures.
// A delta is accepted only when previous_update_id matches the current book ID.
struct BookLevel {
    double price{0.0};
    double quantity{0.0}; // Zero quantity removes the price level.
};

struct BookSnapshot {
    std::int64_t update_id{0};
    std::int64_t received_timestamp_ms{0};
    std::vector<BookLevel> bids;
    std::vector<BookLevel> asks;
};

struct BookDelta {
    std::int64_t previous_update_id{0};
    std::int64_t update_id{0};
    std::int64_t received_timestamp_ms{0};
    std::vector<BookLevel> bids;
    std::vector<BookLevel> asks;
};

class OrderBook {
public:
    explicit OrderBook(std::size_t max_depth = 50);

    // Replaces the entire local book. Invalid snapshots leave the book invalid.
    [[nodiscard]] bool load_snapshot(const BookSnapshot& snapshot);

    // Applies an update atomically. Any sequence or data uncertainty invalidates
    // the local book; the caller must request a fresh exchange snapshot.
    [[nodiscard]] bool apply_delta(const BookDelta& delta);

    void invalidate() noexcept;
    [[nodiscard]] bool is_valid() const noexcept;
    [[nodiscard]] std::int64_t last_update_id() const noexcept;
    [[nodiscard]] bool is_stale(std::int64_t now_ms,
                                std::int64_t max_age_ms) const noexcept;
    [[nodiscard]] bool top(MarketSnapshot& output) const noexcept;

private:
    using BidLevels = std::map<double, double, std::greater<double>>;
    using AskLevels = std::map<double, double, std::less<double>>;

    template <typename Levels>
    [[nodiscard]] bool apply_levels(Levels& side,
                                    const std::vector<BookLevel>& changes);
    [[nodiscard]] bool structurally_valid(const BidLevels& bids,
                                           const AskLevels& asks) const noexcept;

    std::size_t max_depth_;
    BidLevels bids_;
    AskLevels asks_;
    std::int64_t last_update_id_{0};
    std::int64_t received_timestamp_ms_{0};
    bool valid_{false};
};

} // namespace retailmm
