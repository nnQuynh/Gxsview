/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GUICONFIG_HPP
#define GUICONFIG_HPP

#include <QString>
#include <QStringList>

// GUI設定クラス。CUI設定を内包する。
#include "core/option/config.hpp"
#include "core/io/input/mcmode.hpp"
#include "component/picojson/picojson.h"
#include "gui/config/gradation.hpp"

namespace gconf{

struct GuiConfig
{
    //std::map<std::string, img::MaterialColorData, utils::StringNumericLess>;
    using matcolor_map_type = conf::Config::matcolor_map_type;
public:
    struct jkey{
        static constexpr char GUICONFIG[] = "guiConfig";
        static constexpr char BGGRADATION[] = "bgGradation";
        static constexpr char BGCOLOR3D[] = "bgColor3D";
        static constexpr char BGCOLOR3D_2[] = "bgColor3D_2";
        static constexpr char GRIDCOLOR3D[] = "gridColor3D";
        static constexpr char BGTEXTUREFILENAME[] = "bgTextureFileName";
        static constexpr char CSSNAME[] = "cssName";
        static constexpr char LANGNAME[] = "langName";
        static constexpr char RESTORESTATE[] = "restoreState";
        static constexpr char CLEARSTATEFILE[] = "clearStateFile";
        static constexpr char AMBIENTINTENSITY[] = "ambientLightIntensity";
        static constexpr char DIFFUSEINTENSITY[] = "diffuseLightIntensity";
        static constexpr char MAXINFOLINES[] = "maxInfoLines";
        static constexpr char INFOFONTSIZE[] = "infoFontSize";
    };

    static bool isSameColor(const GuiConfig &gc1, const GuiConfig &gc2);

	GuiConfig();
    void merge(const GuiConfig &gconf);

    // メンバ
	// 3Dビューの背景色(これはCUIでは使わないのでこちらで保持する。)
    Gradation bgGradation;
	img::Color bgColor3D;
    img::Color bgColor3D_2;  // グラデーション用の２番めの色
    img::Color gridColor3D;
    QString bgTextureFileName;  // 背景画像のファイル名
    int diffuseLightIntensity;  // 拡散光の強度[0,255]
    int ambientLightIntensity;  // 環境光の強度[0,255]
	conf::Config cuiConfig;
    QString cssName;
    QString langName;
    bool restoreState;  // 起動時に状態ファイルから復元を行う  // saveStateもまとめた。
    bool clearStateFile;  // 起動時に状態ファイルを削除する。コマンドラインオプションで指定。
    int port;  // 使用するTCPポート
    QStringList allowedHosts;  // 接続許可されるホストのリスト
    // 3dビュー内に表示するセル情報の最大行数
    int maxInfoLines;
    int infoFontSize;

    // Detailedで追加した要素



    // メソッド
    McMode mcMode() const {return cuiConfig.mode;}
	std::string toString() const;

	// json関係
	picojson::value jsonValue() const;
    void dumpJson(std::ostream &os) const;
    static GuiConfig fromJsonObj(const picojson::object &obj);
	static GuiConfig fromJsonFile(const std::string &fileName);
	static GuiConfig fromJsonString(const std::string &jsonStr);

private:



};


}  // end namespace gconf

#endif // GUICONFIG_HPP
