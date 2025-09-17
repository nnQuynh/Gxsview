/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "winfont_utils.hpp"

#include <QFont>


#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
#include <cstdlib>
#include <clocale>
#include <map>
#include <regex>
#define NOMINMAX
#include <windows.h>
#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
namespace {

/*
 * faceNameをキーに、フォントファイル名を値にしたマップを作る
 *
 * ・QFont::family().toStdString()はUTF8
 * ・一方レジストリを参照して得られるキー、値は当然sjis
 * ・vtkTextProperty::SetFontFile(char*)はどちらのエンコードか不明。あんまり何も変換してなさそうだから多分SJIS
 *
 * ここでは key, valueともにUTF8とする。
 */

std::map<std::string, std::string> makeFontMap()
{
	std::map<std::string, std::string> fmap;
	static const LPCWSTR fontRegistryPath = L"Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts";

	HKEY hKey;
	LONG result;
	result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, fontRegistryPath, 0, KEY_READ, &hKey);
	if (result != ERROR_SUCCESS) throw std::invalid_argument("Registry open faled");

	DWORD maxValueNameSize, maxValueDataSize;
	result = RegQueryInfoKey(hKey, 0, 0, 0, 0, 0, 0, 0, &maxValueNameSize, &maxValueDataSize, 0, 0);
	if (result != ERROR_SUCCESS) throw std::invalid_argument("Registry key query failed");

	DWORD valueIndex = 0;
	LPWSTR valueName = new WCHAR[maxValueNameSize];
	LPBYTE valueData = new BYTE[maxValueDataSize];
	DWORD valueNameSize, valueDataSize, valueType;
	/*
	 * NOTE mingwではstd::setlocale(LC_ALL, "");してからstd::regex reg2("^ [cC]");すると死ぬ
	 */

	do {
		valueDataSize = maxValueDataSize;
		valueNameSize = maxValueNameSize;

		// 第七引数はLPDWORD型だが、これはDWORD*なのでDWORD変数の＆を取っている。
		// unicode定義済み環境なのでRegEnumValueの実態はRegEnumValueWでvalueDataはunicode(UTF16LE=Wide char string)バイト列
		result = RegEnumValue(hKey, valueIndex, valueName, &valueNameSize, 0, &valueType, valueData, &valueDataSize);
		valueIndex++;
		if (result != ERROR_SUCCESS || valueType != REG_SZ) continue;

		// wsFontNameはレジストリのエントリ（faceName). wchar_t* と文字数をコンストラクタに与えて構築
		std::wstring wsFontName(valueName, valueNameSize);
		/*
		 * wsValueNameをいわゆるfamilyにするために
		 * １．複数フォント名の場合のアンド&で分割して複数のエントリーとする。
		 * 末尾の(truetype)とかビットマップフォントのポイント数とかは無視する。
		 * 比較時にフォントファミリー文字列の文字数分しか比較しないので。
		 */
		std::vector<std::wstring> wsFontNameVec;
		std::wstring::size_type prevAnd = 0, nextAnd = wsFontName.find_first_of(L"&");
		if(nextAnd != std::wstring::npos) {
			while(nextAnd != std::wstring::npos) {
				wsFontNameVec.emplace_back(wsFontName.substr(prevAnd, nextAnd-prevAnd));
				prevAnd = wsFontName.find_first_not_of(L" ", nextAnd+1);  // nextAnd(&文字)+1(の次)から非空白まで
				nextAnd = wsFontName.find_first_of(L"&", prevAnd);
			}
			wsFontNameVec.emplace_back(wsFontName.substr(prevAnd));
		} else {
			wsFontNameVec.emplace_back(wsFontName);
		}
		/*
		 * valueDataは     LPBYTE　→ unsigned char*
		 * valueDataSizeは DWORD   → unsigned int
		 *                 LPWSTR  → WCHAR*=wchar_t*
		 *
		 * ここでvalueDataはvalueDataSizeバイトの配列(先頭へのポインタ)でencodingは当然sjis
		 * 次にvalueDataSizeバイトのunsigned char*をwchar_t*へ変換する。
		 * つまりunsigned char*(マルチバイトsjis) →　wchar_t*(utf16)　→ string(utf8) へ変換している
		 */

		std::string fontFile = utils::toMultiString<CP_UTF8>((LPWSTR)valueData, valueDataSize);
		//mDebug() << "fontfile===" << fontFile;

		for(const auto& wfname: wsFontNameVec) {
			//std::wcout << "fontnames ===" << fname << std::endl;// << ", filename =" << wsFontFile << std::endl;
			//std::string u8fname = wsToU8String(wfname);
			std::string fname = utils::toMultiString<CP_UTF8>((const LPWSTR)wfname.data(), wfname.size());
			//mDebug() << "font name ===" << fname << ", file===" << fontFile;
			fmap.emplace(fname, fontFile);
		}
	} while (result != ERROR_NO_MORE_ITEMS);

	delete[] valueName;
	delete[] valueData;
	RegCloseKey(hKey);

//    int n = 0;
//    for(const auto &fpair : fmap) {
//        //std::wcout.imbue(std::locale(""));
//        mDebug() << "n = " << n++ << ", name === " << fpair.first << ", file === " << fpair.second;
//    }
//    mDebug() << "num fonts === " << fmap.size();

	return fmap;
}
// フォントファミリーをキーに、ファイル名を値にしたマップを返す。encodingはutf8
const std::map<std::string, std::string> &getFontMap()
{
	static const std::map<std::string, std::string> fmap = makeFontMap();
	return fmap;
}

