/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "patricletrackformat.hpp"

#include <stdexcept>
#include <unordered_map>

namespace {

const std::unordered_map<inp::ptrack::FORMAT, std::string> &formatStringMap()
{
    static const std::unordered_map<inp::ptrack::FORMAT, std::string> map{
        {inp::ptrack::FORMAT::PICT, "pict"}
    };
    return map;
}

std::unordered_map<std::string, inp::ptrack::FORMAT> createStringFormatMap()
{
    std::unordered_map<std::string, inp::ptrack::FORMAT> map;
    for(const auto &p: formatStringMap()) {
        map.emplace(p.second, p.first);
    }
    return map;
}


//std::vector<inp::ptrack::FORMAT> createFormatList()
//{
//    std::vector<inp::ptrack::FORMAT> vec;
//    for(const auto &p: formatStringMap()) vec.push_back(p.first);
//    return vec;
//}
std::vector<std::string> createFormatStringList()
{
    std::vector<std::string> vec;
    for(const auto &p: formatStringMap()) vec.push_back(p.second);
    return vec;
}


}  // end anonymous namespace


std::string inp::ptrack::suffix(FORMAT format)
{
    static const std::unordered_map<inp::ptrack::FORMAT, std::string> map
    {
        {inp::ptrack::FORMAT::PICT, "pic"}
    };

    auto it = map.find(format);
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range(std::string("PROGRAM_ERROR: conversion from ")
                                 + formatToString(format)
                                 + " to suffix not implemented.");
    }
}

std::string inp::ptrack::formatToString(inp::ptrack::FORMAT format)
{
    static const std::unordered_map<inp::ptrack::FORMAT, std::string> map = formatStringMap();
    auto it = map.find(format);
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range("PROGRAM_ERROR: conversion from format to string implemented.");
    }
}




const std::vector<std::string> &inp::ptrack::formatStringList()
{
    static const std::vector formats = createFormatStringList();
    return formats;
}

inp::ptrack::FORMAT inp::ptrack::stringToFormat(const std::string &str)
{
    static const std::unordered_map<std::string, inp::ptrack::FORMAT> map = createStringFormatMap();
    auto it = map.find(str);
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range(str + " is not valid format string");
    }
}
