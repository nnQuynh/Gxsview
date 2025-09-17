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
#include<sys/sysinfo.h>  // メモリ関係(linux)
#elif defined(__APPLE__)
// mac固有
#endif

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
// Windows固有
#else
// Linux/mac共通
#include <sys/param.h>  // パスの最高バイト数 (linux/mac)
#include <unistd.h>       // ファイルシステム関係(linux/mac)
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




// system依存したメモリ両検知関数

#ifdef __APPLE__
#include <sys/types.h>
#include <sys/sysctl.h>
#include <mach/mach.h>
#include <mach/vm_statistics.h>
#include <mach/mach_types.h>
#include <mach/mach_init.h>
#include <mach/mach_host.h>

unsigned long getMacTotalMem()
{
//    xsw_usage vmusage;
//	size_t size = sizeof(vmusage);
//	if( sysctlbyname("vm.swapusage", &vmusage, &size, NULL, 0) != 0 ) {
//		mWarning() << "Initializing vmusage failed";
//		return 0;
//	} else {
//        // これは全部０しか返さないからダメ。
//		mDebug() << "virtual memory usage, total, avail, used===" << vmusage.xsu_total << vmusage.xsu_avail << vmusage.xsu_used;

    vm_size_t pagesize = 0;
    host_page_size(mach_host_self(), &pagesize);
    mach_msg_type_number_t count = HOST_VM_INFO_COUNT;
    vm_statistics_data_t vmstat;
    if(KERN_SUCCESS != host_statistics(mach_host_self(), HOST_VM_INFO, (host_info_t)&vmstat, &count)) {
        mWarning() << "Initializing vmstat failed";
        return 0;
    } else {
        // 物理メモリサイズ
//        mDebug() << "free, active, inactive, wired===" << vmstat.free_count*pagesize << vmstat.active_count*pagesize
//                 << vmstat.inactive_count*pagesize << vmstat.wire_count*pagesize;
        auto totalmem = static_cast<unsigned long>(vmstat.free_count + vmstat.active_count + vmstat.inactive_count + vmstat.wire_count)
                * static_cast<unsigned long>(pagesize);
        return totalmem*9.5367E-7; // 9.5367E-7 = 1/(1024*1024)
    }

}
unsigned long getMacAvailMem()
{
    vm_size_t pagesize = 0;
    host_page_size(mach_host_self(), &pagesize);
    mach_msg_type_number_t count = HOST_VM_INFO_COUNT;
    vm_statistics_data_t vmstat;
    if(KERN_SUCCESS != host_statistics(mach_host_self(), HOST_VM_INFO, (host_info_t)&vmstat, &count)) {
        mWarning() << "Initializing vmstat failed";
        return 0;
    } else {
        auto freemem = (static_cast<unsigned long>(vmstat.free_count) + static_cast<unsigned long>(vmstat.inactive_count))
                * static_cast<unsigned long>(pagesize);
        //auto freemem = static_cast<unsigned long>(vmstat.free_count) * static_cast<unsigned long>(pagesize);
        return freemem*9.5367E-7; // 9.5367E-7=1/(1024*1024)
    }

}
// top による取得。vm_statistics_data_tと比べてどうなのか忘れた。(unsigned long)vmstat.free_count * (unsigned long)vmusage.xsu_pagesize;
// top -l 1 | grep PhysMem: | awk '{print $6}' みたいな方法
#include <cstdio>
#include <regex>
unsigned long getMacFreeMem3()
{
    // megaに換算するときの因子
    static std::unordered_map<std::string, double> fMap{
        {"k", 1e-3}, {"K", 1e-3}, {"M", 1.0}, {"m", 1.0}, {"G", 1e+3}, {"g", 1e+3}
    };
    // top -l 1 | grep PhysMem: | awk '{print $6}' ベースの評価
    char filePath[] = "/tmp/asdfasdfsaXXXXXX";
    auto fd =mkstemp(filePath);
    if(fd == -1) {
        // error
        mWarning() << "mkstemp failed.";
        return 0;
    }
    std::string tmpFileName = std::string(filePath);
    std::string command = std::string("top -l 1 |grep PhysMem: > ") + tmpFileName;
    std::system(command.c_str());
    std::ifstream ifs(tmpFileName.c_str());
    if(ifs.fail()) {
        mWarning() << "Openning tmp file =" << tmpFileName << "failed.";
        return 0;
    }
    std::string buff;
    std::getline(ifs, buff);
    ifs.close();
    std::remove(tmpFileName.c_str());
    static const std::regex memRegex(R"(, ([0-9]+)([kKmMgG]) unused)");
    std::smatch sm;
    if(std::regex_search(buff, sm, memRegex)) {
        return static_cast<unsigned long>(std::stoul(sm.str(1))*fMap.at(sm.str(2)));
    } else {
        mDebug() << "no mem data found in str===" << buff;
        return 0;
    }
}

