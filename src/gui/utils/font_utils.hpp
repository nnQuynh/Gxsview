/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef FONT_UTILS_HPP
#define FONT_UTILS_HPP

#ifdef ENABLE_GUI
#include <string>
#include <QFont>

namespace utils {
// QFontからfontのファイルパスを取得する。
std::string fontFilePath(const QFont &font);
}  // end namespace utils
#endif


#endif // FONT_UTILS_HPP
