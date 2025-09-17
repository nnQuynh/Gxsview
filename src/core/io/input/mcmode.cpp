/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "mcmode.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <stdexcept>
#include <string>
#include <unordered_map>


#include "common/commoncards.hpp"
#include "phits/phits_metacards.hpp"
#include "core/utils/system_utils.hpp"

namespace {
const std::map<inp::phits::Section, std::string> &sectionNameMap()
{
	// ここでのセクション名は小文字化、空白除去が適用されている
	static const std::map<inp::phits::Section, std::string> sectionNameMap
	{
		{inp::phits::Section::NOTSET, ""},
		{inp::phits::Section::TITLE, "title"},
		{inp::phits::Section::PARAMETERS, "parameters"},
		{inp::phits::Section::CELL, "cell"},
		{inp::phits::Section::SURFACE, "surface"},
		{inp::phits::Section::TRANSFORM, "transform"},
		{inp::phits::Section::SOURCE, "source"},
		{inp::phits::Section::MATERIAL, "material"},
		{inp::phits::Section::T_POINT, "t-point"},
		{inp::phits::Section::MATNAMECOLOR, "matnamecolor"},
		{inp::phits::Section::UNCATEGORIZED, "uncategorized"}
	};
	return sectionNameMap;
}


const std::map<McMode, std::string> &modeStrMap()
{
    static const std::map<McMode, std::string> modeStringMap
	{
		{McMode::AUTO, std::string("auto")},
		{McMode::MCNP, std::string("mcnp")},
		{McMode::PHITS, std::string("phits")},
		{McMode::QAD, std::string("qad")},
        {McMode::MARS, std::string("mars")},
        {McMode::PICT, std::string("pict")},
	};
	return modeStringMap;
}

const std::map<std::string, McMode> createStrModeMap()
{
    static const std::map<McMode, std::string> &modeToStringMap = modeStrMap();
    std::map<std::string, McMode> strModeMap;
    for(auto it = modeToStringMap.cbegin(); it != modeToStringMap.cend(); ++it) {
        strModeMap.emplace(it->second, it->first);
    }
    return strModeMap;
}

const std::map<std::string, McMode> & strModeMap()
{
    static const std::map<std::string, McMode> strModeMap = createStrModeMap();
	return strModeMap;
}

}  // end anonymous namespace




std::string inp::getModeString(const McMode &mode) noexcept
{
	return modeStrMap().at(mode);
}



McMode inp::stringToMcMode(std::string modeStr)
{
	std::transform(modeStr.begin(), modeStr.end(), modeStr.begin(), ::tolower);
	auto smMap = strModeMap();
	auto it = smMap.find(modeStr);
    if(it != smMap.end()) {
        return it->second;
    } else {
        throw std::invalid_argument(modeStr + " is not a valid mode string.");
    }
}


McMode inp::guessMcModeFromFile(const std::string &filename)
{
	// 空白、コメント行を除いた最初のデータ行がセクション([section])かfile=, infl: set:ならphits
	std::ifstream ifs(utils::utf8ToSystemEncoding(filename).c_str());
	if(ifs.fail()) {
        throw std::invalid_argument(std::string("Error: No such a file ") + filename);
	}
	std::string buff;
	std::smatch sm;
	while(buff.empty() || std::regex_search(buff, sm, comm::getPreCommentPattern())) {
		getline(ifs, buff);
	}
	/*
     *  要するにコメント以外で最初に出てきた文字列が
     * ・"file=", set:, infl:か
     * ・phitsセクションならphits、
	 * それ以外ならmcnpと判定する。
	 */
	static std::regex fileReg(R"(^ *file *=)", std::regex_constants::icase);
    static std::regex ompReg(R"(^ *\$ *OMP *=)", std::regex_constants::icase);
	if(std::regex_search(buff, phits::getSectionPattern()) || std::regex_search(buff, phits::getIncludeCardPattern())
    || std::regex_search(buff, phits::getSetConstantPattern()) || std::regex_search(buff, fileReg) || std::regex_search(buff, ompReg)) {
		return McMode::PHITS;
	} else {
		return McMode::MCNP;
	}
}

McMode inp::guessMcModeFromSuffix(const std::string &filename)
{
	auto dotpos = filename.rfind(".");
	std::string suffix = (dotpos == std::string::npos) ? filename : filename.substr(dotpos+1);
    utils::tolower(&suffix);

    if(utils::startWith(suffix, "mcn")) {
		return McMode::MCNP;
    } else if(utils::startWith(suffix, "qad")) {
		return McMode::QAD;
    } else if(utils::startWith(suffix, "mars")) {
		return McMode::MARS;
    } else if(utils::startWith(suffix, "phi")) {
        return McMode::PHITS;
    } else if (utils::startWith(suffix, "pic") || utils::startWith(suffix, "pict")) {
        return McMode::PICT;
    } else if (utils::startWith(suffix, "inp")) {
#ifdef INP_AS_PHITS
        return McMode::PHITS;
#elif INP_AS_MCNP
        return McMode::MCNP;
#else
        return McMode::AUTO;
#endif
	} else {
		return McMode::AUTO;
	}
}


// PhitsSection列挙子から対応する文字列を返す。
std::string inp::phits::toSectionString(const inp::phits::Section &sect)
{
	return sectionNameMap().at(sect);
}

inp::phits::Section inp::phits::toEnumSection(const std::string &str)
{
	for(const auto &p: sectionNameMap()) {
		if(str == p.second) return p.first;
	}
	// 未対応のセクションタイトルはUNCATEGORIZEDとする。
	return inp::phits::Section::UNCATEGORIZED;
	//throw std::out_of_range(std::string("str=") + str + " is not a section title.");
}



std::ostream &operator <<(std::ostream &os, const McMode &mode)
{
    os << inp::getModeString(mode);
    return os;
}
