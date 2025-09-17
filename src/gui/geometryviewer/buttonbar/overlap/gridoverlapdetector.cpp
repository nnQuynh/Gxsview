/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "gridoverlapdetector.hpp"

#include "core/geometry/cell/cell.hpp"

GridOverlapDetector::GridOverlapDetector(
        const std::unordered_map<std::string, std::shared_ptr<const geom::Cell>>& cellMap,
        const std::array<double, 6> &range,
        const std::array<int, 3> samples,
        size_t maxRecordingPoints)
    : cellMap_(cellMap), range_(range), maxRecordingPoints_(maxRecordingPoints)
{
    nx = samples[0];
    ny = samples[1];
    nz = samples[2];
    dx = (range_[1] - range_[0])/nx;
    dy = (range_[3] - range_[2])/ny;
    dz = (range_[5] - range_[4])/nz;

}

void GridOverlapDetector::impl_operation(size_t i, int threadNumber, GridOverlapDetector::result_type *thisThreadResult)
{
    (void) threadNumber;
    int xindex = (i%(nx*ny))%nx;
    int yindex = (i%(nx*ny))/ny;
    int zindex = i/(nx*ny);

    // テストする点。
    // この値をそのまま使うと(原点や区切りのいいところで)
    // セル境界に乗りがちなの微妙にずらす
    double offsetX = dx*1e-5;
    double offsetY = dy*1e-5;
    double offsetZ = dz*1e-5;
    math::Point pt{
        range_[0] + (xindex)*dx + offsetX,
        range_[2] + (yindex)*dy + offsetY,
        range_[4] + (zindex)*dz + offsetZ
    };
    auto resultCells = geom::Cell::guessCells(cellMap_, pt);

//    std::string cellNames;
//    for(const auto &c: resultCells) cellNames += " " + c->get()->cellName();
//    mDebug() << "pt====" << pt << "cells===" << cellNames;

    if(resultCells.empty()) {
        thisThreadResult->hasUndefFound = true;
        if(thisThreadResult->undefPoints.size() < maxRecordingPoints_) {
            thisThreadResult->undefPoints.emplace_back(pt);
        }
    } else if(resultCells.size() >= 2) {
        thisThreadResult->ddefCellPairs.emplace((*(resultCells.at(0))).get()->cellName(), (*(resultCells.at(1))).get()->cellName());
        if(thisThreadResult->ddefCellPairs.size() < maxRecordingPoints_) {
            thisThreadResult->ddefPointoAndCells.emplace_back((*(resultCells.at(0))).get()->cellName(), (*(resultCells.at(1))).get()->cellName(), pt);
        }
    }

}

OperationInfo GridOverlapDetector::info()
{
    std::string title = QObject::tr("Progress overlap detection").toStdString();
    std::string operatingText = QObject::tr("Searching undefined/double-defined regions").toStdString();
    std::string cancelingText = QObject::tr("Waiting for the subthreads to finish").toStdString();
    std::string cbuttonLabel = QObject::tr("Cancel").toStdString();
    return OperationInfo(title, operatingText, cancelingText, cbuttonLabel);
}

GridOverlapDetector::result_type GridOverlapDetector::collect(std::vector<GridOverlapDetector::result_type> *resultVec)
{
    assert(!resultVec->empty());
    GridOverlapDetector::result_type result(std::move(resultVec->front()));
    for(size_t i = 1; i < resultVec->size(); ++i) {
        result.merge(std::move(resultVec->at(i)));
    }
    return result;
}
