/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cellcolorpalette.hpp"

#include <algorithm>
#include <memory>

#include "core/utils/string_utils.hpp"
#include "core/utils/message.hpp"
#include "core/reserved.hpp"

constexpr int img::CellColorPalette::NOT_VALID_INDEX;


void img::CellColorPalette::registerColor(const std::string &matName, const img::Color &color)
{
    registerColor(matName, "", 1.0, color);
}

void img::CellColorPalette::registerColor(const std::string &matName,
                                          const std::string &aliasName,
                                          double fontScale,
                                          const img::Color &color,
                                          bool overwrite)
{
    if(materialColorDataMap_.find(matName) == materialColorDataMap_.end() || overwrite ) {
        materialColorDataMap_ [matName] = std::make_shared<MaterialColorData>(matName, aliasName, fontScale,
            std::make_shared<const Color>(color.r, color.g, color.b, color.a));
    }
    return;
}

void img::CellColorPalette::appendColorMap(const conf::Config::matcolor_map_type &colorMap)
{
    for(const auto& matPair: colorMap) {
        const std::string &matName = matPair.first;
        const MaterialColorData &matData = matPair.second;
        std::shared_ptr<const img::Color> colorPtr = matData.color();
        /*
         * If no color is defined in MaterialColorData.
         * 1. search the color of the material from current palette, otherwise
         * 2. create default color(determined by the palette size).
         */
        if(!colorPtr) {
            colorPtr = this->colorByMatName(matName);
            if(!colorPtr) {
                colorPtr = std::make_shared<const img::Color>(img::Color::getDefaultColor(this->size()));
            }
        }
//        mDebug() << "Appending mat===" << matName << "alias===" << matData.aliasName()
//                 << " size===" << matData.printSize() << "color===" << colorPtr.get()->toRgbString();
        this->registerColor(matName, matData.aliasName(), matData.printSize(), *colorPtr.get(), true);


    }
}

std::shared_ptr<const img::Color> img::CellColorPalette::colorByMatName(const std::string &matName) const
{
    auto it = materialColorDataMap_.find(matName);
    if(it != materialColorDataMap_.cend()) {
        return it->second->color();
    } else {
//        throw std::invalid_argument(matName + "was not found in the color palette.");
        return nullptr;
    }
}

img::CellColorPalette img::CellColorPalette::makeReservedPalette()
{
    img::CellColorPalette palette;
    palette.registerColor(res::UNDEF_MATNAME,   img::Color(res::UNDEF_COLSTR));
    palette.registerColor(res::VOID_MATNAME,    img::Color(res::VOID_COLSTR));
    palette.registerColor(res::UBOUND_MATNAME,  img::Color(res::UBOUND_COLSTR));
    palette.registerColor(res::BOUND_MATNAME,   img::Color(res::BOUND_COLSTR));
    palette.registerColor(res::DOUBLE_MATNAME,  img::Color(res::DOUBLE_COLSTR));
    palette.registerColor(res::OMITTED_MATNAME, img::Color(res::OMITTED_COLSTR));
    return palette;
}


bool img::CellColorPalette::isDensityGradationEnabled() const
{
    bool hasDensityColorEnabled = false;
    for(const auto& rangePair: this->densityRangeMap()) {
        if(rangePair.second.second >= rangePair.second.first) {
            hasDensityColorEnabled = true;
            break;
        }
    }
    return hasDensityColorEnabled;
}


int img::CellColorPalette::indexByColor(const img::Color &color) const
{

    auto itr = std::find_if(materialColorDataMap_.cbegin(), materialColorDataMap_.cend(),
                            [color](const auto &matPair) {
                                return color == *matPair.second->color().get();
    });
    if (itr == materialColorDataMap_.cend()) {
        return NOT_VALID_INDEX;
    } else {
        return static_cast<int>(std::distance(materialColorDataMap_.cbegin(), itr));
    }
}

int img::CellColorPalette::indexByMatName(const std::string &matName) const
{
    auto itr = materialColorDataMap_.find(matName);
    if(itr == materialColorDataMap_.end()) {
        return NOT_VALID_INDEX;
    } else {
        return static_cast<int>(std::distance(materialColorDataMap_.begin(), itr));
    }
}

void img::CellColorPalette::setDensityRange(const std::string &matName, const std::pair<double, double> &densityRange)
{
    auto it = materialColorDataMap_.find(matName);
    if(it == materialColorDataMap_.cend()) {
        throw std::runtime_error(std::string(matName) + " is not found in the palette.");
    } else {
        auto minmax = it->second->densRange();
        it->second->setDensiryRange(std::min(minmax.first, densityRange.first),
                                    std::max(minmax.second, densityRange.second));
    }
}


conf::Config::matcolor_map_type img::CellColorPalette::colorMap(bool excludeReservedColor) const
{
    conf::Config::matcolor_map_type retMap;
    for(const auto& matPair: materialColorDataMap_) {
        retMap.emplace(matPair.first, *matPair.second.get());
    }
    if(excludeReservedColor) {
        for(auto it = retMap.begin(); it != retMap.end();) {
            if(img::MaterialColorData::isAppReservedColor(it->second)) {
                it = retMap.erase(it);
            } else {
                ++it;
            }
        }
    }
    return retMap;
}

std::string img::CellColorPalette::toString() const
{
    std::stringstream ss;
    ss << "{" << std::endl;
    for(const auto &matPair: materialColorDataMap_) {
        ss << matPair.second->toString() << std::endl;
    }
    ss << "}" << std::endl;
    return ss.str();
}

std::unordered_map<std::string, std::pair<double, double> > img::CellColorPalette::densityRangeMap() const
{
    std::unordered_map<std::string, std::pair<double, double> > retMap;
    for(const auto& matPair: materialColorDataMap_) {
        retMap.emplace(matPair.first, matPair.second->densRange());
    }
    return retMap;
}
