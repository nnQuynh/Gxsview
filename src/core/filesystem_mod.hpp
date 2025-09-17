/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef FILESYSTEM_MOD_HPP
#define FILESYSTEM_MOD_HPP

// Qtのmocにはバグがあってstd::filesystemをincludeする順番によってはバグるので
// 回避のためにENABLE_GUI時にはQApplicationを先にインクルードする
// 参考
// https://stackoverflow.com/questions/69407237/qt-moc-errorusr-include-c-10-bits-fs-fwd-39-parse-error-at-std
// https://bugreports.qt.io/browse/QTBUG-73263

#ifdef ENABLE_GUI
    #include <QApplication>
#endif


#if defined(__GNUC__)
    //GCC
    #if defined(__clang__)
        #include <filesystem>
    #elif (__GNUC__ <= 7)
        // 古いGCC
        #include <experimental/filesystem>
        namespace std{
            namespace filesystem = std::experimental::filesystem;
        }
    #else
        // 新しいGCC
        #include <filesystem>
    #endif
#else
    // GCC以外
    #include <filesystem>
#endif


#endif // FILESYSTEM_MOD_HPP
