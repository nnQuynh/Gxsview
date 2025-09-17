/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef WINFONT_UTILS_HPP
#define WINFONT_UTILS_HPP
#include <QFont>
#include <string>

class QFont;

std::string  winGetFontFilePath(const QFont &font);



#endif // WINFONT_UTILS_HPP
