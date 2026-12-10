#include "retailmm/order_book.hpp"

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

    OrderBook book(10);
    BookSnapshot snapshot{
        100, 1000,
        {{100.0, 2.0}, {99.0, 3.0}},
        {{101.0, 4.0}, {102.0, 5.0}}
    };
    expect(book.load_snapshot(snapshot), "valid snapshot should load");
    expect(book.is_valid(), "book should be valid after snapshot");
    expect(book.last_update_id() == 100, "snapshot update ID should be stored");

    MarketSnapshot top{};
    expect(book.top(top), "valid book should expose top of book");
    expect(top.best_bid == 100.0 && top.best_ask == 101.0,
           "best bid and ask should be correct");
    expect(top.best_bid_size == 2.0 && top.best_ask_size == 4.0,
           "top level quantities should be correct");

    BookDelta delta{100, 101, 1010, {{100.0, 0.0}, {100.5, 1.5}}, {{101.0, 0.0}, {101.5, 2.0}}};
    expect(book.apply_delta(delta), "contiguous delta should apply");
    expect(book.top(top), "book should remain valid after delta");
    expect(top.best_bid == 100.5 && top.best_ask == 101.5,
           "price-level updates and deletes should apply");
    expect(!book.is_stale(1500, 1000), "fresh book should not be stale");
    expect(book.is_stale(2500, 1000), "old book should be stale");

    BookDelta gap{99, 102, 1020, {{100.6, 1.0}}, {}};
    expect(!book.apply_delta(gap), "sequence gap should be rejected");
    expect(!book.is_valid(), "book must invalidate after sequence gap");
    expect(!book.top(top), "invalid book must not expose top of book");

    BookSnapshot crossed{
        200, 2000, {{105.0, 1.0}}, {{104.0, 1.0}}
    };
    expect(!book.load_snapshot(crossed), "crossed snapshot should be rejected");
    expect(!book.is_valid(), "invalid snapshot must leave book invalid");

    BookSnapshot clean{
        300, 3000, {{100.0, 1.0}}, {{101.0, 1.0}}
    };
    expect(book.load_snapshot(clean), "fresh snapshot should recover book");

    BookDelta bad_level{300, 301, 3010, {{100.5, -1.0}}, {}};
    expect(!book.apply_delta(bad_level), "negative size must be rejected");
    expect(!book.is_valid(), "bad level must invalidate book");

    std::cout << "All order book tests passed.\n";
    return 0;
}
