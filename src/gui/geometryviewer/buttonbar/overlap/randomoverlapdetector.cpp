/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "randomoverlapdetector.hpp"

#include <sstream>

#include <QTimer>

namespace {

constexpr size_t MAX_DDEF_COUNT = 100;  // 記録するDoubleDef点数の最大数
constexpr size_t MAX_UNDEF_COUNT = 100;  // 記録するUnDefined点数の最大数

constexpr size_t NUMBER_UPDATE_PERIOD = 2000;
constexpr size_t LIMIT = 100;

}  // end anonymous namespace


RandomOverlapDetector::RandomOverlapDetector(unsigned int seed,
                                   const geom::Cell::const_map_type &cellMap,
                                   const std::array<double, 6> &range, size_t maxCount)
    : engine(std::mt19937_64(seed)), rdist(std::uniform_real_distribution<>(0.0, 1.0)),
      cellMap_(cellMap), range_(range), stopFlag_(true), hasUndefFound_(false), maxCount_(maxCount),
      undefCount_(0), ddefCount_(0)
{}

void RandomOverlapDetector::start()
{
    stopFlag_ = false;
    QTimer::singleShot(0, this, &RandomOverlapDetector::run);
}

void RandomOverlapDetector::stop() {stopFlag_ = true;}

void RandomOverlapDetector::run()
{
    if(stopFlag_) QTimer::singleShot(0, this, [=](){emit stopped();});
    // ここで処理
    for(size_t i = 0; i < NUMBER_UPDATE_PERIOD; ++i) {
        math::Point pt{
                    range_[0] + (range_[1] - range_[0])*rdist(engine),
                    range_[2] + (range_[3] - range_[2])*rdist(engine),
                    range_[4] + (range_[5] - range_[4])*rdist(engine)
        };
        auto resultCells = geom::Cell::guessCells(cellMap_, pt);



        if(resultCells.empty()) {
            procUndef(pt);
        } else if(resultCells.size() >= 2) {
            const std::string &cellName1 = (*(resultCells.at(0))).get()->cellName();
            const std::string &cellName2 = (*(resultCells.at(1))).get()->cellName();
            procDdef(cellName1, cellName2, pt);
        } else {
//            std::string cellNames;
//            for(const auto &c: resultCells) cellNames += " " + c->get()->cellName();
//            mDebug() << "pt====" << pt << "cells===" << cellNames;
        }
    }

    emit requestAddNumberK(NUMBER_UPDATE_PERIOD/1000);
    // eventLoopに戻ったら再実行
    QTimer::singleShot(0, this, &RandomOverlapDetector::run);
}


void RandomOverlapDetector::procUndef(const math::Point &pt)
{
    if(!hasUndefFound_) {
        hasUndefFound_ = true;
        emit requestAddUndefItem();
    }
    if(++undefCount_ <= maxCount_) {
        emit requestRecordUndefPoint(pt);
    }
}

void RandomOverlapDetector::procDdef(
        const std::string &cellName1,
        const std::string &cellName2,
        const math::Point &pt)
{
    auto cp = std::make_pair(cellName1, cellName2);
    // std::setはemplace前にfindする必要がない
//    if(ddefCells_.find(cp) == ddefCells_.end()) {
        ddefCells_.emplace(cp);
        emit requestAddDdefItem(cp);
//    }
    if(++ddefCount_ <= maxCount_) {
        emit requestRecordDdefPoint(std::make_tuple(cellName1, cellName2, pt));
    }
}
