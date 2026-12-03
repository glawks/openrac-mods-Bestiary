// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
namespace spacevoyages {
struct ControlLabels {
    std::array<char,32> cross{{0x10,0}},circle{{0x11,0}},triangle{{0x12,0}},square{{0x13,0}};
    std::array<char,32> select{{'S','E','L','E','C','T',0}},start{{'S','T','A','R','T',0}};
};
}
