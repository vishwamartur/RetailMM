#include "retailmm/delta_raw_order_book.hpp"
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>
namespace retailmm { namespace {
double key_for(const DeltaRawLevel& level) {
    std::size_t p=0,q=0; const double price=std::stod(level.first,&p), size=std::stod(level.second,&q);
    if(p!=level.first.size()||q!=level.second.size()||!std::isfinite(price)||!std::isfinite(size)||price<=0||size<0)
        throw std::runtime_error("invalid raw book level");
    return price;
}
template<class Map> void apply_side(Map& side,const std::vector<DeltaRawLevel>& changes,bool snapshot) {
    for(const auto& level:changes) { const double key=key_for(level), size=std::stod(level.second);
        if(snapshot&&size==0) throw std::runtime_error("snapshot contains zero-size level");
        if(size==0) side.erase(key); else side.insert_or_assign(key,level);
    }
}
template<class Map> std::vector<DeltaRawLevel> first_levels(const Map& map) {
    std::vector<DeltaRawLevel> out; out.reserve(10);
    for(const auto& item:map) { if(out.size()==10) break; out.push_back(item.second); } return out;
}
}
bool DeltaRawOrderBook::apply(const DeltaBookMessage& m,std::string& error) {
    error.clear();
    try {
        if(m.kind==DeltaMessageKind::Error||m.kind==DeltaMessageKind::Ignore) {
            if(m.kind==DeltaMessageKind::Error) invalidate();
            error="message does not provide a usable book update"; return false;
        }
        auto asks=asks_; auto bids=bids_; auto seq=last_update_id_;
        if(m.kind==DeltaMessageKind::Snapshot) {
            asks.clear(); bids.clear(); apply_side(asks,m.raw_asks,true); apply_side(bids,m.raw_bids,true);
            seq=m.snapshot.update_id;
        } else if(m.kind==DeltaMessageKind::Update) {
            if(!valid_||m.delta.previous_update_id!=last_update_id_||m.delta.update_id!=last_update_id_+1) {
                invalidate(); error="sequence gap; fresh snapshot required"; return false;
            }
            apply_side(asks,m.raw_asks,false); apply_side(bids,m.raw_bids,false); seq=m.delta.update_id;
        } else { invalidate(); error="unsupported message kind"; return false; }
        const auto payload=delta_checksum_payload(first_levels(asks),first_levels(bids));
        if(!delta_checksum_matches(payload,m.checksum)) {
            error = "Delta order-book checksum mismatch: expected " + std::to_string(m.checksum) +
                    ", computed " + std::to_string(delta_crc32(payload)) + ", payload=" + payload;
            invalidate();
            return false;
        }
        asks_=std::move(asks); bids_=std::move(bids); last_update_id_=seq; checksum_=m.checksum; valid_=true; return true;
    } catch(const std::exception& e) { invalidate(); error=e.what(); return false; }
}
void DeltaRawOrderBook::invalidate() noexcept { asks_.clear(); bids_.clear(); last_update_id_=0; checksum_=0; valid_=false; }
std::string DeltaRawOrderBook::checksum_payload() const { return delta_checksum_payload(first_levels(asks_),first_levels(bids_)); }
} // namespace retailmm
