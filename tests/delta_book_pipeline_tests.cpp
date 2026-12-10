#include "retailmm/delta_book_pipeline.hpp"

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
    DeltaBookPipeline pipeline;
    DeltaBookMessage message{};
    std::string error;

    const std::string payload = "101.0:2|100.0:3";
    const std::string snapshot =
        std::string(R"({"type":"ob_updates","action":"snapshot","sy":"BTC_INR","seq":7,"cs":)") +
        std::to_string(delta_crc32(payload)) +
        R"(,"a":[["101.0","2"]],"b":[["100.0","3"]]})";
    expect(decoder.decode(snapshot, 100, message, error), "decode valid snapshot");
    expect(pipeline.apply(message, error), "publish checksum-verified snapshot");
    expect(pipeline.is_valid(), "both books valid after snapshot");

    MarketSnapshot top{};
    expect(pipeline.strategy_book().top(top), "strategy top available");
    expect(top.best_bid == 100.0 && top.best_ask == 101.0,
           "strategy top matches verified raw book");

    const std::string invalid =
        R"({"type":"ob_updates","action":"update","sy":"BTC_INR","seq":8,"cs":123,"a":[],"b":[]})";
    expect(decoder.decode(invalid, 110, message, error), "decode bad-checksum update");
    expect(!pipeline.apply(message, error), "reject bad checksum update");
    expect(!pipeline.is_valid(), "invalidate both books after checksum failure");
    expect(!pipeline.strategy_book().top(top), "strategy cannot read uncertain book");

    std::cout << "All Delta book pipeline tests passed.\n";
}
