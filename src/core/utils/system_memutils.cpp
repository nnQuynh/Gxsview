/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "system_memutils.hpp"

#include <fstream>

// ヘッダのインクルード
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
    #include <cstdio>
    #include <regex>
    #include <sys/types.h>
    #include <sys/sysctl.h>
    #include <mach/mach.h>
    #include <mach/vm_statistics.h>
    #include <mach/mach_types.h>
    #include <mach/mach_init.h>
    #include <mach/mach_host.h>
#endif

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    // Windows固有
	#include <windows.h>
    #include <psapi.h>  // Process Status API for windows
#else
    // Linux/mac共通
    #include <sys/types.h>
    #include <unistd.h>     // ファイルシステム関係(linux/mac)
#endif


#include "core/utils/message.hpp"


namespace {
constexpr double BtoMB = 1.0/(1024*1024);
std::unordered_map<std::string, double> getToMBFactors()
{
    static const std::unordered_map<std::string, double> toMBFactors {
        {"B", BtoMB}, {"kB", 1.0/1024}, {"MB", 1}, {"GB", 1e+3}
    };
    return toMBFactors;
}

// system依存したメモリ両検知関数

#ifdef __APPLE__
unsigned long getMacTotalMem()
{
    int mib[2];
    int64_t physical_memory;
    size_t length;

    // Get the Physical memory size
    mib[0] = CTL_HW;
    mib[1] = HW_MEMSIZE;
    length = sizeof(int64_t);
    sysctl(mib, 2, &physical_memory, &length, NULL, 0);
    return static_cast<long>(physical_memory*BtoMB);
}

long getMacAvailMem_byVMinfo()
{
    vm_size_t pagesize = 0;
    host_page_size(mach_host_self(), &pagesize);
    mach_msg_type_number_t count = HOST_VM_INFO_COUNT;
    vm_statistics_data_t vmstat;
    if(KERN_SUCCESS != host_statistics(mach_host_self(), HOST_VM_INFO, (host_info_t)&vmstat, &count)) {
        mWarning() << "Initializing vmstat failed";
        return -1;
    } else {
        auto freemem = (vmstat.free_count + vmstat.inactive_count)*pagesize;
        return freemem*BtoMB; //
    }
}

// top による取得。vm_statistics_data_tと比べてどうなのか忘れた。(unsigned long)vmstat.free_count * (unsigned long)vmusage.xsu_pagesize;
// top -l 1 | grep PhysMem: | awk '{print $6}' みたいな方法

long getMacFreeMem3()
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
        return -1;
    }
    std::string tmpFileName = std::string(filePath);
    std::string command = std::string("top -l 1 |grep PhysMem: > ") + tmpFileName;
    std::system(command.c_str());
    std::ifstream ifs(tmpFileName.c_str());
    if(ifs.fail()) {
        mWarning() << "Openning tmp file =" << tmpFileName << "failed.";
        return -1;
    }
    std::string buff;
    std::getline(ifs, buff);
    ifs.close();
    std::remove(tmpFileName.c_str());
    static const std::regex memRegex(R"(, ([0-9]+)([kKmMgG]) unused)");
    std::smatch sm;
    if(std::regex_search(buff, sm, memRegex)) {
        return static_cast<long>(std::stol(sm.str(1))*fMap.at(sm.str(2)));
    } else {
        mDebug() << "no mem data found in str===" << buff;
        return -1;
    }
}

#elif defined(__linux) || defined(__linux__)

// sysinfoを利用したメモリ使用量検知関数。
// sysinfoを使っているのでcachedな分が入っておらず過小評価になる。
long getLinuxAvailMemMB_bySysinfo()
{
    static struct sysinfo memInfo;
    sysinfo (&memInfo);
    return (memInfo.freeram + memInfo.bufferram)*BtoMB; // divide by 1024*1024 = 1048576
}



