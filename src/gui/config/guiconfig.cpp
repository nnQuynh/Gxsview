/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "guiconfig.hpp"

#include <fstream>

#include <QLocale>
#include <QString>

#include "core/utils/message.hpp"
#include "core/utils/json_utils.hpp"
#include "core/utils/system_utils.hpp"

namespace {

constexpr char DEFAULT_BGCOLOR3D[] = "#334d66";

}



bool gconf::GuiConfig::isSameColor(const GuiConfig &gc1, const GuiConfig &gc2)
{

    if(gc1.bgColor3D != gc2.bgColor3D || gc1.bgColor3D_2 != gc2.bgColor3D_2 || gc1.gridColor3D != gc2.gridColor3D
      || gc1.bgGradation != gc2.bgGradation || gc1.bgTextureFileName != gc2.bgTextureFileName
      || gc1.ambientLightIntensity != gc2.ambientLightIntensity || gc1.diffuseLightIntensity != gc2.diffuseLightIntensity
      || std::abs(gc1.cuiConfig.colorChangingRatio - gc2.cuiConfig.colorChangingRatio) > 1e-5) {
        return false;
    }
    return gc1.cuiConfig.colorMap == gc2.cuiConfig.colorMap;
}

gconf::GuiConfig::GuiConfig()
    : bgGradation(gconf::Gradation::NONE),
      bgColor3D(img::Color(DEFAULT_BGCOLOR3D)),
      bgColor3D_2(img::Color::INVALID_COLOR()),
      gridColor3D(img::Color("#ffffff")),
      bgTextureFileName(""),
      diffuseLightIntensity(255),
      ambientLightIntensity(0),
      cssName(""),
      langName(""),
      restoreState(false),
      clearStateFile(false),
      port(-1),
      maxInfoLines(50),
      infoFontSize(19)
{}

void gconf::GuiConfig::merge(const GuiConfig &gconf)
{
    // The colorTable in cuiConfig should be merged instead of overwriting.
    cuiConfig.merge(gconf.cuiConfig);
    bgColor3D = gconf.bgColor3D;
    gridColor3D = gconf.gridColor3D;
    cssName = gconf.cssName;
    langName = gconf.langName;
    restoreState = gconf.restoreState;
    port = gconf.port;
    allowedHosts += gconf.allowedHosts;
    ambientLightIntensity = gconf.ambientLightIntensity;
    diffuseLightIntensity = gconf.diffuseLightIntensity;
    maxInfoLines = gconf.maxInfoLines;
    infoFontSize = gconf.infoFontSize;
}

std::string gconf::GuiConfig::toString() const
{
    std::stringstream ss;
    ss << jsonValue().serialize(true);
    return ss.str();
}



picojson::value gconf::GuiConfig::jsonValue() const
{
    picojson::object obj;
    obj.insert(std::make_pair(conf::Config::jkey::CONFIG, cuiConfig.json()));
    obj.insert(std::make_pair(jkey::BGGRADATION, gradationToString(bgGradation)));
    obj.insert(std::make_pair(jkey::BGCOLOR3D, bgColor3D.jsonValue()));
    obj.insert(std::make_pair(jkey::BGCOLOR3D_2, bgColor3D_2.jsonValue()));
    obj.insert(std::make_pair(jkey::GRIDCOLOR3D, gridColor3D.jsonValue()));
    obj.insert(std::make_pair(jkey::BGTEXTUREFILENAME, bgTextureFileName.toStdString()));
    obj.insert(std::make_pair(jkey::AMBIENTINTENSITY, std::to_string(ambientLightIntensity)));
    obj.insert(std::make_pair(jkey::DIFFUSEINTENSITY, std::to_string(diffuseLightIntensity)));
    obj.insert(std::make_pair(jkey::CSSNAME, cssName.toStdString()));
    obj.insert(std::make_pair(jkey::LANGNAME, langName.toStdString()));
    obj.insert(std::make_pair(jkey::RESTORESTATE, restoreState));
    obj.insert(std::make_pair(jkey::CLEARSTATEFILE, clearStateFile));
    obj.insert(std::make_pair(jkey::MAXINFOLINES, static_cast<double>(maxInfoLines)));
    obj.insert(std::make_pair(jkey::INFOFONTSIZE, static_cast<double>(infoFontSize)));
	return picojson::value(obj);
}

