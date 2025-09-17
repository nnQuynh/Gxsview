/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef PATRICLETRACKFORMAT_HPP
#define PATRICLETRACKFORMAT_HPP

#include <string>
#include <vector>

namespace inp{
namespace ptrack{
enum FORMAT {PICT};

std::string formatToString(FORMAT format);
std::string suffix(FORMAT format);
FORMAT stringToFormat(const std::string &str);

const std::vector<std::string> &formatStringList();
}  // end namespace ptrack
}  // end namespace inp


#endif // PATRICLETRACKFORMAT_HPP
