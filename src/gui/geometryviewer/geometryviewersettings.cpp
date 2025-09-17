/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "geometryviewersettings.hpp"

#include <vtkImplicitBoolean.h>
#include <vtkPlane.h>


#include "core/utils/json_utils.hpp"
#include "core/utils/numeric_utils.hpp"
#include "core/utils/message.hpp"

#include "planeinfo.hpp"

namespace {
}  // end anonymous namespace





bool operator==(const GeometryViewerSettings &c1, const GeometryViewerSettings &c2)
{
	if(c1.numPoints_ != c2.numPoints_) return false;
	if(!utils::isSameDouble(c1.smoothingFactor_, c2.smoothingFactor_)) return false;
    if(c1.polyDataAlgo_ != c2.polyDataAlgo_) return false;
    if(c1.latticeResolutionFactor_ != c2.latticeResolutionFactor_) return false;

	for(size_t i = 0; i < c1.region_.size(); ++i) {
		if(!utils::isSameDouble(c1.region_.at(i), c2.region_.at(i))) return false;
	}
	return true;
}

bool operator!=(const GeometryViewerSettings &c1, const GeometryViewerSettings &c2)
{
	return !(c1 == c2);
}

void GeometryViewerSettings::clear()
{
    *this = GeometryViewerSettings();
}

bool GeometryViewerSettings::hasChangedExceptAuxPlanes(const GeometryViewerSettings &gconf) const
{
	if(numPoints_ != gconf.numPoints_) return true;
	if(!utils::isSameDouble(smoothingFactor_, gconf.smoothingFactor_)) return true;
    if(polyDataAlgo_ != gconf.polyDataAlgo_) return true;
    if(latticeResolutionFactor_ != gconf.latticeResolutionFactor_) return true;

	for(size_t i = 0; i < region_.size(); ++i) {
		if(!utils::isSameDouble(region_.at(i), gconf.region_.at(i))) return true;
	}
	return  false;
}




picojson::value GeometryViewerSettings::json() const
{
    picojson::object obj;
    obj.insert(std::make_pair(jkey::NUMPOINTS, static_cast<double>(this->numPoints_)));
    obj.insert(std::make_pair(jkey::REGION, picojson::array(this->region_.begin(), this->region_.end())));
    obj.insert(std::make_pair(jkey::SMOOTHINGFACTOR, this->smoothingFactor_));
    obj.insert(std::make_pair(jkey::MEMSAFETYFACTOR, static_cast<double>(this->memorySafetyFactor_)));
    obj.insert(std::make_pair(jkey::POLYDATAALGO, polyDataAlgoToString(polyDataAlgo_)));
    obj.insert(std::make_pair(jkey::LATTICERESOFACTOR, latticeResolutionFactor_));

    return picojson::value(obj);
}


// T はpicojson::valueを受け取って復元を実行する関数


GeometryViewerSettings GeometryViewerSettings::fromJson(const picojson::value &val)
{
    auto obj = val.get<picojson::object>();

    GeometryViewerSettings gs;
    utils::restoreFromObj(obj, jkey::REGION, [&gs](const picojson::value &val){
        picojson::array regJsonArray = val.get<picojson::array>();
        std::array<double, 6> regArray;
        for(size_t i = 0; i < 6; ++i) regArray.at(i) = regJsonArray.at(i).get<double>();
        gs.region_ = regArray;
    });
    utils::restoreFromObj(obj, jkey::NUMPOINTS, [&gs](const picojson::value &val){
       gs.numPoints_ = static_cast<size_t>(val.get<double>());
    });
    utils::restoreFromObj(obj, jkey::MEMSAFETYFACTOR, [&gs](const picojson::value &val){
       gs.memorySafetyFactor_ = val.get<double>();
    });
    utils::restoreFromObj(obj, jkey::SMOOTHINGFACTOR, [&gs](const picojson::value &val){
       gs.smoothingFactor_ = val.get<double>();
    });
    utils::restoreFromObj(obj, jkey::LATTICERESOFACTOR, [&gs](const picojson::value &val){
       gs.latticeResolutionFactor_ = val.get<double>();
    });
    utils::restoreFromObj(obj, jkey::POLYDATAALGO, [&gs](const picojson::value &val){
       gs.polyDataAlgo_ = stringToPolyDataAlgo(val.get<std::string>());
    });

    return gs;
}
