/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CSTA_HPP
#define CSTA_HPP

#include <ostream>
#include <string>
#include <tuple>

namespace inp {
namespace pict{


// "CSTA-FREE-TIME" のような文字列がpictファイル1行目に来る。
// FORMAT-TYPE-(time depenent)

// CSTA: CG形式、 GSTA: その他(CGVIEWなどの独自形式)
enum class FORMAT {CSTA, GSTA, UNDEFINED};
enum class TYPE {FREE, CSV, FIXED, UNDEFINED};
enum class GEOM{SPHERE, SLAB, CYLINDER, UNDEFINED};

std::string formatToString(FORMAT format);
FORMAT stringToFormat(const std::string &str);

std::string typeToString(TYPE type);
TYPE stringToType(const std::string &str);

std::string geomToString(GEOM geom);
GEOM stringToGeom(const std::string &str);

size_t getNumGCNTParams(GEOM geom);

std::tuple<FORMAT, TYPE, bool> getFormatType(const std::string &cstaStr);

std::ostream &operator <<(std::ostream &os, const TYPE &type);
std::ostream &operator <<(std::ostream &os, const FORMAT &format);
std::ostream &operator <<(std::ostream &os, const GEOM &geom);

}  // end namespace pict
}  // end namespace inp
#endif // CSTA_HPP
