/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "color_utils.hpp"

#include <algorithm>
#include <memory>
#include <vector>
#include <regex>
#include <unordered_set>
#include "core/image/color.hpp"
#include "core/image/matnamecolor.hpp"
#include "core/io/input/dataline.hpp"
#include "core/utils/message.hpp"
#include "core/utils/string_utils.hpp"
#include "core/option/config.hpp"

// 文字列vectorからパレットを作成する。
// 文字列は具体的にはphitsのmat name colorセクションの文法を採用する。
// キーは材料名 M1なら"1"
conf::Config::matcolor_map_type utils::fromCardsToMap(const std::list<inp::DataLine> &inputData)
{
    if(inputData.empty()) throw std::invalid_argument("Too few data for mat color section");

    std::string colNameLine;
    // 最初の行がタイトル行でなければデフォルトタイトル行を追加。
    std::vector<std::string> firstDataBlocks = utils::splitString(" ", inputData.cbegin()->data, true);
    bool hasTitleLine = true;
    if(std::regex_search(firstDataBlocks.front(), std::regex(R"(mat|name|size|color)", std::regex::icase))) {
        colNameLine = inputData.cbegin()->data;
        hasTitleLine = true;
    } else {
        colNameLine = "mat name color";
        hasTitleLine = false;
    }
    // 最初の行はテーブルのタイトル(mat) と (name size color)
    utils::tolower(&colNameLine);
//    mDebug() << "colNameLine===========" << colNameLine;
    // mat-name-color-size行のデータ
    std::vector<std::string> mncsParams = utils::splitString(" ", colNameLine, true);

    // mat-name-col-size行は mat name color size non 以外を含まない。
    static std::unordered_set<std::string> validKeywords{"mat", "name", "color", "size", "non"};
    for(size_t i = 0; i < mncsParams.size(); ++i) {
        if(validKeywords.find(mncsParams.at(i)) == validKeywords.cend()) {
            throw std::invalid_argument(utils::location(inputData.cbegin()->pos())
                                        + " parameters should be mat name col size or none. param ="
                                        + mncsParams.at(i));
        }
    }
    /*
     *  列名指定行のエラーチェック
     * ☓最小はmatとcolorの2行構成
     * ○最小はmatとnameのケースもある。
     * 必須なのはnameかcolorどちらか。
     */
    auto it = inputData.cbegin();
    if(mncsParams.size() < 2) {
        throw std::invalid_argument(utils::location(it->pos()) + " Invalid mat-name-color-size definition line. data = " + colNameLine);
    } else if(mncsParams.front() != "mat") {
        throw std::invalid_argument(utils::location(it->pos()) + " mat-name-color-size line should be start with \"mat\". data = " + colNameLine);
    }
    // 列名指定行の要素チェック. matは既に確認済みなので name, size, colorの順番と漏れがないことを調べる。
    // "non"で読み飛ばす列を指定できる → name size col以外読み込まないからほっとけばいい。
    // "color", "name"のどちらかのみという場合も合法
    auto nameIt = std::find(mncsParams.cbegin(), mncsParams.cend(), "name");
    auto sizeIt = std::find(mncsParams.cbegin(), mncsParams.cend(), "size");
    auto colorIt = std::find(mncsParams.cbegin(), mncsParams.cend(), "color");


    if(nameIt == mncsParams.cend() && colorIt == mncsParams.cend()) {
        throw std::invalid_argument(std::string("At least, name or color entry is required in mat-size-name-color line. data = ")
                                    + colNameLine);
    }
    size_t matIndex = 0;
    bool hasName = nameIt != mncsParams.cend();
    bool hasSize = sizeIt != mncsParams.cend();
    bool hasColor = colorIt != mncsParams.cend();
    size_t nameIndex = !hasName ? 0 :  std::distance(mncsParams.cbegin(), nameIt);
    size_t sizeIndex = !hasSize ? 0 : std::distance(mncsParams.cbegin(), sizeIt);
    size_t colorIndex = !hasColor ? 0 : std::distance(mncsParams.cbegin(), colorIt);

    // ColorPaletteでは材料名と材料インデックスは1対1対応。材料インデックスと色は多対一
    // Phitsでいう材料番号とは材料名であることに注意。
    //          材料番号    表示名       フォントサイズ  色
    conf::Config::matcolor_map_type matMap;
    if(hasTitleLine) ++it; // mat-name-colorセクションに"mat name title"のようなタイトル行があった場合１行(タイトル行)飛ばし
    while(it != inputData.cend()) {
        if(it->data.find_first_not_of(" \t") == std::string::npos) continue;
        // これで括弧でのクオートを有効にして分割。
        auto params = utils::splitString(std::make_pair('{', '}'), " ", it->data, true);
        if(params.size() != mncsParams.size()) {
            throw std::invalid_argument(utils::location(it->pos()) + " Size of mat-name-size-color input and that of data line are different.");
        }

        // クオート外しと n-m展開
        for(auto& param: params) {
            param = utils::expandRangeString(param);  // n-m展開を先にする必要がある。
            param = utils::dequote(std::make_pair('{', '}'), param, true);
        }
        auto matNames = utils::splitString(" ", params.at(matIndex), true);
        for(const auto& mname: matNames) {
            std::string printName = !hasName ? "" : params.at(nameIndex);
            double printSize = !hasSize ? 1  : utils::stringTo<double>(params.at(sizeIndex));
            std::shared_ptr<const img::Color> colorPtr = !hasColor ? nullptr
                                                            : std::make_shared<const img::Color>(img::Color::fromPhitsString(params.at(colorIndex)));
//            mDebug() << "Color =====" << mname << "is created.  Is mat-name-color ?===" << true;
            matMap.emplace(std::make_pair(mname, img::MaterialColorData(mname, printName, printSize, colorPtr)));
        }
        ++it;
    }

//    for(const auto&dat: matMap)  mDebug() << "matColorName ===" << dat.second.toString();

    return matMap;
}
