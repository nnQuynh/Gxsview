/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CELLNAME_UTILS_HPP
#define CELLNAME_UTILS_HPP

#include <string>
#include <vector>



namespace geom {

// 未定義領域の名前
const std::string &undefindeCellName();

// 未定義領域の名前には最初にこの文字列をつける
const std::string &undefindeCellPrefix();

// 二重定義されている領域の名前には最初にこの文字列をつける
const std::string &doubleDefinedCellPrefix();

// 二重/未定義領域名の場合trueを返す。
bool isInvalidRegionName(const std::string &name);

// セル名から親子関係にあるセルのvectorを作成する。
std::vector<std::string> getHierarchialCellNames(const std::string &cellName);

// セル名の順序定義関数
bool cellNameLess(const std::string &str1, const std::string &str2);

// ２つのセル名から、重複領域名を作り出す。
std::string createDoubleDefinedName(const std::string &name1, const std::string &name2);

// 重複領域の名前からもとのセル名２個の名前を返す。
std::pair<std::string, std::string> ddefOriginalNames(const std::string &ddefName);

// セルの名前が重複領域を表す名前になっていればrue
bool isDoubleDefinedName(const std::string &invalidCellName);


} // end namespace geom

#endif // CELLNAME_UTILS_HPP
