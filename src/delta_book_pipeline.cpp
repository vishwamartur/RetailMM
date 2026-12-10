#include "retailmm/delta_book_pipeline.hpp"

namespace retailmm {

DeltaBookPipeline::DeltaBookPipeline(std::size_t strategy_depth)
    : strategy_book_(strategy_depth) {}

bool DeltaBookPipeline::apply(const DeltaBookMessage& message, std::string& error) {
    error.clear();
    if (message.kind == DeltaMessageKind::Ignore) return true;

    if (!raw_book_.apply(message, error)) {
        strategy_book_.invalidate();
        return false;
    }

    bool applied = false;
    if (message.kind == DeltaMessageKind::Snapshot) {
        applied = strategy_book_.load_snapshot(message.snapshot);
    } else if (message.kind == DeltaMessageKind::Update) {
        applied = strategy_book_.apply_delta(message.delta);
    }

    if (!applied) {
        invalidate();
        error = "strategy order book rejected checksum-verified update";
        return false;
    }
    return true;
}

void DeltaBookPipeline::invalidate() noexcept {
    raw_book_.invalidate();
    strategy_book_.invalidate();
}

bool DeltaBookPipeline::is_valid() const noexcept {
    return raw_book_.is_valid() && strategy_book_.is_valid();
}

} // namespace retailmm
