#pragma once
#include "raith.h"
namespace CrowPanelTouch {
constexpr int W=800,H=480;
constexpr unsigned max_points=5;
inline unsigned le16(const uint8_t* p) {return unsigned(p[0])|(unsigned(p[1])<<8);}
inline int mapped(unsigned raw,int size) {
    // Physical V2.0 acceptance: raw X/Y already follow display axes.
    return raw>=unsigned(size)?size-1:int(raw);
}
// Decode complete GT911 report; invalid reports do not mutate contacts.
inline bool decode(Contacts& out,const uint8_t* data,unsigned count) {
    if(count>max_points||(!data&&count))return false;
    Contacts next;
    unsigned seen=0;
    for(unsigned i=0;i<count;++i){
        const auto* p=data+i*8;
        const unsigned id=p[0]&15u,x=le16(p+1),y=le16(p+3);
        if((seen&(1u<<id))||x>unsigned(W)||y>unsigned(H))return false;
        seen|=1u<<id;
        next.update(id,mapped(x,W),mapped(y,H),true);
    }
    out=next;
    return true;
}
}
