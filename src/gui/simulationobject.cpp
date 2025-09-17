/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "simulationobject.hpp"

#include <cstdlib>
#include <string>

#include <QMetaObject>

#include "../core/io/input/mcmode.hpp"
#include "../core/geometry/geometry.hpp"
#include "../core/material/material.hpp"
#include "../core/source/phits/phitssource.hpp"
#include "../core/tally/pktally.hpp"
#include "../core/utils/time_utils.hpp"

SimulationObject::SimulationObject(QObject *parent)
    : QObject(parent)
{
	qRegisterMetaType<std::shared_ptr<const Simulation>>("std::shared_ptr<const Simulation>");
	//qRegisterMetaType<std::pair<std::string, std::string>>("std::pair<std::string, std::string>");  // guimainクラスで登録済み
}


void SimulationObject::readFile(const std::string &inputFileName, gconf::GuiConfig *gconf)
{
	guiConfig_ = gconf;
	if(simulation_){
		disconnect(simulation_.get(), &Simulation::fileOpenSucceeded, this, &SimulationObject::fileOpenSucceeded);
		simulation_.reset();
	}
	if(inputFileName.empty()) return;
	utils::SimpleTimer timer;
	timer.start();
	simulation_ = std::make_shared<Simulation>();
    connect(simulation_.get(), &Simulation::fileOpenSucceeded, this, &SimulationObject::fileOpenSucceeded);
    connect(simulation_.get(), &Simulation::requestOpenTrackFile, this, &SimulationObject::requestOpenTrackFile);
	simulation_->init(inputFileName, guiConfig_->cuiConfig);

    // ここでパレットもconfigへロードしておく。ただし変更不可のシステム予約色(void等)は削除する。
    guiConfig_->cuiConfig.colorMap = simulation_->palette()->colorMap(true);
    timer.stop();
	mDebug() << "Construction of simulation class done in " << timer.msec() << "(ms)";
	emit simulationChanged(simulation_);
}

void SimulationObject::clear() noexcept
{
	if(simulation_) {
        simulation_->clear();
		simulation_.reset();
        emit simulationChanged(simulation_);
	}
}

void SimulationObject::handleGuiConfigChanged()
{
    if(!simulation_) return;
    // Handle the change in guiConfig. Currently only for the change in colorMap is considered.

    // ここで色関係のconfigが変わっていなければすぐにreturnする。


//    mDebug() << "In handleguiconfigchanged! palette ===" <<  simulation_->palette()->toString();
//    for(const auto colname: guiConfig_->cuiConfig.colorMap) mDebug() << "colname===" << colname.first;

    // Density ranges should be preserved even if palette colors have been changed.
    auto matDensMap = simulation_->palette()->densityRangeMap();
    bool hasDensityColorEnabled = simulation_->palette()->isDensityGradationEnabled();
//    for(const auto& rangePair: matDensMap) {
//        if(rangePair.second.second >= rangePair.second.first) {
//            hasDensityColorEnabled = true;
//            break;
//        }
//    }

//    mDebug() << "\nmat dens table result before:";
//    for(const auto &matDensPair: simulation_->palette()->densityRangeMap()) {
//        mDebug() << "matName === " << matDensPair.first << "  min,max===" << matDensPair.second.first << matDensPair.second.second;
//    }
//    mDebug();

    simulation_->initPalette(); // Set only reserved color.
    // There is no need to consider color data provided by mat-name-color section of PHITS
    // because they are included in the cuiConfig.
    simulation_->palette()->appendColorMap(guiConfig_->cuiConfig.colorMap);




    for(const auto& matDensPair: matDensMap) {
        const std::string &matName = matDensPair.first;
        const std::pair<double, double> &range = matDensPair.second;
//        mDebug() << "Restoring denspair mat===" << matName << " min, max ===" << range.first << range.second;
        simulation_->palette()->setDensityRange(matName, range);
    }


    // If config.colorByDensity is newly enabled, density range should be updated.
    if(!hasDensityColorEnabled && std::abs(guiConfig_->cuiConfig.colorChangingRatio) <= 1) {
        for(const auto& cellPair: simulation_->getGeometry()->cells()) {
            double density = cellPair.second->density();
            simulation_->palette()->setDensityRange(cellPair.second->cellMaterialName(), std::make_pair(density, density));
        }
    }

//    mDebug() << "\nmat dens table result after:";
//    for(const auto &matDensPair: simulation_->palette()->densityRangeMap()) {
//        mDebug() << "matName === " << matDensPair.first << "  min,max===" << matDensPair.second.first << matDensPair.second.second;
//    }
//    mDebug();

    emit requestUpdateCellColor();
}


