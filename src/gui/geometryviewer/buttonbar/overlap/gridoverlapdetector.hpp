/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GRIDOVERLAPDETECTOR_HPP
#define GRIDOVERLAPDETECTOR_HPP


#include <array>
#include <memory>
#include <unordered_map>

#include "core/geometry/cell/cell.hpp"
#include "core/utils/progress_utils.hpp"
#include "core/utils/workerinterface.hpp"
#include "gui/geometryviewer/buttonbar/overlap/invalidcellsdata.hpp"

namespace geom {
class Cell;
}

struct OperationInfo;  // 先行宣言


template<>
struct WorkerTypeTraits<class GridOverlapDetector> {
    // このワーカーはInvalidCellsDataクラスを計算する。
  typedef InvalidCellsData result_type;
};



class GridOverlapDetector : public WorkerInterface<GridOverlapDetector>
{
public:
    // return_typeは更新したセル名のvector
    typedef WorkerTypeTraits<GridOverlapDetector>::result_type result_type;
    GridOverlapDetector(
            const std::unordered_map<std::string, std::shared_ptr<const geom::Cell>>& cellMap,
            const std::array<double, 6> &range,
            const std::array<int, 3> samples,
            size_t maxRecordingPoints);
    void impl_operation(size_t i, int threadNumber, result_type *thisThreadResult);

    static OperationInfo info();
    static result_type collect(std::vector<result_type> *resultVec);

private:
    // result_typeのスレッドの計算結果変数はWorkerInterfaceで定義しているので、
    // ここで定義する必要は無い

    const std::unordered_map<std::string, std::shared_ptr<const geom::Cell>> &cellMap_;
    std::array<double, 6> range_; // 検出格子点位置の{x下限、x上限, y下限, y上限...}
    double dx, dy, dz;
    int nx, ny, nz; // xyz方向のサンプル数
    size_t maxRecordingPoints_;
};



#endif // OVERLAPDETECTOR1_HPP
