/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "invalidpointswriter.hpp"

#include <iostream>
#include <fstream>
#include <iomanip>
#include "core/utils/system_utils.hpp"

InvalidPointsWriter::InvalidPointsWriter() {}

void InvalidPointsWriter::operator()(const std::vector<std::tuple<std::string, std::string, math::Point> > &doubleDefinedPoints,
                                     const std::vector<math::Point> &undefinedPoints)
{
    if(doubleDefinedPoints.empty() && undefinedPoints.empty()) return;
    const size_t MIN_WID = 10;
    const size_t NUM_WID = 7; // 数値の表示幅
#ifdef CREATE_PHITSVIEW
    std::ofstream ofs(utils::utf8ToSystemEncoding("phig3d_geo.out").c_str());
#else
    std::ofstream ofs(utils::utf8ToSystemEncoding("geometry_error.out").c_str());
#endif
    ofs << "Overlapped Cell names,  x, y, z  coodinates" << std::endl;
    if(!doubleDefinedPoints.empty()) {
        for(const auto & tup: doubleDefinedPoints) {
            const std::string &cell1 = std::get<0>(tup);
            const std::string &cell2 = std::get<1>(tup);
            const math::Point &pt = std::get<2>(tup);
            size_t wid1 = std::max(size_t(MIN_WID), cell1.size());
            size_t wid2 = std::max(size_t(MIN_WID), cell2.size());
            ofs << std::setw(wid1) << cell1 << " " << std::setw(wid2) << cell2 << " "
                << std::setw(NUM_WID) << pt.x() << " " << std::setw(NUM_WID) << pt.y()
                << " " << std::setw(NUM_WID) << pt.z() << std::endl;
        }
    }
    if(!undefinedPoints.empty()) {
        for(const auto & pt: undefinedPoints) {
            ofs << std::setw(MIN_WID) << "N/A" << " " << std::setw(MIN_WID) << "N/A" << " "
                << std::setw(NUM_WID) << pt.x() << " " << std::setw(NUM_WID) << pt.y()
                << " " << std::setw(NUM_WID) << pt.z() << std::endl;
        }
    }

}
