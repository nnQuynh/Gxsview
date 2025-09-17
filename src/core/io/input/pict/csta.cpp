/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csta.hpp"

#include <cassert>
#include <stdexcept>
#include <unordered_map>
#include "core/utils/string_utils.hpp"

namespace {
const std::unordered_map<inp::pict::FORMAT, std::string> &createFormatStrMap()
{
    using PF = inp::pict::FORMAT;
    static const std::unordered_map<inp::pict::FORMAT, std::string> map {
        {PF::CSTA, "csta" },
        {PF::GSTA, "gsta"},
        {PF::UNDEFINED, "UNDEFINED"}
    };
    return map;
}

const std::unordered_map<std::string, inp::pict::FORMAT> createStrFormatMap()
{
     std::unordered_map<std::string, inp::pict::FORMAT> map;
     for(const auto &p: createFormatStrMap()) {
         map.emplace(p.second, p.first);
     }
     return map;
}

const std::unordered_map<inp::pict::TYPE, std::string> &createTypeStrMap()
{
    using PT = inp::pict::TYPE;
    static const std::unordered_map<inp::pict::TYPE, std::string> map {
        {PT::FREE, "free"},
        {PT::CSV, "csv"},
        {PT::FIXED, "fixed"},
        {PT::UNDEFINED, "UNDEFINED"}
    };
    return map;
}

const std::unordered_map<std::string, inp::pict::TYPE> createStrTypeMap()
{
    std::unordered_map<std::string, inp::pict::TYPE> map;
    for(const auto &p: createTypeStrMap()){
        map.emplace(p.second, p.first);
    }
    return map;
}

const std::unordered_map<inp::pict::GEOM, std::string> &createGeomStrMap()
{
    using GM = inp::pict::GEOM;
    static const std::unordered_map<inp::pict::GEOM, std::string> map {
        {GM::SPHERE, "sphr"},
        {GM::SLAB, "slab"},
        {GM::CYLINDER, "cyls"},
        {GM::UNDEFINED, "UNDEFINED"}
    };
    return map;
}
std::unordered_map<std::string, inp::pict::GEOM> createStrGeomMap()
{
    std::unordered_map<std::string, inp::pict::GEOM> map;
    for(const auto &p: createGeomStrMap()) {
        map.emplace(p.second, p.first);
    }
    return map;
}

}  // end anonymous namespace




std::string inp::pict::formatToString(inp::pict::FORMAT format)
{
    static const std::unordered_map<inp::pict::FORMAT, std::string> map = createFormatStrMap();
    auto it = map.find(format);
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range("PROGRAM_ERROR: Pict format not found in conversion table.");
    }
}
inp::pict::FORMAT inp::pict::stringToFormat(const std::string &str)
{
    static const std::unordered_map<std::string, inp::pict::FORMAT> map = createStrFormatMap();
    auto it = map.find(utils::trimmed(utils::lowerString(str)));
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range(str + " is not a valid PICT FORMAT string");
    }
}


std::string inp::pict::typeToString(inp::pict::TYPE type)
{
    static const std::unordered_map<inp::pict::TYPE, std::string> map = createTypeStrMap();
    auto it = map.find(type);
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range("PROGRAM_ERROR: Pict type not found in conversion table.");
    }
}
inp::pict::TYPE inp::pict::stringToType(const std::string &str)
{
    static const std::unordered_map<std::string, inp::pict::TYPE> map = createStrTypeMap();
    auto it = map.find(utils::trimmed(utils::lowerString(str)));
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range(str + "is not a valid PICT TYPE string");
    }
}


std::string inp::pict::geomToString(inp::pict::GEOM geom)
{
    static const std::unordered_map<inp::pict::GEOM, std::string> map = createGeomStrMap();
    auto it = map.find(geom);
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range("PROGRAM_ERROR: Pict geom not found in conversion table.");
    }
}

inp::pict::GEOM inp::pict::stringToGeom(const std::string &str)
{
    static const std::unordered_map<std::string, inp::pict::GEOM> map = createStrGeomMap();
    auto it = map.find(utils::trimmed(utils::lowerString(str)));
    if(it != map.cend()) {
        return it->second;
    } else {
        throw std::out_of_range(str + "is not a valid PICT GEOM string");
    }
}


size_t inp::pict::getNumGCNTParams(inp::pict::GEOM geom)
{
    static const std::unordered_map <GEOM, size_t> map {
        {GEOM::SPHERE, 1},
        {GEOM::CYLINDER, 2},
        {GEOM::SLAB, 3}
    };
    auto it = map.find(geom);
    if(it == map.cend()) {
        throw std::runtime_error(geomToString(geom) + " is not supported in GCNT");
    } else {
        return it->second;
    }
}

std::tuple<inp::pict::FORMAT, inp::pict::TYPE, bool> inp::pict::getFormatType(const std::string &cstaStr)
{
    using Str = std::string;
    std::string targetStr = utils::trimmed(cstaStr);
    utils::tolower(&targetStr);
   // CSTA行は FORMAT-TYPE-time か FORMAT-time かFORMAT の3形式]
    // TYPE=csvの場合コンマで区切る場合もある様子
    std::vector<std::string> formatParams = utils::splitString("-,", targetStr);
    inp::pict::FORMAT format = inp::pict::stringToFormat(formatParams.front());
    inp::pict::TYPE type = inp::pict::TYPE::UNDEFINED;
    bool isTimeDependent = false;

    if(formatParams.size() == 3) {
        type = inp::pict::stringToType(formatParams.at(1));
        const std::string &timeStr = formatParams.at(2);
        if(timeStr != "time") throw std::runtime_error(Str("3rd parameter of CSTA should be \"time\", str=") + timeStr);
        isTimeDependent = true;
    } else if(formatParams.size() == 2) {
        if(formatParams.at(1) == "time") {
            isTimeDependent = true;
            type = inp::pict::TYPE::FIXED;
        } else {
            type = inp::pict::stringToType(formatParams.at(1));
        }
    } else if(formatParams.size() == 1) {
        type = inp::pict::TYPE::FIXED;
    } else if(formatParams.size() > 3) {
        throw std::runtime_error(Str("Invalid CSTA, str=") + cstaStr);
    }

    assert(format != inp::pict::FORMAT::UNDEFINED);
    assert(type != inp::pict::TYPE::UNDEFINED);
    return std::make_tuple(std::move(format), std::move(type), std::move(isTimeDependent));
}


std::ostream &inp::pict::operator <<(std::ostream &os, const inp::pict::TYPE &type)
{
    return os << typeToString(type);
}

std::ostream &inp::pict::operator <<(std::ostream &os, const inp::pict::FORMAT &format)
{
    return os << formatToString(format);
}

std::ostream &inp::pict::operator <<(std::ostream &os, const inp::pict::GEOM &geom)
{
    return os << geomToString(geom);
}
