#include "retailmm/delta_book_decoder.hpp"
#include <nlohmann/json.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>
namespace retailmm { namespace {
using Json=nlohmann::json;
double numeric(const Json& v) {
    if(v.is_string()) { std::size_t n=0; auto s=v.get<std::string>(); double d=std::stod(s,&n);
        if(n!=s.size()) throw std::runtime_error("invalid numeric string"); return d; }
    if(v.is_number()) return v.get<double>();
    throw std::runtime_error("book value is not numeric");
}
std::string raw(const Json& v) {
    if(v.is_string()) return v.get<std::string>();
    if(v.is_number()) return v.dump();
    throw std::runtime_error("book value must be string or number");
}
std::vector<BookLevel> parse_levels(const Json& a) {
    if(!a.is_array()) throw std::runtime_error("book side is not an array");
    std::vector<BookLevel> out; out.reserve(a.size());
    for(const auto& x:a) {
        if(!x.is_array()||x.size()!=2) throw std::runtime_error("level must be [price,size]");
        double p=numeric(x[0]),q=numeric(x[1]);
        if(!std::isfinite(p)||!std::isfinite(q)||p<=0||q<0) throw std::runtime_error("invalid price or size");
        out.push_back({p,q});
    } return out;
}
std::vector<DeltaRawLevel> parse_raw(const Json& a) {
    std::vector<DeltaRawLevel> out; out.reserve(a.size());
    for(const auto& x:a) { auto p=raw(x.at(0)),q=raw(x.at(1)); (void)numeric(x.at(0)); (void)numeric(x.at(1)); out.emplace_back(p,q); }
    return out;
}
std::uint32_t parse_cs(const Json& v) {
    if (v.is_number_unsigned()) {
        const auto n = v.get<std::uint64_t>();
        if (n > UINT32_MAX) throw std::runtime_error("checksum out of range");
        return static_cast<std::uint32_t>(n);
    }
    if (v.is_number_integer()) {
        const auto n = v.get<std::int64_t>();
        if (n < 0 || static_cast<std::uint64_t>(n) > UINT32_MAX)
            throw std::runtime_error("checksum out of range");
        return static_cast<std::uint32_t>(n);
    }
    throw std::runtime_error("checksum must be unsigned 32-bit integer");
}
} // namespace
DeltaBookDecoder::DeltaBookDecoder(std::string s):expected_symbol_(std::move(s)){}
bool DeltaBookDecoder::decode(const std::string& text,std::int64_t ts,DeltaBookMessage& out,std::string& error) const {
    out=DeltaBookMessage{}; error.clear();
    if(expected_symbol_.empty()||ts<0) { error="invalid symbol or receive timestamp"; return false; }
    try {
        const auto m=Json::parse(text);
        if(!m.is_object()) throw std::runtime_error("message must be object");
        if(m.value("type",std::string{})!="ob_updates") { out.kind=DeltaMessageKind::Ignore; return true; }
        const auto action=m.value("action",std::string{});
        const auto symbol=m.value("sy",m.value("symbol",std::string{}));
        if(action=="error") {
            if(!symbol.empty()&&symbol!=expected_symbol_) throw std::runtime_error("error symbol mismatch");
            out.kind=DeltaMessageKind::Error; out.symbol=symbol;
            out.error=m.value("msg",std::string{"exchange book error"}); return true;
        }
        if(symbol!=expected_symbol_) throw std::runtime_error("symbol mismatch");
        if(action!="snapshot"&&action!="update") throw std::runtime_error("unknown book action");
        if(!m.contains("seq")||!m["seq"].is_number_integer()) throw std::runtime_error("invalid sequence");
        auto seq=m["seq"].get<std::int64_t>(); if(seq<=0) throw std::runtime_error("sequence must be positive");
        if(!m.contains("cs")) throw std::runtime_error("missing checksum");
        auto bids=parse_levels(m.at("b")), asks=parse_levels(m.at("a"));
        out.symbol=symbol; out.raw_bids=parse_raw(m.at("b")); out.raw_asks=parse_raw(m.at("a"));
        out.checksum=parse_cs(m.at("cs"));
        if(action=="snapshot") { out.kind=DeltaMessageKind::Snapshot; out.snapshot={seq,ts,bids,asks}; }
        else {
            if(seq<=1) throw std::runtime_error("update sequence cannot be normalized");
            out.kind=DeltaMessageKind::Update; out.delta={seq-1,seq,ts,bids,asks};
        } return true;
    } catch(const std::exception& e) { error=e.what(); out=DeltaBookMessage{}; return false; }
}
std::string DeltaBookDecoder::subscription_message() const {
    Json request={{"type","subscribe"},{"payload",{{"channels",Json::array({{{"name","ob_updates"},{"symbols",Json::array({expected_symbol_})}}})}}}};
    return request.dump();
}
} // namespace retailmm