// QFont::weightを文字列化する
std::string weightString(int w)
{
	static const std::map<int, std::string> weightMap {
		{QFont::Thin, "Thin"},
		{QFont::ExtraLight, "ExtraLight"},
		{QFont::Light,"Light"},
		{QFont::Normal,""},
		{QFont::Medium,"Medium"},
		{QFont::DemiBold,"DemiBold"},
		{QFont::Bold,"Bold"},
		{QFont::ExtraBold,"ExtraBold"},
		{QFont::Black, "Black"}
	};

	if(weightMap.find(w) == weightMap.end()) {
		return "";
	} else {
		return weightMap.at(w);
	}
}

std::string searchFontMap(const std::string &faceName)
{
//    auto fontMap = getFontMap();
//    for(const auto &strPair: fontMap) {
	for(const auto &strPair: getFontMap()) {
		// strPair.firstがファミリー(utf8 string), secondがファイル名(utf8, string)
		if (_strnicmp(faceName.c_str(), strPair.first.c_str(), faceName.length()) == 0) {
			// 該当フォント発見
			// Build full font file path
			WCHAR winDir[MAX_PATH];
			GetWindowsDirectory(winDir, MAX_PATH);

			std::wstringstream ss;
			ss << winDir << "\\Fonts";
			std::wstring wpath = ss.str();
			std::string fontDir =utils::WstoU8s(wpath);
			return fontDir + "\\" + strPair.second;
		}
	}
	//mWarning() << "Font " << font.family() << " not found";
	return "";
}

}  // end anonymous namespace

// windows環境でfontファイルパスを取得する。
// https://stackoverflow.com/questions/11387564/get-a-font-filepath-from-name-and-style-in-c-windows
std::string winGetFontFilePath(const QFont &font)
{
	/*
	 * Windowsフォント選択での問題点
	 * ・レジストリのキー名とダイアログでのフォント名が異なる（游明朝とYu Minchoなど)
	 *・ウェイト値でなくウェイト文字列でウェイトが表現されているがフォント間で一貫性がなく、
	 *  QFont::weightで数値化されてしまうと元のスタイル名(フォント名の一部になる)が復元できない。(SemiLightっていくつよ）
	 * ・ウェイトなしの場合のフォント名にスタイル文字列がついている場合となにもない場合の２通りある
	 * ・ウェイトなしの場合の文字列がRegularとNormalと２通りある
	 * ・ttcフォントには複数の書体が含まれるがvtkではそのうち１つしか扱えない。
	 */
	/*
	 * レジストリキーとフォントダイアログ名が異なるフォントがいくつかあるので、そのあたりは個別に対応。
	 *　游明朝、游ゴシック、メイリオ、MSゴシック・明朝、あたり。
	 * 一方、源とかHG創英とかはレジストリに日本語キー名で登録されているものもある。そういうのは対処不要で助かる。
	 */
	static const std::map<std::string, std::regex> faceConvMap {
		{"Yu Mincho", std::regex("游明朝")},
		{"Yu Gothic", std::regex("游ゴシック")},
		{"Meiryo", std::regex("メイリオ")},
		{"MS Gothic", std::regex("ＭＳ ゴシック")},
		{"MS PGothic", std::regex("ＭＳ Ｐゴシック")},
		{"MS Mincho", std::regex("ＭＳ 明朝")},
		{"MS PMincho", std::regex("ＭＳ Ｐ明朝")},

	};
	// Yu Gothicは　レジストリではYu Gothic Mediumなので、Yu Gothicで検索すると最初に出てくる Yu Gothic Boldがヒットしてしまう
	// "游明朝　Light"　の　"游明朝"だけを検索して置換する必要がある。
	std::string faceName = font.family().toStdString();
	std::smatch sm;
	for(const auto& spair: faceConvMap) {
		if(std::regex_search(faceName, sm, spair.second)) {
			faceName = sm.prefix().str() + spair.first + sm.suffix().str();
			break;
		}
	}

	std::string wstr = weightString(font.weight()).empty() ? "" : " " + weightString(font.weight());
	std::string istr = font.italic() ? " Italic" : "";
	// weight→italicの順番にする。
	 // meiryo midiumは　名前にmidiumが入ってかつfont.weightもmidiumなので重複するが気にしない。検索一回分無駄になるだけ

	/*
	 * 一応はwindows環境でもitalic・boldが適用できるようにした
	 * ただし、一部のフォントはsemilight見たいな指定があって
	 * QFONTではこれはLight扱いのためフォント名が一致せず、選択できない。
	 * 仕方ないね。
	 *
	 */

	// font名としてただしそうな候補(複数)を検索する。より詳しい名前をvectorの前の方に置く。
	std::vector<std::string> fontNames;
	if(wstr.empty()) {
		fontNames.push_back(faceName + " Medium" + istr);
		fontNames.push_back(faceName + " Regular" + istr);
	}

	fontNames.push_back(faceName + wstr + istr);
	fontNames.push_back(faceName);
	//mDebug() << "Searching names===" << fontNames;
	std::string result;
	for(const auto &name: fontNames) {
		result = searchFontMap(name);
		if(!result.empty()) return result;
	}

	mWarning() << "Font = " << fontNames << "not found.";
	return "";
}
#else
// dummy
std::string winGetFontFilePath(const QFont &font)
{
	(void)font;
    return "";
}

#endif

