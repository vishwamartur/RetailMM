#include "retailmm/delta_book_decoder.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <stdexcept>
#include <utility>

namespace retailmm {
namespace {

using Json = nlohmann::json;

double numeric_value(const Json& value) {
    if (value.is_string()) {
        return std::stod(value.get<std::string>());
    }
    if (value.is_number()) {
        return value.get<double>();
    }
    throw std::runtime_error("book level value is not numeric");
}

std::vector<BookLevel> parse_levels(const Json& levels) {
    if (!levels.is_array()) {
        throw std::runtime_error("book side is not an array");
    }
    std::vector<BookLevel> parsed;
    parsed.reserve(levels.size());
    for (const auto& item : levels) {
        if (!item.is_array() || item.size() != 2) {
            throw std::runtime_error("book level must contain [price, size]");
        }
        const double price = numeric_value(item[0]);
        const double quantity = numeric_value(item[1]);
        if (!std::isfinite(price) || !std::isfinite(quantity) ||
            price <= 0.0 || quantity < 0.0) {
            throw std::runtime_error("book level contains invalid price or size");
        }
        parsed.push_back(BookLevel{price, quantity});
    }
    return parsed;
}

} // namespace

DeltaBookDecoder::DeltaBookDecoder(std::string expected_symbol)
    : expected_symbol_(std::move(expected_symbol)) {}

bool DeltaBookDecoder::decode(const std::string& json_text,
                              std::int64_t received_timestamp_ms,
                              DeltaBookMessage& output,
                              std::string& error) const {
    output = DeltaBookMessage{};
    error.clear();

    if (expected_symbol_.empty() || received_timestamp_ms < 0) {
        error = "decoder symbol or local receive timestamp is invalid";
        return false;
    }

    try {
        const Json message = Json::parse(json_text);
        if (!message.is_object()) {
            throw std::runtime_error("websocket message must be a JSON object");
        }

        const auto type = message.value("type", std::string{});
        if (type != "ob_updates") {
            output.kind = DeltaMessageKind::Ignore;
            return true;
        }

        const auto action = message.value("action", std::string{});
        const auto symbol = message.value("sy", message.value("symbol", std::string{}));

        // Delta error payloads use "symbol"; book messages use "sy".
        if (action == "error") {
            if (!symbol.empty() && symbol != expected_symbol_) {
                throw std::runtime_error("error message symbol does not match configured symbol");
            }
            output.kind = DeltaMessageKind::Error;
            output.symbol = symbol;
            output.error = message.value("msg", std::string{"exchange book error"});
            return true;
        }

        if (symbol != expected_symbol_) {
            throw std::runtime_error("message symbol does not match configured symbol");
        }
        output.symbol = symbol;

        if (action != "snapshot" && action != "update") {
            throw std::runtime_error("unknown ob_updates action");
        }
        if (!message.contains("seq") || !message["seq"].is_number_integer()) {
            throw std::runtime_error("missing or invalid sequence number");
        }

        const auto sequence = message["seq"].get<std::int64_t>();
        if (sequence <= 0) {
            throw std::runtime_error("sequence number must be positive");
        }

        const auto bids = parse_levels(message.at("b"));
        const auto asks = parse_levels(message.at("a"));
        if (action == "snapshot") {
            output.kind = DeltaMessageKind::Snapshot;
            output.snapshot = BookSnapshot{
                sequence, received_timestamp_ms, bids, asks
            };
        } else {
            if (sequence <= 1) {
                throw std::runtime_error("update sequence cannot be normalized");
            }
            output.kind = DeltaMessageKind::Update;
            output.delta = BookDelta{
                sequence - 1, sequence, received_timestamp_ms, bids, asks
            };
        }
        return true;
    } catch (const std::exception& ex) {
        error = ex.what();
        output = DeltaBookMessage{};
        return false;
    }
}

std::string DeltaBookDecoder::subscription_message() const {
    Json request = {
        {"type", "subscribe"},
        {"payload", {
            {"channels", Json::array({
                {
                    {"name", "ob_updates"},
                    {"symbols", Json::array({expected_symbol_})}
                }
            })}
        }}
    };
    return request.dump();
}

} // namespace retailmm
