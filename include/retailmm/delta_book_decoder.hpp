#pragma once

#include "retailmm/order_book.hpp"

#include <cstdint>
#include <string>

namespace retailmm {

enum class DeltaMessageKind { Ignore, Snapshot, Update, Error };

struct DeltaBookMessage {
    DeltaMessageKind kind{DeltaMessageKind::Ignore};
    std::string symbol;
    BookSnapshot snapshot;
    BookDelta delta;
    std::string error;
};

// Decodes Delta's public ob_updates JSON protocol. received_timestamp_ms must
// come from the local monotonic clock, not the exchange wall-clock timestamp.
class DeltaBookDecoder {
public:
    explicit DeltaBookDecoder(std::string expected_symbol);

    [[nodiscard]] bool decode(const std::string& json_text,
                              std::int64_t received_timestamp_ms,
                              DeltaBookMessage& output,
                              std::string& error) const;

    [[nodiscard]] std::string subscription_message() const;

private:
    std::string expected_symbol_;
};

} // namespace retailmm
