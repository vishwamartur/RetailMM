#include "retailmm/delta_raw_order_book.hpp"
#include <cstdlib>
#include <iostream>
namespace { void expect(bool c,const char* m){if(!c){std::cerr<<"FAILED: "<<m<<'\n';std::exit(1);}} }
int main() {
 using namespace retailmm; DeltaBookDecoder decoder("BTC_INR"); DeltaRawOrderBook book; DeltaBookMessage m{}; std::string error;
 const std::string sp="101.00:2.500,102.0:3|100.0:4,99.50:1.25";
 const auto snap=std::string(R"({"type":"ob_updates","action":"snapshot","sy":"BTC_INR","seq":10,"cs":)")+
  std::to_string(delta_crc32(sp))+R"(,"a":[["101.00","2.500"],["102.0","3"]],"b":[["100.0","4"],["99.50","1.25"]]})";
 expect(decoder.decode(snap,100,m,error),"snapshot decode"); expect(book.apply(m,error),"valid snapshot checksum");
 expect(book.is_valid()&&book.last_update_id()==10&&book.checksum_payload()==sp,"snapshot state and raw strings");
 const std::string up="101.00:2.500,101.5:1|100.5:2,99.50:1.25";
 const auto upd=std::string(R"({"type":"ob_updates","action":"update","sy":"BTC_INR","seq":11,"cs":)")+
  std::to_string(delta_crc32(up))+R"(,"a":[["102.0","0"],["101.5","1"]],"b":[["100.0","0"],["100.5","2"]]})";
 expect(decoder.decode(upd,110,m,error),"update decode");
 if (!book.apply(m,error)) { std::cerr << "Update diagnostic: " << error << '\\n'; expect(false,"valid update checksum"); }
 expect(book.last_update_id()==11&&book.checksum_payload()==up,"full sorted book update");
 const std::string bad=R"({"type":"ob_updates","action":"update","sy":"BTC_INR","seq":12,"cs":1,"a":[],"b":[]})";
 expect(decoder.decode(bad,120,m,error),"bad checksum decode"); expect(!book.apply(m,error)&&!book.is_valid(),"checksum mismatch invalidates");
 std::cout<<"All Delta raw order-book tests passed.\n";
}
