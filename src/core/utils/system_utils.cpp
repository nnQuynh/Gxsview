/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "system_utils.hpp"

#include <fstream>
#include <iostream>
#include <locale>
#include <map>
#include <regex>
#include <thread>
#include <vector>

#include "message.hpp"




// mac/linux共通
// linuxのみ
// macのみ
// windowsのみ
// の4通りを考える必要がある。

#if defined(__linux) || defined(__linux__)
    // Linux固有
    #include "core/utils/string_utils.hpp"
#elif defined(__APPLE__)
    // mac固有
    #include <sys/types.h>   // 物理core数検知
    #include <sys/sysctl.h>  // 物理core数検知
#endif

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    // Windows固有
#else
    // Linux/mac共通
    #include <sys/param.h>  // パスの最高バイト数を求めるために必要 (linux/mac)
    #include <sys/types.h>
    #include <unistd.h>     // ファイルシステム関係, sysconf(linux/mac)
#endif


namespace {
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
int getPhysicalCoreCounts_windows()
{
    // Windows固有
    DWORD bufferSize = 0;
    DWORD numRecords = 0;
    PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX buffer = NULL;

    // 必要なバッファサイズを取得
    GetLogicalProcessorInformationEx(RelationProcessorCore, buffer, &bufferSize);
    if (GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
        buffer = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)malloc(bufferSize);
        if (buffer) {
            int numCores = -1;
            // 物理コア情報を取得
            if (GetLogicalProcessorInformationEx(RelationProcessorCore, buffer, &bufferSize)) {
                DWORD numPhysicalCores = 0;
                PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX ptr = buffer;
                while (reinterpret_cast<ULONG_PTR>(ptr) < reinterpret_cast<ULONG_PTR>(buffer) + bufferSize) {
                    if (ptr->Relationship == RelationProcessorCore) {
                        numPhysicalCores++;
                    }
                    ptr++;
                }
				numCores = static_cast<int>(numPhysicalCores);
                //std::cout << "Number of physical CPU cores: " << numPhysicalCores << std::endl;
            }
            free(buffer);
			return numCores;
        }
    }
    return -1;
}
int getLogicalCoreCounts_windows()
{
    SYSTEM_INFO sysinfo;
    GetSystemInfo(&sysinfo);
    int numCPU = sysinfo.dwNumberOfProcessors;
    return numCPU > 0 ? numCPU : -1;
}


#elif defined(__linux) || defined(__linux__)
int getPhysicalCoreCounts_linux()
{
    // Linux
    std::ifstream ifs("/proc/cpuinfo");
    if(ifs.fail()) return -1;

    std::string buff;
    std::smatch sm;
    while(getline(ifs, buff)) {
        if(std::regex_search(buff, sm, std::regex(R"(cpu *cores[ \t]*\:[ \t]*(\d+))", std::regex::icase))) {
            return utils::stringTo<int>(sm.str(1));
        }
    }
    return -1;
}

int getLogicalCoreCounts_linux()
{
    std::ifstream cpuinfo("/proc/cpuinfo");
    std::string line;
    int numProcessors = 0;
    if(cpuinfo.fail()) return -1;

    while (std::getline(cpuinfo, line)) {
        if (line.substr(0, 9) == "processor") numProcessors++;
    }
    return numProcessors > 1 ? numProcessors : -1;
}

#else

int getPhysicalCoreCounts_macos()
{
    // mac
    int numPhysicalCores;
    size_t len = sizeof(numPhysicalCores);
    if (sysctlbyname("hw.physicalcpu", &numPhysicalCores, &len, NULL, 0) == 0) {
        return numPhysicalCores > 0 ? numPhysicalCores : -1;
    }
    return -1;
}
int getLogicalCoreCounts_macos()
{
    // mac
    int numCores;
    size_t len = sizeof(numCores);
    if (sysctlbyname("hw.logicalcpu", &numCores, &len, NULL, 0) == 0) {
        return numCores > 0 ? numCores : -1;
    }
    return -1;
}

#endif

}  // end anonymous namespace

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
// windows下でのcodepage変換
// wstring(sytem encoding)からstring(utf-8)への変換
std::string utils::WstoU8s(const std::wstring &wstr)
{
	return toMultiString<CP_UTF8>((const LPWSTR)wstr.data(), wstr.size());
}
#endif




std::string utils::utf8ToSystemEncoding(const std::string &sourceStr)
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	std::string u8str = sourceStr;
	std::vector<wchar_t> uniBuff(MultiByteToWideChar(CP_UTF8, 0, u8str.c_str(),
													 static_cast<int>(u8str.size() + 1), NULL, 0));
	MultiByteToWideChar(CP_UTF8, 0, u8str.c_str(), static_cast<int>(u8str.size() + 1),
						uniBuff.data(), static_cast<int>(uniBuff.size()));
	std::vector<char> sjisBuff(WideCharToMultiByte(CP_THREAD_ACP, 0, uniBuff.data(), -1, NULL, 0, NULL, NULL));
	WideCharToMultiByte(CP_THREAD_ACP, 0, uniBuff.data(), static_cast<int>(uniBuff.size()),
						sjisBuff.data(), static_cast<int>(sjisBuff.size()), NULL, NULL);
	return std::string(sjisBuff.begin(), sjisBuff.end()-1);