#elif defined(__linux) || defined(__linux__)

// sysinfoを利用したメモリ使用量検知関数。
// sysinfoを使っているのでcachedな分が入っておらず過小評価になる。
unsigned long getLinuxAvailMemMB1()
{
	static struct sysinfo memInfo;
	sysinfo (&memInfo);
	return (memInfo.freeram + memInfo.bufferram)/1048576; // divide by 1024*1024 = 1048576
}

unsigned long getLinuxAvailMemMB2()
{
	unsigned long freemem;
	// sysinfoではcachedメモリの量を検知できないので/proc/meminfoを使う
	// MBへ換算するためのfactor
	static const std::unordered_map<std::string, double> toMBFactors {
		{"B", 1.0/1024*1024}, {"kB", 1.0/1024}, {"MB", 1}, {"GB", 1e+3}
	};
	std::ifstream memIfs("/proc/meminfo");
	if(memIfs.fail()) {
	// /proc/meminfoがアクセス不能ならsysinfoを使う。
		mWarning() << "/proc/meminfo is not available. Sysinfo is used instead.";
		return getLinuxAvailMemMB1();
	}

	std::string tmpStr, unitStr;
	while(memIfs >> tmpStr) {
		if(tmpStr == "MemAvailable:") {
			if(memIfs >> freemem && memIfs >> unitStr) {
				try {
					return freemem*toMBFactors.at(unitStr);
				} catch (...) {
					mWarning() << "no unit string found in /proc/meminfo, Sysinfo is used instead.";
					return getLinuxAvailMemMB1();
				}
			} else {
				mWarning() << "no \"MemTotal:\" entry. getAvailMemMB failed. Sysinfo is used instead.";
				return getLinuxAvailMemMB1();
			}
		}
		// ignore rest of the line
		memIfs.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	}
	mWarning() << "No valid entry for mem available found. Sysinfo is used instead.";
	return getLinuxAvailMemMB1();;
}

#endif

unsigned long utils::getAvailMemMB(){
	unsigned long freemem = 0;
#if defined(__linux) || defined(__linux__)
	freemem = getLinuxAvailMemMB2();

#elif  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	MEMORYSTATUSEX statex;
	statex.dwLength = sizeof (statex);
	GlobalMemoryStatusEx(&statex);
	freemem = static_cast<unsigned long>(statex.ullAvailPhys/1048576);
#else
    //freemem = getMacFreeMem3();
    freemem = getMacAvailMem();
#endif

	// mingw32のように64bitOS上で32ビットアプリを走らす場合2GBが上限となる
#if defined(__i386__)
	return (freemem > 2048) ? 2048 : freemem;
#else
	return freemem;
#endif
}

unsigned long utils::getTotalMemMB()
{
	unsigned long totalmem = 0;
#if defined(__linux) || defined(__linux__)
	static struct sysinfo memInfo;
	sysinfo (&memInfo);
	totalmem = memInfo.totalram/1048576; // divide by 1024*1024 = 1048576
#elif  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	MEMORYSTATUSEX statex;
	statex.dwLength = sizeof (statex);
	GlobalMemoryStatusEx(&statex);
	totalmem = static_cast<unsigned long>(statex.ullTotalPhys/1048576);
#else
	totalmem = getMacTotalMem();
#endif


#if defined(__i386__)
	return (totalmem > 2048) ? 2048 : totalram;
#else
	return totalmem;
#endif

}


size_t utils::guessNumThreads(int n)
{
	if(n == 0) {
		return 0;
	} else if(n > 0) {
		return static_cast<size_t>(n);
	} else {
		auto guess = std::thread::hardware_concurrency();
		if(guess <= 0) {
			return 1;
		} else {
			return guess;
		}
	}
}



bool utils::exists(const std::string &fileName)
{
	// 文字コードを考慮する
	std::ifstream ifs(utf8ToSystemEncoding(fileName));
	return ifs.is_open();
}




// windows下でのcodepage変換
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)

// wstring(sytem encoding)からstring(utf-8)への変換
std::string utils::WstoU8s(const std::wstring &wstr)
{
	return toMultiString<CP_UTF8>((const LPWSTR)wstr.data(), wstr.size());
}
#endif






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

