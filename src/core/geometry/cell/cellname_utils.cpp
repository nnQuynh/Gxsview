/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cellname_utils.hpp"

#include <algorithm>
#include <cassert>
#include <utility>

#include "core/reserved.hpp"
#include "core/utils/string_utils.hpp"

namespace {

//constexpr char DDEF_AND_STRING[] = "_&_";


} // end anonymous namespace

const std::string &geom::undefindeCellName()
{
    static std::string undefCellName = std::string(res::UNDEF_CELLNAME);
    return undefCellName;
}


const std::string &geom::undefindeCellPrefix()
{
    static const std::string undefinedPrefix = undefindeCellName();
    return undefinedPrefix;
}

const std::string &geom::doubleDefinedCellPrefix()
{
    static const std::string doubleDefPrefix = std::string("_Ddef_");
    return doubleDefPrefix;
}

bool geom::isInvalidRegionName(const std::string &name)
{
    static const std::string &ddefPrefix = geom::doubleDefinedCellPrefix();
    static const std::string &undefPrefix = geom::undefindeCellPrefix();
    const std::string::size_type sz = name.size();
    if(sz >= ddefPrefix.size() && name.substr(0, ddefPrefix.size()) == ddefPrefix) return true;
    if(sz >= undefPrefix.size() && name.substr(0, undefPrefix.size()) == undefPrefix) return true;
    return false;
}

std::vector<std::string> geom::getHierarchialCellNames(const std::string &cellName)
{
    std::vector<std::string> retvec;
    std::string::size_type pos = cellName.find_first_of('<');
    // 先頭が"<"の場合は不適当なので例外発生にする
    if(pos == 0) {
        throw std::runtime_error(std::string("Invalid cell name, started with \"<\". name = ") + cellName);
    } /*else if(pos == std::string::npos) {
        return std::vector<std::string>{cellName};
    }*/

    retvec.emplace_back(cellName);
    while(pos != std::string::npos) {
        retvec.emplace_back(cellName.substr(pos+1));
        pos = cellName.find_first_of('<', pos+1);
    }
    //    mDebug() << "in geteachcellname cell==" << cellName << "Elements===" << retvec;
    assert(!retvec.empty());
    return retvec;
}

bool geom::cellNameLess(const std::string &str1, const std::string &str2)
{
    // 階層が浅い方を前に、階層が同じなら普通の文字列比較で判定。数値文字列なら数値として比較。
    auto c1 = std::count(str1.begin(), str1.end(), '<');
    auto c2 = std::count(str2.begin(), str2.end(), '<');
    if(c1 != c2) {
        return c1 < c2;
    } else {
        //strが数値化可能であれば数値として比較する。
        if(utils::isArithmetic(str1) && utils::isArithmetic(str2)) {
            return utils::stringTo<double>(str1) < utils::stringTo<double>(str2);
        } else {
            return str1 < str2;
        }
    }
}

std::string geom::createDoubleDefinedName(const std::string &name1, const std::string &name2)
{
    if(geom::cellNameLess(name1, name2)) {
        return geom::doubleDefinedCellPrefix() + name1 + res::DDEF_AND_STRING + name2;
    } else {
        return geom::doubleDefinedCellPrefix() + name2 + res::DDEF_AND_STRING + name1;
    }
}

std::pair<std::string, std::string> geom::ddefOriginalNames(const std::string &ddefName)
{
    // 先頭に二重定義を表す接頭辞 _Ddef_がついているのでこれをまず外す
    std::string::size_type prefixPos = ddefName.find(geom::doubleDefinedCellPrefix());
    assert(prefixPos != std::string::npos);
    std::string name = ddefName.substr(geom::doubleDefinedCellPrefix().size());
    std::string::size_type andPos = name.find(res::DDEF_AND_STRING);

    return std::make_pair(name.substr(0, andPos), name.substr(andPos + std::string(res::DDEF_AND_STRING).size()));
}

bool geom::isDoubleDefinedName(const std::string &invalidCellName)
{
    auto prefSize = geom::doubleDefinedCellPrefix().size();
    if(invalidCellName.size() < prefSize) return false;
    return invalidCellName.substr(0, prefSize) == geom::doubleDefinedCellPrefix();
}