#else
	return sourceStr;
#endif
}

std::string utils::systemEncodingToUtf8(const std::string &sourceStr)
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	std::string sjisStr = sourceStr;
	//ShiftJISからUnicodeへ変換
	std::vector<wchar_t> uniBuff(MultiByteToWideChar(CP_THREAD_ACP, 0, sjisStr.c_str(),
													 static_cast<int>(sjisStr.size() + 1), NULL, 0));
	MultiByteToWideChar(CP_THREAD_ACP, 0, sjisStr.c_str(), sjisStr.size() + 1,
						uniBuff.data(), static_cast<int>(uniBuff.size()));
	//UnicodeからUTF8へ変換
	std::vector<char> u8Buff(WideCharToMultiByte(CP_UTF8, 0, uniBuff.data(), -1, NULL, 0, NULL, NULL));
	WideCharToMultiByte(CP_UTF8, 0, uniBuff.data(), static_cast<int>(uniBuff.size()),
						u8Buff.data(), static_cast<int>(u8Buff.size()), NULL, NULL);
	// .end()の一つ前はnullで終端されているので-1する
	return std::string(u8Buff.begin(), u8Buff.end()-1);
#else
	return sourceStr;
#endif
}

// 文字列が相対パスならtrue. linux環境ではwindows式絶対パスも絶対パスと認識する。
/*
 * 引数         win環境返り値     lin環境返り値
 * "c:/data"        false             false
 * "data"           true              true
 * /data            true              false
 *
 *
 */
[[deprecated("use std::filesystem::path::is_relative")]]
bool utils::isRelativePath(const std::string &fileName)
{
	// 空白文字列は絶対パスでは無いのでtrueを返す。
	if(fileName.empty()) return true;
	static std::regex absPathPattern(R"(^[a-zA-Z]:)");
	bool isAbsWinPath = std::regex_search(fileName, absPathPattern);

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	return !isAbsWinPath;
#else

	//linux環境でもwindows式絶対パスを絶対パスと認識することにする。
	if(isAbsWinPath) {
		return false;
	} else {
		return fileName.front() != '/';
	}
#endif
}







/*
 *
 * 基本的には物理コア数を使う。
 * 但し物理コア数推定値が正しくない場合は論理コア数の1/2を使う。
 * これは特にWindowsで物理コア数推定がうまく行かないため。(Ryzen 7735Uが3コア扱いになる)
 * ・論理コア数推定値は１以上なら正しいとみなす。
 * ・物理コア数推定値は「２＊物理コア数 > 論理コア数」かつ「論理コア数推定値が正しい」場合正しいとみなす。
 */
size_t utils::guessNumThreads(int n)
{
    if(n >= 0) {
		return static_cast<size_t>(n);
	} else {
        int physicalCoreCount = getPhysicalCoreCounts();
        int logicalCoreCount = getLogicalCoreCounts();
        if(logicalCoreCount > 1) {  // 論理コア数の推定値が正しく得られている場合
            if(2*physicalCoreCount > logicalCoreCount) {
                // 物理コア数の推定値が正しい場合物理コア数を採用
                return physicalCoreCount;
            } else {
                // 物理コア数の推定値が間違いの場合、論理コア数の半分か１
                return (0.5*logicalCoreCount <= 0) ? 1 : 0.5*logicalCoreCount;
            }
        } else {  // 論理コア数の推定値が間違いの場合
            return (physicalCoreCount <= 0) ? 1: physicalCoreCount;
        }
	}
}



bool utils::exists(const std::string &fileName)
{
	// 文字コードを考慮する
	std::ifstream ifs(utf8ToSystemEncoding(fileName));
	return ifs.is_open();
}








std::string utils::getCurrentDirectory()
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	TCHAR dir[MAX_PATH + 1];
    GetCurrentDirectory(MAX_PATH + 1, dir);
    // TCHARは最近のwindowsではもうwchar_tとして良いはず
    std::wstring wstr(dir);
    return  WstoU8s(wstr);  // system encodingからu8に変換して返す。
#else
    // 非windows == unix環境
    // get_current_dir_nameはGNU拡張なのでmacでは使えない。
    //return std::string(get_current_dir_name());
    char dname[static_cast<size_t>(MAXPATHLEN)];
    getcwd(&dname[0], static_cast<size_t>(MAXPATHLEN));
    return std::string(dname);
#endif
}


