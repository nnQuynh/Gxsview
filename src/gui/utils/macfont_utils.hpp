/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MACFONT_UTILS_HPP
#define MACFONT_UTILS_HPP


#include <string>

class QFont;

std::string macGetFontFilePath(const QFont &font);

#endif // MACFONT_UTILS_HPP
