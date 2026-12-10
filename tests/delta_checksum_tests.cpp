#include "retailmm/delta_checksum.hpp"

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

    expect(delta_crc32("123456789") == 0xCBF43926U,
           "CRC32 must match the standard IEEE check vector");

    const std::vector<DeltaRawLevel> asks{
        {"101.00", "2.500"}, {"102.0", "3"}
    };
    const std::vector<DeltaRawLevel> bids{
        {"100.0", "4"}, {"99.50", "1.25"}
    };
    const auto payload = delta_checksum_payload(asks, bids);
    expect(payload == "101.00:2.500,102.0:3|100.0:4,99.50:1.25",
           "checksum payload must preserve raw decimal formatting");
    expect(delta_checksum_matches(payload, delta_crc32(payload)),
           "matching checksum should verify");
    expect(!delta_checksum_matches(payload, delta_crc32(payload) ^ 1U),
           "mismatched checksum should fail");

    std::cout << "All Delta checksum tests passed.\n";
    return 0;
}
