/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "macfont_utils.hpp"

#if defined(__APPLE__)

#include <algorithm>
#include <regex>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <QApplication>
#include <QFontDatabase>
#include <QStandardPaths>
#include <QStringList>
#include <QDirIterator>
#include <QDebug>
#include "core/utils/message.hpp"

int guessWeightFromFileName(const std::string &fileName)
{
    // If font file name contains "W[0-9]+" this number may be weight.
    std::smatch sm;
    if(std::regex_search(fileName, sm, std::regex(R"(w([0-9]+))", std::regex::icase))) {
        int weight = std::stoi(sm.str(1))*10;
        return (weight > 100) ? 100 : weight; // QFont::weight's range is [0-100]
    }

    static const std::vector<std::pair<QFont::Weight, std::regex>> regWeightList
    {
        {QFont::Thin, std::regex("thin", std::regex::icase)},
        {QFont::ExtraLight, std::regex("extralight", std::regex::icase)},
        {QFont::Light, std::regex("light", std::regex::icase)},
        {QFont::Normal, std::regex("normal", std::regex::icase)},
        {QFont::Medium, std::regex("medium", std::regex::icase)},
        {QFont::DemiBold, std::regex("demibol", std::regex::icase)},
        {QFont::ExtraBold, std::regex("extrabol", std::regex::icase)},
        {QFont::Black, std::regex("black", std::regex::icase)},
        {QFont::Bold, std::regex("bol", std::regex::icase)},
    };

    for(const auto &regPair: regWeightList) {
        if(std::regex_search(fileName, regPair.second)) {
            return regPair.first;
        }
    }
    return QFont::Normal;
}

int guessStretchFromFileName(const std::string &fileName)
{
    static const std::vector<std::pair<QFont::Stretch, std::regex>> regStretchList
    {
        {QFont::UltraCondensed, std::regex("ultracondensed", std::regex::icase)},
        {QFont::ExtraCondensed, std::regex("extracondensed", std::regex::icase)},
        {QFont::SemiCondensed, std::regex("semicondensed", std::regex::icase)},
        {QFont::Condensed, std::regex("condensed", std::regex::icase)},
        {QFont::Unstretched, std::regex("unstretched", std::regex::icase)},
        {QFont::SemiExpanded, std::regex("semiexpanded", std::regex::icase)},
        {QFont::ExtraExpanded, std::regex("extraexpanded", std::regex::icase)},
        {QFont::UltraExpanded, std::regex("ultraexpanded", std::regex::icase)},
        {QFont::Expanded, std::regex("expanded", std::regex::icase)},
    };
    for(const auto &regPair: regStretchList) {
        if(std::regex_search(fileName, regPair.second)) {
            return regPair.first;
        }
    }
    return QFont::AnyStretch;
}

bool guessSlantFromFileName(const std::string &fileName)
{
    return std::regex_search(fileName, std::regex("italic"));
}

std::unordered_multimap<std::string, std::tuple<int, int, bool, std::string>> createFontFileMap()
{
    std::unordered_multimap<std::string, std::tuple<int, int, bool, std::string>> fontFileMap;

    QStringList fontDirNames = QStandardPaths::standardLocations(QStandardPaths::FontsLocation);
    // The subfolders of
    //    /System/Library/AssetsV2/com_apple_MobileAsset_Font6
    //    /System/Library/AssetsV2/com_apple_MobileAsset_Font7
    // should be added.
    fontDirNames << "/System/Library/AssetsV2/com_apple_MobileAsset_Font6";
    fontDirNames << "/System/Library/AssetsV2/com_apple_MobileAsset_Font7";


    for(const auto &dirName: fontDirNames) {
//        mDebug() << "dirname===" << dirName;
        QDirIterator it  (dirName , QStringList() << "*.ttf" << "*.otf" << "*.ttc", QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
//            qDebug() << it.next();
            QString qFileName = it.next();
            auto index = QFontDatabase::addApplicationFont(qFileName);
            if(index > 0) {
                QStringList names = QFontDatabase::applicationFontFamilies(index);
//                qDebug() << "Font file ===" << qFileName << "families===" << names;
                std::string fileName = qFileName.toStdString();
                // weightの推定
                int weight = guessWeightFromFileName(fileName);
                int stretch = guessStretchFromFileName(fileName);
                bool slant =  guessSlantFromFileName(fileName);

                for(const auto &familyName: names) {
                    fontFileMap.emplace(familyName.toStdString(), std::make_tuple(weight, stretch, slant, fileName));
                }
            }
        }
    }
    return fontFileMap;
}


// Hiragino sans -> /System/Library/Fonts/ヒラギノ角ゴシック W5.ttc　Unicode black square NG
// "Apple SD Gothic Neo" -> /System/Library/Fonts/AppleSDGothicNeo.ttc
// QFont() -> .AppleSystemUIFont はOSのバージョンによる。最近のではSF Unicode black square NG
std::string getDefaultFont()
{
    static const std::string ALTERNATIVE_FONT_FILE = "/System/Library/Fonts/AppleSDGothicNeo.ttc";
    static std::unordered_map<std::string, std::string> fontFileMap{

        {"ja", "/System/Library/Fonts/AppleSDGothicNeo.ttc"}
    };

    QString langName = QLocale::system().name();		// "ja_JP"
    langName.truncate(langName.lastIndexOf('_'));      // "ja"

    auto it = fontFileMap.find(langName.toStdString());
    return (it != fontFileMap.end()) ? fontFileMap.at(langName.toStdString()) : ALTERNATIVE_FONT_FILE;
}

std::string macGetFontFilePath(const QFont &font)
{
    const static std::string DEFAULT_FONT_FILE = getDefaultFont();
    // フォント名とファイル名の対応マップを作る
    // family名をキーにして tuple<intウェイト, intストレッチ, bool斜体, string>を値にしたmultimapを作る。
    using tuple_type = std::tuple<int, int, bool, std::string>;
    static std::unordered_multimap<std::string, tuple_type> fontFileMap = createFontFileMap();

    // Select a best matched font file.
    // 1. family
    auto itPair = fontFileMap.equal_range(font.family().toStdString());
    if(itPair.first == fontFileMap.end()) {
        mWarning() << "Font file not found for the familly = " << font.family();
        return DEFAULT_FONT_FILE;
    }

    // Sorting font **STABLY** by stretch, weight, slant then return the first element.
    std::vector<tuple_type> validData;
    for(auto it = itPair.first; it != itPair.second; ++it) validData.emplace_back(it->second);

    int stretch = font.stretch();
    std::stable_sort(validData.begin(), validData.end(),
              [stretch](const tuple_type &t1, const tuple_type &t2) {
                return std::abs(stretch - std::get<1>(t1)) < std::abs(stretch - std::get<1>(t2));
              }
    );

    int weight = font.weight();
    std::stable_sort(validData.begin(), validData.end(),
              [weight](const tuple_type &t1, const tuple_type &t2) {
                return std::abs(weight - std::get<0>(t1)) < std::abs(weight - std::get<0>(t2));
              }
    );
    bool slant = font.italic();
    std::stable_sort(validData.begin(), validData.end(),
              [slant](const tuple_type &t1, const tuple_type &t2) {
                bool b1 = std::get<2>(t1), b2 = std::get<2>(t2);
                if(b1 == slant) {
                    return false;
                } else if(b2 == slant) {
                    return true;
                } else {
                    return false;
                }
              }
    );
    return std::get<3>(validData.front());
}
#else
std::string macGetFontFilePath(const QFont &font)
{
	(void)font;
    return "";
}
#endif
