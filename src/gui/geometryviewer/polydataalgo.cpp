/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "polydataalgo.hpp"

#include <stdexcept>
#include <unordered_map>

namespace {
const std::unordered_map<PolyDataAlgo, std::string> &getAlgoMap()
{
    static const std::unordered_map<PolyDataAlgo, std::string> algomap
    {
        {PolyDataAlgo::Auto, "Auto"},
        {PolyDataAlgo::FlyingEdges, "FEdges"},
        {PolyDataAlgo::MarchingCubes, "MCubes"},
    };

    return algomap;
}

} // end anonymous namespace

std::string polyDataAlgoToString(enum PolyDataAlgo algo)
{
    static const std::unordered_map<PolyDataAlgo, std::string> algoMap = getAlgoMap();
    return algoMap.at(algo);
//    auot it = algoMap.find();
//    if(it != algoMap.cend()) {
//        return it->second;
//    } else {
//        throw std::out_of_range()
//    }
}

PolyDataAlgo stringToPolyDataAlgo(const std::string &str)
{
    static const std::unordered_map<PolyDataAlgo, std::string> algoMap = getAlgoMap();
    for(const auto &p: algoMap) {
        if(p.second == str) return p.first;
    }
    throw std::out_of_range(str + " is not a valid PolyDataAlgo");
}
