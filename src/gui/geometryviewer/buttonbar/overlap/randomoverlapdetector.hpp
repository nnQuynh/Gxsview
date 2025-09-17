/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef RANDOMOVERLAPDETECTOR_HPP
#define RANDOMOVERLAPDETECTOR_HPP

#include <array>
#include <random>
#include <tuple>
#include <utility>
#include <QObject>
#include "core/geometry/cell/cell.hpp"
#include "core/math/nvector.hpp"
#include "gui/geometryviewer/buttonbar/overlap/invalidcellsdata.hpp"



class RandomOverlapDetector: public QObject
{
    Q_OBJECT
public:
    RandomOverlapDetector(
            unsigned int seed,
            const geom::Cell::const_map_type &cellMap,
            const std::array<double, 6> &range,
            size_t maxCount
            );

public slots:
    void start();
    void stop();


signals:
    void stopped();
    void requestAddUndefItem();                 // itemNameのitemをtableWidgetに追加するように要求
    void requestRecordUndefPoint(math::Point);  // undef発生点を記録するように要求する
    void requestAddDdefItem(std::pair<std::string, std::string>);
    void requestRecordDdefPoint(std::tuple<std::string, std::string, math::Point>);
    void requestAddNumberK(size_t deltaNum); // LCDの数値表示に引数ぶんだけの加算を要求

private:
    std::mt19937_64 engine;
    std::uniform_real_distribution<> rdist;
    const geom::Cell::const_map_type &cellMap_;
    const std::array<double, 6> &range_;

    bool stopFlag_;
    bool hasUndefFound_;
    size_t maxCount_;
    size_t undefCount_;  // undef領域を発見した回数
    size_t ddefCount_;  // double-def領域を発見した回数
    std::set<std::pair<std::string, std::string>> ddefCells_;  // 発見済みの二重定義セルペア

    void run();
    void procUndef(const math::Point &pt);  // undef発見時に送出するシグナル。phits/mcnp共用のための抽象化されたシグナル。
    void procDdef(const std::string &cellName1, const std::string &cellName2, const math::Point &pt);

};


#endif // RANDOMOVERLAPDETECTOR_HPP
