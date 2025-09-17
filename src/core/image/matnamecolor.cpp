/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "matnamecolor.hpp"


#include <algorithm>
#include <memory>
#include <regex>
#include <sstream>

#include "color.hpp"

#include "core/utils/string_utils.hpp"
#include "core/utils/message.hpp"



// Return true if reserved color (ex. colors for void, double defined etc.)
bool img::MaterialColorData::isAppReservedColor(const img::MaterialColorData &matColData)
{
    assert(!matColData.matName().empty());
    return matColData.matName().front() == '*';
//    if(matColData.matName().empty()) {
//        return false;
//    } else {
//        return matColData.matName().front() != '*';
//    }
}






std::string img::MaterialColorData::toString() const
{
	std::stringstream ss;
    ss << "Material = " << matName_
       << ": alias = " << aliasName_ << ", size = " << printSize_
       << ", color = " << (!color_ ? "Notset" : color_->toRgbString());
    if(densRange_.first < densRange_.second) ss << ", density range = (" << densRange_.first << ", " << densRange_.second << ")";
    return ss.str();
}



picojson::object img::MaterialColorData::jsonObject() const
{
    /*
     * member variables that should be exported in json are
     * 	string matName_;
     * 	string printName_;
     * 	double printSize_;
     * 	shared_ptr<const img::Color> color_;
     *
     * The json string of MatNameColor should be like
     *	[
     *		"matname":"1",
     *		"aliasname":"Fe",
     *		"printsize":1.5,
     *		"color":[255, 0, 255, 1]
     *	]
     *
     */
    picojson::object matNameColorObj;
    matNameColorObj.insert(std::make_pair(jkey::MATERIALNAME, matName_));
    matNameColorObj.insert(std::make_pair(jkey::ALIASNAME, aliasName_));
    matNameColorObj.insert(std::make_pair(jkey::PRINTSIZE, printSize_));
    matNameColorObj.insert(std::make_pair(Color::jkey::COLOR, color_->jsonValue()));
    return matNameColorObj;
}
picojson::value img::MaterialColorData::jsonValue() const
{
return picojson::value(jsonObject());
}

img::MaterialColorData img::MaterialColorData::fromJsonString(const std::string &jsonStr)
{
	picojson::value val;
	const std::string err = picojson::parse(val, jsonStr);
	if (!err.empty()) {
        throw std::invalid_argument(std::string("Parsing json file for cunfig failed. err = ") + err);
	}
	picojson::object& obj = val.get<picojson::object>();
	return fromJsonObject(obj);
}

img::MaterialColorData img::MaterialColorData::fromJsonObject(picojson::object obj)
{
    auto matName = obj.at(jkey::MATERIALNAME).get<std::string>();
    auto printName = obj.at(jkey::ALIASNAME).get<std::string>();
    auto printSize = obj.at(jkey::PRINTSIZE).get<double>();
    auto colorJsonObj = obj.at(img::Color::jkey::COLOR).get<picojson::object>();
    auto color = std::make_shared<const img::Color>(img::Color::fromJsonObject(colorJsonObj));
    return MaterialColorData(matName, printName, printSize, color);
}

void img::MaterialColorData::setDensiryRange(double min, double max)
{
    densRange_.first = min;
    densRange_.second = max;
}




std::ostream &img::operator <<(std::ostream &os, const img::MaterialColorData &mcd)
{
    os << "{" << mcd.toString() << "}";
    return os;
}

bool img::operator ==(const img::MaterialColorData &mcd1, const img::MaterialColorData &mcd2)
{
    return !(mcd1 != mcd2);
}

bool img::operator !=(const img::MaterialColorData &mcd1, const img::MaterialColorData &mcd2)
{
    return mcd1.matName_ != mcd2.matName_ || mcd1.aliasName_ != mcd2.aliasName_
            || std::abs(mcd1.printSize_ - mcd2.printSize_) > 1e-3
            || *(mcd1.color_) != *(mcd2.color_);
}
