/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "font_utils.hpp"

#include "core/utils/message.hpp"

#ifdef ENABLE_GUI

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    #include "winfont_utils.hpp"
#elif defined(__APPLE__)
    #include "macfont_utils.hpp"
#else
    #include "linfont_utils.hpp"
#endif



// fontからファイル名を取得する。↓の関数は非OS依存のインターフェイスだけ。
std::string utils::fontFilePath(const QFont &font)
{

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	std::string filepath = winGetFontFilePath(font);
#elif defined(__APPLE__)
    std::string filepath = macGetFontFilePath(font);
#else
    std::string filepath = linGetFontFilePath(font);
#endif

//    mDebug() << "get font from info (Family===" << font.family() << ", bold=" << font.bold() << ", italic=" << font.italic()
//             << ")  Result file=" << filepath;

    return filepath;
}







#endif  // ここまでifdef ENABLE_GUI
