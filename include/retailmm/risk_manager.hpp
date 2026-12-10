#pragma once

#include "retailmm/types.hpp"

namespace retailmm {

class RiskManager {
public:
    explicit RiskManager(RiskLimits limits);

    [[nodiscard]] RiskDecision can_quote(
        const MarketSnapshot& market,
        const Inventory& inventory,
        const Quote& quote,
        const RiskState& state) const;

private:
    RiskLimits limits_;
};

} // namespace retailmm
