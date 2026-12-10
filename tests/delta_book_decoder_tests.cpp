#include "retailmm/delta_book_decoder.hpp"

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

    DeltaBookDecoder decoder("BTC_INR");
    const auto subscription = decoder.subscription_message();
    expect(subscription.find("ob_updates") != std::string::npos,
           "subscription must request ob_updates");
    expect(subscription.find("BTC_INR") != std::string::npos,
           "subscription must use configured spot symbol");

    const std::string snapshot_json =
        R"({"type":"ob_updates","action":"snapshot","sy":"BTC_INR","seq":6199,"ts":1671140718980723,"cs":3751341667,"a":[["101.0","4"]],"b":[["100.0","2"]]})";
    DeltaBookMessage decoded{};
    std::string error;
    expect(decoder.decode(snapshot_json, 1000, decoded, error),
           "valid snapshot JSON should decode");
    expect(decoded.kind == DeltaMessageKind::Snapshot,
           "snapshot action should map to snapshot event");
    expect(decoded.snapshot.update_id == 6199,
           "exchange sequence should become snapshot update ID");
    expect(decoded.snapshot.received_timestamp_ms == 1000,
           "local receive timestamp should be retained");

    OrderBook book;
    expect(book.load_snapshot(decoded.snapshot),
           "decoded snapshot should load into order book");

    const std::string update_json =
        R"({"type":"ob_updates","action":"update","sy":"BTC_INR","seq":6200,"ts":1671140769059031,"cs":1433189561,"a":[["101.0","0"],["101.5","3"]],"b":[["100.5","1"]]})";
    expect(decoder.decode(update_json, 1010, decoded, error),
           "valid update JSON should decode");
    expect(decoded.kind == DeltaMessageKind::Update,
           "update action should map to delta event");
    expect(decoded.delta.previous_update_id == 6199 &&
           decoded.delta.update_id == 6200,
           "sequence should normalize to contiguous internal IDs");
    expect(book.apply_delta(decoded.delta),
           "decoded contiguous update should apply");

    MarketSnapshot top{};
    expect(book.top(top), "updated book should expose top");
    expect(top.best_bid == 100.5 && top.best_ask == 101.5,
           "decoded levels should update both book sides");

    const std::string wrong_symbol =
        R"({"type":"ob_updates","action":"snapshot","sy":"BTCUSD","seq":1,"a":[["101","1"]],"b":[["100","1"]]})";
    expect(!decoder.decode(wrong_symbol, 1020, decoded, error),
           "wrong symbol must be rejected");

    const std::string bad_level =
        R"({"type":"ob_updates","action":"snapshot","sy":"BTC_INR","seq":2,"a":[["101","-1"]],"b":[["100","1"]]})";
    expect(!decoder.decode(bad_level, 1020, decoded, error),
           "negative level size must be rejected");

    const std::string exchange_error =
        R"({"type":"ob_updates","action":"error","symbol":"BTC_INR","msg":"snapshot failed"})";
    expect(decoder.decode(exchange_error, 1020, decoded, error),
           "exchange error event should decode");
    expect(decoded.kind == DeltaMessageKind::Error,
           "exchange error should be surfaced to caller");

    const std::string heartbeat = R"({"type":"heartbeat"})";
    expect(decoder.decode(heartbeat, 1020, decoded, error),
           "unrelated heartbeat should be ignored");
    expect(decoded.kind == DeltaMessageKind::Ignore,
           "heartbeat should not become a book update");

    std::cout << "All Delta decoder tests passed.\n";
    return 0;
}