long getLinuxAvailMemMB_byMeminfo()
{
    long freemem;
    // sysinfoではcachedメモリの量を検知できないので/proc/meminfoを使う
    // MBへ換算するためのfactor
    static const std::unordered_map<std::string, double> toMBFactors = getToMBFactors();

    std::ifstream memIfs("/proc/meminfo");
    if(memIfs.fail()) {
    // /proc/meminfoがアクセス不能ならsysinfoを使う。
        mWarning() << "/proc/meminfo is not available. Sysinfo is used instead.";
        return getLinuxAvailMemMB_bySysinfo();
    }

    std::string tmpStr, unitStr;
    while(memIfs >> tmpStr) {
        if(tmpStr == "MemAvailable:") {
            if(memIfs >> freemem && memIfs >> unitStr) {
                try {
                    return freemem*toMBFactors.at(unitStr);
                } catch (...) {
                    mWarning() << "no unit string found in /proc/meminfo, Sysinfo is used instead.";
                    return getLinuxAvailMemMB_bySysinfo();
                }
            } else {
                mWarning() << "no \"MemTotal:\" entry. getAvailMemMB failed. Sysinfo is used instead.";
                return getLinuxAvailMemMB_bySysinfo();
            }
        }
        // ignore rest of the line
        memIfs.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    mWarning() << "No valid entry for mem available found. Sysinfo is used instead.";
    return getLinuxAvailMemMB_bySysinfo();;
}
#endif


}  // end anonymous namespace





int utils::getCurrentPID()
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    return static_cast<int>(GetCurrentProcessId());
#else  // macでもgetpidは使えるはず
    return static_cast<int>(getpid());
#endif
}

long utils::getAvailMemMB(){
    long freemem = 0;
#if defined(__linux) || defined(__linux__)
    freemem = getLinuxAvailMemMB_byMeminfo();

#elif  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    MEMORYSTATUSEX statex;
    statex.dwLength = sizeof (statex);
    GlobalMemoryStatusEx(&statex);
    freemem = static_cast<unsigned long>(statex.ullAvailPhys/1048576);
#else
    //freemem = getMacFreeMem3();
    freemem = getMacAvailMem_byVMinfo();
#endif

    // mingw32のように64bitOS上で32ビットアプリを走らす場合2GBが上限となる
#if defined(__i386__)
    return (freemem > 2048) ? 2048 : freemem;
#else
    return freemem;
#endif
}



long utils::getTotalMemMB()
{
    long totalmem = 0;
#if defined(__linux) || defined(__linux__)
    static struct sysinfo memInfo;
    sysinfo (&memInfo);
    totalmem = memInfo.totalram*BtoMB; // coverting Byte to MB
#elif  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    MEMORYSTATUSEX statex;
    statex.dwLength = sizeof (statex);
    GlobalMemoryStatusEx(&statex);
	static const std::unordered_map<std::string, double> factors = getToMBFactors();
	totalmem = static_cast<long>(statex.ullTotalPhys*factors.at("B"));
#else
    totalmem = getMacTotalMem();
#endif

#if defined(__i386__)
    return (totalmem > 2048) ? 2048 : totalram;
#else
    return totalmem;
#endif
}


long utils::getProcessMemMB()
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    // windowsはhttps://learn.microsoft.com/ja-jp/windows/win32/psapi/collecting-memory-usage-information-for-a-process参照
    HANDLE hProc = GetCurrentProcess();
    PROCESS_MEMORY_COUNTERS_EX pmc;
    BOOL isSuccess = GetProcessMemoryInfo(
        hProc,
        (PROCESS_MEMORY_COUNTERS*)&pmc,
        sizeof(pmc));
    CloseHandle(hProc);

    if (isSuccess == FALSE) {
        return -1;
    } else {
        return static_cast<long>(pmc.PrivateUsage*BtoMB);
    }
#elif defined(__APPLE__)
    struct task_basic_info basic_info;
    mach_msg_type_number_t t_info_count = TASK_BASIC_INFO_COUNT;
    kern_return_t status;

    status = task_info(current_task(), TASK_BASIC_INFO,
                       (task_info_t)&basic_info, &t_info_count);

    if (status != KERN_SUCCESS) return -1;
    return static_cast<long>(basic_info.resident_size*BtoMB);


#else  // macでもgetpidは使えるが/procは無い
    static const long sz = getpagesize();  // bytes per a page
    auto pid = getCurrentPID();
    std::string statmPath = "/proc/" + std::to_string(pid) + "/statm";
    std::ifstream ifs(statmPath.c_str());
    if(ifs.fail()) {
        return -1;
    } else {
        std::string buff;
        ifs >> buff;  // これは仮想メモリ使用量(unit:pages)
        ifs >> buff;  // これが実メモリ使用量(unit:pages)
        return static_cast<long>(std::stol(buff)*sz*BtoMB);
    }
#endif
}



