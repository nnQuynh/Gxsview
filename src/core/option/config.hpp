/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "core/filesystem_mod.hpp"

#include "core/io/input/mcmode.hpp"
#include "core/image/matnamecolor.hpp"
#include "core/utils/string_utils.hpp"

namespace picojson {
class value;
}




namespace conf {



struct Config {
    struct jkey {
        static constexpr char CONFIG[] = "cuiconfig";
        static constexpr char MODE[] = "mode";
        static constexpr char NUMTHREADS[] = "numThreads";
        static constexpr char VERBOSE[] = "verbose";
        static constexpr char WARNPHITSCOMPAT[] = "warnPhitsCompat";
        static constexpr char NOXSE[] = "noXs";
        static constexpr char TIMEOUTBB[] = "timeoutBB";
        static constexpr char XSDIR[] = "xsdir";
        static constexpr char COLORMAP[] = "colormap";
        static constexpr char COLRATIO[] = "colorRatio";
    };

    using matcolor_map_type = std::map<std::string, img::MaterialColorData, utils::StringNumericLess>;
	Config();
    // sometimes colormap should be merged
    void merge(const Config &config);

    McMode mode;
	bool ipInteractive;
	int numThread;
    bool quiet;
	bool verbose;
	bool warnPhitsIncompatible; // phits互換性警告
	bool noXs;  // 断面積ファイルを読まないフラグ

    /*
     * Maximum color changing ratio.
     * abs(colorChangingRatio) > 1 : do nothing.
     * > 0 : decrease value, depending on density.
     * < 0 : decrease satulation dpending on density.
     */
    double colorChangingRatio;


//	bool useIntegerName;  // 面やセルの名前を整数として扱う
	// BB計算タイムアウト(ms)
	int timeoutBB;
	std::string xsdir; // コマンドラインからxsdirを設定する場合ここにパスを格納。
    // 色情報キーはmaterial名
    matcolor_map_type colorMap;

    // アプリケーション起動後に実行したい(ipモードでの)コマンドを保存する
	std::vector<std::string> initialCommands;

	// 確認のためのstring化ルーチン
    std::string toString() const;
    void procOptions(std::vector<std::string> *args);
	void PrintHelp();

	// json関係 configはGuiConfigから参照される場合とそれ単体で使われる場合がある。
	// ゆえにインターフェイスにはfromFileとfromStringを整備する。
	// toJsonはstreamを引数に採ることでfile,string共用にした。
    picojson::value json() const;
	void dumpJson(std::ostream &os) const;
	static Config fromJsonFile(const std::string &fileName);
	static Config fromJsonString(const std::string &jsonStr);
	static Config fromJsonObject(picojson::object obj);


private:

	// TODO comfile_はinitialcommandsと、colorFileはcolorMapと重複するので削除可能なはず。
	//       前者が確定したら直後に後者を生成し、procOptionsまで待たないようにすれば良い。

	// privateメンバは外部から参照しないこと。（privateだからできないけど）
	std::string comfile_;
	using funcpair_type = std::pair<std::function<void(conf::Config*, const std::string&)>, std::function<std::string(void)>>;
	// オプション設定関数(返:void,引:opt引数stringとConfig*)・オプション説明関数(返：説明文string,引：void)のペアを格納するマップ
    std::map<std::string, funcpair_type> optFuncMap_;
    std::shared_ptr<std::filesystem::path> colorFile; // 色指定ファイル(あれば)

	picojson::value colorMapJsonValue()const;
//	static std::map<std::string, img::MatNameColor> colorMapFromJsonString(const std::string &jsonStr);
    static matcolor_map_type colorMapFromJsonObject(picojson::object obj);

};


}  // end namespace conf
#endif // CONFIG_HPP
