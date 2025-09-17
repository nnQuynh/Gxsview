/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GLOBALS_HPP
#define GLOBALS_HPP

#include <thread>

namespace global {

// ####### global variables
#ifdef DEFINE_GLOBAL_
    std::thread::id mainThreadID;

#else
    extern std::thread::id mainThreadID;
#endif
#undef DEFINE_GLOBAL_


}  // end namespace global

#endif // GLOBALS_HPP
