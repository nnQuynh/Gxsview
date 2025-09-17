/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "invalidcellsdata.hpp"

#include <algorithm>

namespace {
template <class T>
void appendVector(std::vector<T>* v1, std::vector<T>*v2)
{
    v1->insert(v1->end(), std::make_move_iterator(v2->begin()), std::make_move_iterator(v2->end()));
}

}  // end anonymous namespace

InvalidCellsData::InvalidCellsData()
    : hasUndefFound(false)
{

}

void InvalidCellsData::merge(InvalidCellsData &&icdata)
{
    hasUndefFound = hasUndefFound || icdata.hasUndefFound;
    appendVector(&undefPoints, &icdata.undefPoints);
    for(auto &&cellPair: icdata.ddefCellPairs) {
        ddefCellPairs.emplace(cellPair);
    }
    appendVector(&ddefPointoAndCells, &icdata.ddefPointoAndCells);
}



std::ostream &operator<<(std::ostream &os, const InvalidCellsData &icdata)
{
    os << "haveUndefined === " << icdata.hasUndefFound << std::endl;

    os << "undefined points === {";
    for(const auto &pt: icdata.undefPoints) os << "{" << pt.x() << ", " << pt.y() << ", " << pt.z() << "} ";
    os <<"}" << std::endl;

    os << "double-defined cells ==={";
    for(const auto &p: icdata.ddefCellPairs) os <<"{" << p.first << " AND " << p.second << "}";
    os << "}" << std::endl;

    os << "double-defined points ==={";
    for(const auto &tp: icdata.ddefPointoAndCells) {
        os << "{" << std::get<0>(tp) << " AND " << std::get<1>(tp) << " pt = " <<  std::get<2>(tp) << "}";
    }
    os << "}" << std::endl;

    return os;
}
