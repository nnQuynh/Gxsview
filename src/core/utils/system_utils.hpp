/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef SYSTEM_UTILS_HPP
#define SYSTEM_UTILS_HPP

#include <cassert>
#include <chrono>
#include <string>
#include <vector>

#ifdef ENABLE_GUI
#include <QFont>
#endif

// ここはC++17で<filesystem>が入るまで我慢するしかない
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
#define NOMINMAX
#include <windows.h>
static constexpr char PATH_SEP = '\\';

#else
static constexpr char PATH_SEP = '/';
#endif




namespace utils{

// Windows only conversion function
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
// LPWSTR(wchar_t*)からCodePage のマルチバイト文字列(std::string)へ変換
template<int CodePage>
std::string toMultiString(const LPWSTR wstr, DWORD size)
{
	std::vector<char> mbuff(WideCharToMultiByte(CodePage, 0, wstr, -1, NULL, 0, NULL, NULL));
	WideCharToMultiByte(CodePage, 0, wstr, size, mbuff.data(), mbuff.size(), NULL, NULL);
	return std::string(mbuff.begin(), mbuff.end()-1);
}
// wstring(sytem encoding)からstring(utf-8)への変換
std::string WstoU8s(const std::wstring &wstr);
#endif


// このアプリケーションではutf-8をデフォルトとするのでwindowsではSJISに変換する
std::string utf8ToSystemEncoding(const std::string &sourceStr);
// ↑の逆でシステムの文字コードからUTF8へ変換
std::string systemEncodingToUtf8(const std::string &sourceStr);
// 引数が絶対パスか相対パスか環境に応じて適当に判定する。
bool isRelativePath(const std::string &fileName);
//void sanitizeCR(std::string *str);
// CRLFファイルをLinuxなどでLF改行システムでgetlineすると末尾にCRが残るので削除する
inline void sanitizeCR(std::string *str)
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	(void) str;
	return;
#else
    if(str->empty() || str->back() != '\r') {
        return;
    } else {
        str->pop_back();
    }
    return;
#endif
}


// SMT、Hypertheadingが有効になっているならtrueを返す。
bool isSMTEnabled();

// コア数を返す。検知失敗時には０以下の数値が返る
int getPhysicalCoreCounts();
int getLogicalCoreCounts();

//! スレッド数を適当に設定する。
size_t guessNumThreads(int n=-1);

// ファイルの存在確認
bool exists(const std::string & fileName);
// カレントディレクトリ文字列の取得
std::string getCurrentDirectory();

//（フルパスではなく個別の）ファイル名を予約語などで禁止されているか判定
bool isReservedFileName(const std::string &fileName);
//（フルパスではなく個別の）ファイル名を予約語などで禁止されていないファイル名に変換
std::string toValidEachFileName(const std::string &fileName, bool quiet = false);
// ファイルパスからファイル名を取得する。
std::string getFileName(const std::string &filePath);
// ファイルパスからディレクトリ名を取得する。空なら"."を返す。末尾に区切り文字は付けない
std::string getDirectoryName(const std::string &filePath);



}// end namespace util

#endif // SYSTEM_UTILS_HPP
