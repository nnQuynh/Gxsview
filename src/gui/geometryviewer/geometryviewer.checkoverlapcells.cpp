/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
//#include "geometryviewer.hpp"

//#include <array>
//#include "gui/geometryviewer/subdialog/overlap/overlapdialog.hpp"
//#include "gui/geometryviewer/subdialog/overlap/invalidcellsdata.hpp"

////この機能は Buttonbarに移したのでもうどのシグナルにも接続されていない。そのうち消す。
//void GeometryViewer::checkOverlapCells()
//{
//    if(!simulation_ || simulation_->inputFileName().empty()) return;

//    std::array<double, 6> range;
//    settingPane_->getRenderingRangeInput(true, &range);
//    auto results = OverlapDialog::checkOverlapCells(range,
//                                                    &cellObjMap_,
//                                                    simulation_->getGeometry()->cells(),
//                                                    guiConfig_,
//                                                    simulation_->getGeometry()->surfaceMap(),
//                                                    geomSettings_,
//                                                    this);
//    if(!results.accepted) return;

//    // od.execがacceptされたら既存の検出済み二重定義/未定義領域はセルペイン及びQVTKWidgetから削除して更新
//    cellPane_->clearInvalidCellData();
//    for(auto it = cellObjMap_.begin(); it != cellObjMap_.end();) {
//        if(geom::Cell::isInvalidRegionName(it->first)) {
//            renderer_->RemoveActor(it->second.actor_);
//            it = cellObjMap_.erase(it);
//        } else {
//            ++it;
//        }
//    }

//    if(!results.ddefCellObjs.empty()) {
//        std::vector<std::shared_ptr<const geom::Cell>> overlapCells;
//        for(const auto &obj: results.ddefCellObjs) {
//            overlapCells.emplace_back(obj->cell());
//            this->cellObjMap_.emplace(obj->cell()->cellName(), std::move(*obj.get()));
//        }
//        this->cellPane_->appendToplevelItems(overlapCells);
//    }
//    if(results.undefCellObj) {
//        cellPane_->appendToplevelItems({results.undefCellObj->cell()});
//        this->cellObjMap_.emplace(results.undefCellObj->cell()->cellName(), std::move(*results.undefCellObj.get()));
//    }

//    updateView(true);

//}