void gconf::GuiConfig::dumpJson(std::ostream &os) const
{
    os << this->jsonValue().serialize(true) << std::endl;
}

gconf::GuiConfig gconf::GuiConfig::fromJsonObj(const picojson::object &obj)
{
    namespace pj = picojson;
    GuiConfig conf;
    utils::restoreFromObj(obj, jkey::BGGRADATION, [&conf](const pj::value &val){
        conf.bgGradation = stringToGradation(val.get<std::string>());
    });
    utils::restoreFromObj(obj, jkey::BGCOLOR3D, [&conf](const pj::value &val){
        conf.bgColor3D = img::Color::fromJsonObject(val.get<pj::object>());
    });
    utils::restoreFromObj(obj, jkey::BGCOLOR3D_2, [&conf](const pj::value &val){
        conf.bgColor3D_2 = img::Color::fromJsonObject(val.get<pj::object>());
    });
    utils::restoreFromObj(obj, jkey::GRIDCOLOR3D, [&conf](const pj::value &val){
        conf.gridColor3D = img::Color::fromJsonObject(val.get<pj::object>());
    });
    utils::restoreFromObj(obj, jkey::BGTEXTUREFILENAME, [&conf](const pj::value &val){
        conf.bgTextureFileName = QString::fromStdString(val.get<std::string>());
    });
    utils::restoreFromObj(obj, jkey::AMBIENTINTENSITY, [&conf](const pj::value &val){
        conf.ambientLightIntensity = utils::stringTo<int>(val.get<std::string>());
    });
    utils::restoreFromObj(obj, jkey::DIFFUSEINTENSITY, [&conf](const pj::value &val){
        conf.diffuseLightIntensity = utils::stringTo<int>(val.get<std::string>());
    });
    utils::restoreFromObj(obj, conf::Config::jkey::CONFIG, [&conf](const pj::value &val){
        conf.cuiConfig = conf::Config::fromJsonObject(val.get<pj::object>());
    });
    utils::restoreFromObj(obj, jkey::CSSNAME, [&conf](const pj::value &val){
        conf.cssName = QString::fromStdString(val.get<std::string>());
    });
    utils::restoreFromObj(obj, jkey::LANGNAME, [&conf](const pj::value &val){
        conf.langName = QString::fromStdString(val.get<std::string>());
    });
    utils::restoreFromObj(obj, jkey::RESTORESTATE, [&conf](const pj::value &val){
        conf.restoreState = val.get<bool>();
    });
    utils::restoreFromObj(obj, jkey::MAXINFOLINES, [&conf](const pj::value &val){
        conf.maxInfoLines = static_cast<int>(val.get<double>());
    });
    utils::restoreFromObj(obj, jkey::INFOFONTSIZE, [&conf](const pj::value &val){
        conf.infoFontSize = static_cast<int>(val.get<double>());
    });

    return conf;
}



gconf::GuiConfig gconf::GuiConfig::fromJsonString(const std::string &jsonStr)
{
	using Pobj = picojson::object;
	picojson::value val;
	const std::string err = picojson::parse(val, jsonStr);
	if (!err.empty()) {
		mFatal("Parsing json file for guicunfig failed. err = ", err);
	}

    return GuiConfig::fromJsonObj(val.get<Pobj>());
}




gconf::GuiConfig gconf::GuiConfig::fromJsonFile(const std::string &fileName)
{
    std::ifstream ifs(utils::utf8ToSystemEncoding(fileName).c_str());
	if(ifs.fail()) {
		mWarning() << "Configuration file" << fileName << "not found, using default config.";
		return GuiConfig();
	}
	return GuiConfig::fromJsonString(std::string((std::istreambuf_iterator<char>(ifs)),
												   std::istreambuf_iterator<char>()));
}


