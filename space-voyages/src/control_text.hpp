// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "control_labels.hpp"
#include <string_view>
namespace spacevoyages {
// One expansion path for layout and drawing. Labels are emitted literally:
// a PlayStation token returned by the SDK is never recursively substituted.
template<class Emit>
void control_text(std::string_view text,const ControlLabels& labels,Emit emit){
    for(std::size_t i=0;i<text.size();){
        const char* replacement=nullptr;std::size_t consumed=1;
        switch(static_cast<unsigned char>(text[i])){
        case 0x10:replacement=labels.cross.data();break;
        case 0x11:replacement=labels.circle.data();break;
        case 0x12:replacement=labels.triangle.data();break;
        case 0x13:replacement=labels.square.data();break;
        default:
            if(i==0&&text.substr(0,7)=="SELECT "){replacement=labels.select.data();consumed=6;}
            else if(i==0&&text.substr(0,6)=="START "){replacement=labels.start.data();consumed=5;}
        }
        if(replacement){for(;*replacement;++replacement)emit(static_cast<unsigned char>(*replacement));}
        else emit(static_cast<unsigned char>(text[i]));
        i+=consumed;
    }
}
}
