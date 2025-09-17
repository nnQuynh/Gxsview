/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "linfont_utils.hpp"


#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER) || defined(__APPLE__)
std::string linGetFontFilePath(const QFont &font)
{
	(void)font;
    return "";
}
#else

// ここから非windows,非mac
#include <map>
#include <tuple>
#include <fontconfig/fontconfig.h>
#include "core/utils/message.hpp"

// familyをキーにした タプル(slant, weight, fontfile名)のマルチマップ
std::multimap<std::string, std::tuple<int, int, std::string>> makeFontMap()
{
    // この辺参照
    // https://stackoverflow.com/questions/10542832/how-to-use-fontconfig-to-get-font-list-c-c/14634033
    std::multimap<std::string, std::tuple<int, int, std::string>> fontmap;
    FcConfig* config = FcInitLoadConfigAndFonts();
    FcPattern* pat = FcPatternCreate();
    //FcObjectSet* os = FcObjectSetBuild (FC_FAMILY, FC_STYLE, FC_LANG, FC_FILE, (char *) 0);
    FcObjectSet* os = FcObjectSetBuild (FC_FAMILY, FC_STYLE, FC_LANG, FC_FILE, FC_SLANT, FC_WEIGHT, (char *) 0);
    FcFontSet* fs = FcFontList(config, pat, os);
    //printf("Total matching fonts: %d\n", fs->nfont);
    for (int i=0; fs && i < fs->nfont; ++i) {
        FcPattern* font = fs->fonts[i];
        // FcChar8 は要するに8bit unsigned char
        // char* から std::string へはコンストラクタに与えれば変換可能。
        FcChar8 *file, *style, *family;
        int slant, weight;
        if (FcPatternGetString(font, FC_FILE, 0, &file) == FcResultMatch &&
            FcPatternGetString(font, FC_FAMILY, 0, &family) == FcResultMatch &&
            FcPatternGetString(font, FC_STYLE, 0, &style) == FcResultMatch &&
            FcPatternGetInteger(font, FC_SLANT, 0, &slant) == FcResultMatch &&
            FcPatternGetInteger(font, FC_WEIGHT, 0, &weight) == FcResultMatch)
        {
            //printf("Filename: %s (family %s, style %s, slant %d, weight %d)\n", file, family, style, slant, weight);
            //mDebug() << "making font file list, file===" << std::string(reinterpret_cast<char*>(file)) << "added to mup";
            fontmap.emplace(std::string(reinterpret_cast<char*>(family)),
                            std::make_tuple(slant, weight, std::string(reinterpret_cast<char*>(file))));
        }
    }
    if (fs) FcFontSetDestroy(fs);
    return fontmap;
}

// フォントのファミリー名をキーにした、slant, weight, ファイル名のタプルを保存するマルチマップを返す
const std::multimap<std::string, std::tuple<int, int, std::string>> &getFontFileMap()
{
    static const std::multimap<std::string, std::tuple<int, int, std::string>> fontmap = makeFontMap();
    return fontmap;
}


std::string linGetFontFilePath(const QFont &font)
{
    try {
        /*
         * QFont::family()の返すファミリー名は実際にはfc-matchにかけないと正準なファミリー名にならない。
         * 例えばLinuxではQFont().family()は"Sans"を返すがSansの実体をfc-match Sansで調べるとVLゴシックと出る。
         * fontconfigのフォントリストはVLゴシックで調べる必要がある。
         */
        //mDebug() << "fontデータ==" << font.toString() << "に対応するファイルを探索";
        std::string canonicalFamilyName = font.family().toStdString();
        // マッチング処理
        FcPattern *pat;
        FcFontSet *fs;
        FcResult result;

        pat = FcNameParse ((FcChar8 *) font.family().toStdString().c_str());
        if (!pat){
            mWarning() << "Unable to parse the pattern =" << font.family();
        }

        FcConfigSubstitute(0, pat, FcMatchPattern);
        FcDefaultSubstitute(pat);
        fs = FcFontSetCreate ();

        FcPattern   *match;
        match = FcFontMatch (0, pat, &result);
        if (match) FcFontSetAdd (fs, match);

        FcChar8 *family;
        if (FcPatternGetString(match, FC_FAMILY, 0, &family) == FcResultMatch)
        {
            //printf("HIT!!!QFont's family=%s equal to %s \n",font.family().toStdString().c_str(), family);
            canonicalFamilyName = std::string(reinterpret_cast<char*>(family));
        }
        FcPatternDestroy (pat);
        if(fs) FcFontSetDestroy(fs);

        // slant値は適当。だいたいobliqueは110を、italicは100になっている。例外も多数あるが割とどうでもいい。
        int slant = 0;
        if(font.style() == QFont::Style::StyleItalic) {
            slant = 100;
        } else if (font.style() == QFont::Style::StyleOblique) {
            slant = 110;
        }
        int weight = 2.41*font.weight(); // QFont::Black=87であるのに対し、fontconfigでのblackは210なので.
        std::tuple<int, int, std::string> tp;
        auto range = getFontFileMap().equal_range(canonicalFamilyName);
        for(auto it = range.first; it != range.second; ++it) {
            //mDebug() << "key===" << it->first << "file===" << std::get<2>(it->second);
            // slant値が近い方を選ぶ。slantが同じならばweightが近い方を選ぶ。
            if(std::get<2>(tp).empty()) {
                tp = it->second;
            // slant値が近いか、slant値が等しくかつweightが近けれ候補を更新
            } else if((std::abs(std::get<0>(it->second) - slant) < std::abs(std::get<0>(tp) - slant))
                ||(std::get<0>(it->second) ==  std::get<0>(tp)
                   && (std::abs(std::get<1>(it->second) - weight) < std::abs(std::get<1>(tp) - weight)))) {
                tp = it->second;
            }
        }
        std::string fontFile = std::get<2>(tp);
        //mDebug() << "Equivalent Font of " << font.toString() << " is " << fontFile;
        return fontFile;
    } catch (std::out_of_range &oor) {
        mWarning() << "Font file for = " << font.family() << " not found.";
        return "";
    }
}

#endif
