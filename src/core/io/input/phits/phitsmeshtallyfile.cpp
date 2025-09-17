/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "phitsmeshtallyfile.hpp"

#include <unordered_map>
namespace {

const std::unordered_map<std::string, inp::phits::AXISTYPE> &strAxisMap()
{
    static const std::unordered_map<std::string, inp::phits::AXISTYPE> saMap{
        {"unkown", inp::phits::AXISTYPE::UNKNOWN},
        {"x", inp::phits::AXISTYPE::X},
        {"y", inp::phits::AXISTYPE::Y},
        {"z", inp::phits::AXISTYPE::Z},
        {"r", inp::phits::AXISTYPE::R},
        {"t", inp::phits::AXISTYPE::T},
        {"eng", inp::phits::AXISTYPE::ENG},
        {"reg", inp::phits::AXISTYPE::REG},
        {"xy", inp::phits::AXISTYPE::XY},
        {"yx", inp::phits::AXISTYPE::XY},
        {"yz", inp::phits::AXISTYPE::YZ},
        {"zy", inp::phits::AXISTYPE::YZ},
        {"xz", inp::phits::AXISTYPE::ZX},
        {"zx", inp::phits::AXISTYPE::ZX},
        {"rz", inp::phits::AXISTYPE::RZ},
        {"zr", inp::phits::AXISTYPE::RZ},
        {"cos", inp::phits::AXISTYPE::COS},
        {"the", inp::phits::AXISTYPE::THE},
        {"mass", inp::phits::AXISTYPE::MASS},
        {"charge", inp::phits::AXISTYPE::CHARGE},
        {"chart", inp::phits::AXISTYPE::CHART},
        {"dchain", inp::phits::AXISTYPE::DCHAIN},
        {"let", inp::phits::AXISTYPE::LET},
        {"t-eng", inp::phits::AXISTYPE::TENG},
        {"eng-t", inp::phits::AXISTYPE::ENGT},
        {"t-e1", inp::phits::AXISTYPE::TE1},
        {"e1-t", inp::phits::AXISTYPE::E1T},
        {"t-e2", inp::phits::AXISTYPE::TE2},
        {"e2-t", inp::phits::AXISTYPE::E2T},
        {"e12", inp::phits::AXISTYPE::E12},
        {"e21", inp::phits::AXISTYPE::E21}
    };
    return saMap;
}

}  // end anonymous namespace


inp::phits::AXISTYPE inp::phits::strToAxis(const std::string &axisStr)
{

    auto it = strAxisMap().find(axisStr);
    return (it == strAxisMap().end()) ? inp::phits::AXISTYPE::UNKNOWN : it->second;
}

std::string inp::phits::axisToStr(inp::phits::AXISTYPE axis)
{
    for(auto it = strAxisMap().cbegin(); it != strAxisMap().cend(); ++it) {
        if(it->second == axis) return it->first;
    }
    return "unknown";
}

const std::pair<std::string, std::regex> &inp::phits::tallyNameReg()
{
    constexpr char regchars[] = R"(title *= *([-+.0-9a-zA-Z \]\[]+) *$)";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}

const std::pair<std::string, std::regex> &inp::phits::tallyMeshTypeReg()
{
    constexpr char regchars[] = R"( *mesh *= *([-a-zA-Z]+))";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}

const std::pair<std::string, std::regex> &inp::phits::tallyAxisReg()
{
    constexpr char regchars[] = R"( *axis *= *(x|y|z|r|t|eng|reg|xy|yz|xz|rz|cos|the|mass|charge|chart|dchain|let|t-eng|eng-t|t-e1|e1-t|t-e2|e2-t|e12|e21)( |#|$))";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}

const std::pair<std::string, std::regex> &inp::phits::tallyHeadingReg()
{
    constexpr char regchars[] = R"( *hc: *(.+) *; *(.+) *;)";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}