// windows, dosでの予約済みファイル名を判定する。
// 安全と単純のためcon1.txtみたいなものもtrue判定する。
bool utils::isReservedFileName(const std::string &fileName)
{
	bool retval = false;
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	// 行頭から拡張子/行末までの間が予約済みファイル名なら修正する。
	// このルールはwindowsのみ
	static std::vector<std::regex> regVec{
		std::regex("^(aux)([0-9]{0,1})(\\.*|$)", std::regex_constants::icase),
		std::regex("^(com)([0-9]{0,1})(\\.*|$)", std::regex_constants::icase),
		std::regex("^(con)([0-9]{0,1})(\\.*|$)", std::regex_constants::icase),
		std::regex("^(lpt)([0-9]{0,1})(\\.*|$)", std::regex_constants::icase),
		std::regex("^(nul)([0-9]{0,1})(\\.*|$)", std::regex_constants::icase),
		std::regex("^(prn)([0-9]{0,1})(\\.*|$)", std::regex_constants::icase)
	};
	std::smatch sm;

	for(const auto& reg: regVec) {
        if(std::regex_search(fileName, sm, reg)) return true;
	}
#else
	(void) fileName;
#endif
	return retval;
}


// ファイルシステム的に妥当なファイル名にを取得する。
// 引数にはフルパスではなく個別のファイル名をとる。
std::string utils::toValidEachFileName(const std::string &fileName, bool quiet)
{
	std::string retStr = fileName;
	// latticeで使っているセルには　<>][が含まれているのでそのままファイル名に使ってはだめ。
	// <はwindowsでは使えないし、linux等でもエスケープしないとだめなので面倒。
	// なのでここで置換する。
	// とりあえずlinuxのシェルでエスケープしなくても良い文字に置き換えるべし。
    // 結局使える記号は+-.@くらいしかない
    //
    // あとtetra latticeの場合/が入り得るのでこれも置換する。
	//
	static std::unordered_map<char, char> convMap {
        {',', '.'},
        {'[', '_'},
        {']', '_'},
		{'<', '-'},
        {'>', '-'},
        {'/', '@'}
	};

	for(const auto& convPair: convMap) {
		if(retStr.find(convPair.first) != std::string::npos) {
			std::replace(retStr.begin(), retStr.end(), convPair.first, convPair.second);
		}
	}
	if(!quiet && retStr != fileName) {
		mWarning() << "File name has invalid character(s), changed from"
				   << "\"" + fileName + "\"" << " to "  << "\"" + retStr + "\"";
	}


	// 予約済みファイル名は頭に'x'を付けて修正する。
	if(isReservedFileName(retStr)) {
		auto prev = retStr;
		retStr = "x" + retStr;
		if(!quiet) {
			mWarning() << "File name is reserved by your operation system. changed from "
					   << "\"" + prev + "\" to"  << "\"" + retStr + "\"";
		}
	}
	return retStr;
}

// セキュリティ的にOKなフルパスかチェックする。
// export時にはセル名をファイル名に使うので
// 不当なセル名がリスク発生させるのは良くない。





// ファイルパスからファイル名を取り出す。
std::string utils::getFileName(const std::string &filePath)
{
// NOTE Windowsでも /は使える。が、ユーザーの入力で\を使うことはあるので\を使う
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    const std::string SEPS = "\\";
#else
    const std::string SEPS = "/";
#endif
    std::string::size_type pos = filePath.find_last_of(SEPS);
    if(pos == std::string::npos) {
        return filePath;
    } else {
        return filePath.substr(pos + 1);
    }
}

std::string utils::getDirectoryName(const std::string &filePath)
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    const std::string SEPS = "\\";
#else
    const std::string SEPS = "/";
#endif
    std::string::size_type pos = filePath.find_last_of(SEPS);
    if(pos == std::string::npos) {
        return ".";
    } else {
        return filePath.substr(0, pos);
    }
}






int utils::getPhysicalCoreCounts()
{
    static const int numCores =
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
            getPhysicalCoreCounts_windows();
#elif defined(__linux) || defined(__linux__)
            getPhysicalCoreCounts_linux();
#elif defined(__APPLE__)
            getPhysicalCoreCounts_macos();
#else
            -1;
#endif
    return numCores;
}

int utils::getLogicalCoreCounts()
{
    static const int numCores =
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
            getLogicalCoreCounts_windows();
#elif defined(__linux) || defined(__linux__)
            getLogicalCoreCounts_linux();
#elif defined(__APPLE__)
            getLogicalCoreCounts_macos();
#else
            -1;
#endif
    return numCores;
}

bool utils::isSMTEnabled()
{
    // コア数検知に失敗していたらSMT有効かどうかわからないが、
    // 世の中の大半のPCでは有効化されているだろうからtrueを返す
    auto pcore =getPhysicalCoreCounts(), lcore = getLogicalCoreCounts();
    if(pcore <= 0 || lcore <= 0) return true;
    return pcore != lcore;
}
