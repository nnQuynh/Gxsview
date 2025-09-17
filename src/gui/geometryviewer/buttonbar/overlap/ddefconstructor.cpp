/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "ddefconstructor.hpp"

#include <QObject>
#include "core/geometry/cell/cell.hpp"
#include "core/geometry/cell/cellname_utils.hpp"
#include "core/material/material.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/geometryviewer/cellobject.hpp"


OperationInfo DdefConstructor::info()
{
    std::string title = QObject::tr("Progress ddef detection").toStdString();
    std::string operatingText = QObject::tr("Testing the combination of double-defined cells").toStdString();
    std::string cancelingText = QObject::tr("Waiting for the subthreads to finish").toStdString();
    std::string cbuttonLabel = QObject::tr("Cancel").toStdString();
    return OperationInfo(title, operatingText, cancelingText, cbuttonLabel);
}

DdefConstructor::DdefConstructor(int numThreads, const gconf::GuiConfig *gconf,
                                 const std::vector<DdefConstructor::cell_pair_type> &cellPairs,
                                 const std::shared_ptr<geom::SurfaceMap> &smap)
    :numThreads_(numThreads), gconf_(gconf), cellPairs_(cellPairs), smap_(smap){}

void DdefConstructor::impl_operation(size_t i, int threadNumber, DdefConstructor::result_type *results)
{
    (void) threadNumber;
//    auto polynomial = cellPairs_.at(i).first->polynomial() * cellPairs_.at(i).second->polynomial();
    auto andCell = std::make_shared<const geom::Cell>(
                geom::createDoubleDefinedName(cellPairs_.at(i).first->cellName(), cellPairs_.at(i).second->cellName()),
                smap_,
                cellPairs_.at(i).first->polynomial() * cellPairs_.at(i).second->polynomial(),
                mat::Material::ddef_material_ptr(), 0, -1
                );
    auto bb = andCell->boundingBox(gconf_->cuiConfig.timeoutBB);
    // BBが空なら交差なしは明白なので、この時点でリジェクトしてtargetには加えない
    if(!bb.empty()) {
        results->emplace(andCell->cellName(), CellObject(andCell, bb, andCell->createImplicitFunction(), nullptr,0, 0));
    }
}

DdefConstructor::result_type DdefConstructor::collect(std::vector<DdefConstructor::result_type> *resultVec)
{
    DdefConstructor::result_type results;
    for(auto &res: *resultVec) {
        for(auto &resPair: res) {
            results.emplace(std::move(resPair));
        }
    }
    return results;
}


