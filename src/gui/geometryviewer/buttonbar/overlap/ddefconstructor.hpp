/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef DDEFCONSTRUCTOR_HPP
#define DDEFCONSTRUCTOR_HPP

#include <memory>
#include <string>
#include <unordered_map>
#include "core/utils/progress_utils.hpp"
#include "core/utils/workerinterface.hpp"
//#include "gui/geometryviewer/cellobject.hpp"


// 先行宣言
namespace geom {
class Cell;
class SurfaceMap;
}
struct CellObject;
namespace gconf{
struct GuiConfig;
}

// 二重定義候補セルのオブジェクトを作成する。
template<>
struct WorkerTypeTraits<class DdefConstructor> {
    // セル名、polyData, サンプル点数,のタプルのベクトルを返す。
    typedef std::unordered_map<std::string, CellObject> result_type;
};


class DdefConstructor: public WorkerInterface<DdefConstructor>
{
    using cell_pair_type = std::pair<const std::shared_ptr<const geom::Cell>&, const std::shared_ptr<const geom::Cell>&>;
public:
    // ↑で定義した返り値を再度短い名前にtypedef
    typedef WorkerTypeTraits<DdefConstructor>::result_type result_type;

    DdefConstructor(int numThreads,
                    const gconf::GuiConfig *gconf,
                    const std::vector<cell_pair_type> &cellPairs,
                    const std::shared_ptr<geom::SurfaceMap> &smap);

    void impl_operation(size_t i, int threadNumber, result_type *results);
    static result_type collect(std::vector<result_type> *resultVec);
    static OperationInfo info();
private:
    const int numThreads_;    // 実行スレッド数
    const gconf::GuiConfig* gconf_;
    const std::vector<cell_pair_type> &cellPairs_;
    const std::shared_ptr<geom::SurfaceMap> &smap_;
};

#endif // DDEFCONSTRUCTOR_HPP
