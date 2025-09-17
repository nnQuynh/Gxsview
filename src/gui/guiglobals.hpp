/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GUIGLOBALS_HPP
#define GUIGLOBALS_HPP




#define STRINGFY(arg) #arg
#define TOSTR(arg) STRINGFY(arg)


namespace global {

// ##### GUI global constants
// constexpr variables can be defined and included as many times as you can
// because it is solved at the compile time.

constexpr char VERSION_STR[] = TOSTR(VERSION_STR_MAKE);

// for QSettings
constexpr char APP_NAME[] = TOSTR(TARGET_MAKE);
constexpr char ORG_NAME[] = "nmri";



#ifdef CREATE_PHITSVIEW
    constexpr char STATEFILE_SUFFIX[] = "phg";
    constexpr char STATEFILE_SUFFIX2[] = "phg";
#else
    constexpr char STATEFILE_SUFFIX[] = "state";
    constexpr char STATEFILE_SUFFIX2[] = "phg";
#endif


// ####### global variables
#ifdef DEFINE_GLOBAL_
    bool isDarkTheme;

#else
	// darkかどうかは適当なクラスのパレットを見ればわかるのでdeprecated
	// と思ったが結構css長く、regexとかも使うので、頻繁に判定するより、globalに持っておいたほうが良い。
    extern bool isDarkTheme;
#endif
#undef DEFINE_GLOBAL_

}  // end namespace global


#undef TOSTR
#undef STRINGFY

#endif // GLOBALS_HPP
