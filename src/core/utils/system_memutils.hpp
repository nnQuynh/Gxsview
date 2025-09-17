/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef SYTEM_MEMUTILS_HPP
#define SYTEM_MEMUTILS_HPP

namespace utils {

//! 現在のプロセスIDを返す。pid取得に失敗した場合0を返す。
int getCurrentPID();

//! 現在のプロセスが使用しているメモリ量をMB単位で返す。失敗したら負の数を返す。
long getProcessMemMB();
//! 割当可能なメモリ量をMB単位で返す。失敗したら負の数を返す。
long getAvailMemMB();
//! 物理メモリ量をMB単位で返す.失敗したら負の数を返す
long getTotalMemMB();




}  // end namespace utils

#endif // SYTEM_MEMUTILS_HPP
