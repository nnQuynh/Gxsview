/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "phitsinput.hpp"

#include <map>
#include <regex>
#include "phitsinputsection.hpp"
#include "core/formula/fortran/fortnode.hpp"
#include "core/io/input/dataline.hpp"
#include "core/io/input/inputdata.hpp"
#include "core/io/input/common/commoncards.hpp"
#include "core/option/config.hpp"
#include "core/utils/message.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/system_utils.hpp"


namespace {
// PHITSではセクションによってメタカードの処理がことなるので、セクションごとMCNP互換非互換のメタカード処理を使い分ける。
// MCNP非互換(行頭空白行連結が無効)なセクションのメタカード処理
void procMetaCardInPhitsSection(std::list<inp::DataLine> *inputData, bool warnCompat)
{
	//  phitsでも後置行連結メタカードは処理する。
	inp::InputData::concatLine(inputData, false, warnCompat);
	inp::InputData::replaceSemicolon(inputData, warnCompat);

    // ijmrの一括変換は不可。cell名、surface名などにiを使う場合があり得る
    // phitsではmaterialセクションで元素記号Iを使うので結局ijmrは使用不可とする。
//	inp::InputData::expandIjmr(inputData, warnCompat);


}
// MCNP互換(行頭空白行連結が有効)なセクションのメタカード処理
void procMetaCardInMcnpCompatSection(std::list<inp::DataLine> *inputData, bool warnCompat)
{
	inp::InputData::concatLine(inputData, true, warnCompat);
	inp::InputData::replaceSemicolon(inputData, warnCompat);
    // NOTE ijmrの一括変換は不可なのでセクションごとに実施。cell名、surface名などにiを使う場合があり得る。
	inp::InputData::expandIjmr(inputData, warnCompat);
}

// phitsでは空行をエラー扱いにしないので、空行を見つけたらエラーではなく削除する。
void removeEmptyLines(std::list<inp::DataLine> *datalines)
{
    for(auto it = datalines->begin(); it != datalines->end();) {
        if(it->data.find_first_not_of(" \t") == std::string::npos) {
            it = datalines->erase(it);
        } else {
            ++it;
        }
    }
}

void removeAfterEndSectionCard(std::list<inp::DataLine> *dataLines)
{
	for(auto it = dataLines->begin(); it != dataLines->end();) {
		if(std::regex_search(it->data, inp::phits::getforceEndSectionCard())) {
			*dataLines = std::list<inp::DataLine>(dataLines->begin(), it);
			return;
		} else {
			++it;
		}
	}
}

// sectセクションが複数存在しないかチェックする。
void checkRedefinedSection(inp::phits::Section sect,
						   const std::multimap<inp::phits::Section, std::list<inp::DataLine>> &secMap)
{
	if(secMap.count(sect) <= 1) return;
    // セクションが複数個ある場合、箇所を指摘して例外を投げるる。
	std::vector<inp::DataLine> firstLines;  // それぞれの重複セクションの最初の行
	auto itrPair = secMap.equal_range(sect);
	auto it = itrPair.first;
	while(it != itrPair.second) {
		firstLines.emplace_back(it->second.front());
		++it;
	}
//	firstLines.emplace_back(itrPair.second->second.front());
	assert(!firstLines.empty());
	std::vector<std::string> posVec;
	for(const auto &dl: firstLines) {
		posVec.emplace_back(dl.pos());
	}
    std::stringstream ess;
    ess << utils::location(firstLines.back().pos()) + " Redefinition of sections found. section ="
           + inp::phits::toSectionString(sect) + ", location =" << posVec;
    throw std::invalid_argument(ess.str());
}

}  // end anonymous namespace




std::vector<phys::ParticleType> inp::phits::PhitsInput::particleTypes() const
{
	std::map<phys::ParticleType, std::string> particleTypesMap;

	auto srcListVec = this->sourceSections();

	std::regex projPattern("^ *[pP][rR][oO][jJ] *= *([-+0-9a-zA-Z ]+)");
	std::smatch projMatch;
	for(auto srcList: srcListVec) {
		for(auto &dl: srcList) {
			//mDebug() << "searching proj string from data=" << dl;
			if(std::regex_search(dl.data, projMatch, projPattern)) {
				auto projStrs = utils::splitString(" ", projMatch.str(1), true);
				//mDebug() << "proj found =" << projMatch.str(1);
				for(auto &projstr: projStrs) {
					if(projstr.empty()) {
						mWarning() << "particle type =" << projstr << "is not supported.";
					} else {
						particleTypesMap[phys::strToParticleType(projstr)] = projstr;
					}
				}
			}
		}
	}
	std::vector<phys::ParticleType> particleTypes;
	for(auto &ptypePair: particleTypesMap) {
		particleTypes.emplace_back(ptypePair.first);
	}
	return particleTypes;
}

std::list<inp::DataLine> inp::phits::PhitsInput::colorCards() const
{
    return getPhitsSectionCards(inp::phits::Section::MATNAMECOLOR);
}



bool inp::phits::PhitsInput::isPhotonuclearEnabled() const
{
    auto paramSection = getPhitsSectionCards(inp::phits::Section::PARAMETERS);
    std::regex ipnintReg(R"(ipnint *= *(0|1|2))", std::regex_constants::icase);
    std::smatch sm;
    for(const auto& dl: paramSection) {
        if(std::regex_search(dl.data, sm, ipnintReg)) {
            int ipnint = utils::stringTo<int>(sm.str(1));
            return (ipnint >= 1) ? true : false;
        }
    }
    return false;
}


std::vector<std::list<inp::DataLine> > inp::phits::PhitsInput::sourceSections() const
{
	std::vector<std::list<DataLine>> inputLinesVec = this->getPhitsSections(inp::phits::Section::SOURCE);

	for(auto &inputLines: inputLinesVec) {
        procMetaCardInPhitsSection(&inputLines, config_.warnPhitsIncompatible);
	}
	return inputLinesVec;
}


// sectに該当するセクション部分のDalaLineリストを返す。該当セクションが複数ある場合最初のものを返す。
std::list<inp::DataLine> inp::phits::PhitsInput::getPhitsSectionCards(const inp::phits::Section &sect) const
{
	auto it = sectionsMap_.find(sect);
	return (it == sectionsMap_.end()) ? std::list<inp::DataLine>() : it->second;
}

// TODO input関係のテストを書き直し
std::vector<std::list<inp::DataLine> > inp::phits::PhitsInput::getPhitsSections(inp::phits::Section sect) const
{
	std::vector<std::list<inp::DataLine>> retVec;
	auto itrPair = sectionsMap_.equal_range(sect);
	for(auto it = itrPair.first; it != itrPair.second; ++it) {
		retVec.emplace_back(it->second);
	}
    return retVec;
}





std::vector<std::list<inp::DataLine> > inp::phits::PhitsInput::tallySections() const
{
	std::vector<std::list<DataLine>> inputLinesVec = this->getPhitsSections(inp::phits::Section::T_POINT);
	for(auto &inputLines: inputLinesVec) {
        procMetaCardInPhitsSection(&inputLines, config_.warnPhitsIncompatible);
	}
	return inputLinesVec;
}




void inp::phits::PhitsInput::init()
{
	namespace ip = inp::phits;
	/*
     * この関数では基底クラスの4リストlist<DataLine> cellCards_, surfaceCards_, materialCards_, transformCards_;
	 * を初期化する。
	 */
    inp::InputData::init();  // インクルード処理とdataLines_への読み込み

    /*
    * PHITS：
    * ・インラインコメントの削除
    * ・定数定義の置換: (setはファイル全体で適用されるのでセクション分け前に適用する。)
    * ・改行挿入
    *	-------- ここからセクション依存
    * ・行頭コメント処理
    * ・行末\行連結の処理 (行連結はセクション依存しないが、セクション依存する行頭コメントの後に実施する必要がある)

    */

	for(auto it = dataLines_.begin(); it != dataLines()->end(); ++it) {
        // phits式後置コメントの除去。ただし#はセルカードでコンプリメントに使うのでここで除去してはならない
        comm::removePhitsPostCommentsExceptSharp(&(it->data));
	}


    // 行頭コメントアウトはmaterialセクションで使えないのでここで除去してはならない。
    //InputData::removeComment(config_.mode, &dataLines_);

    // 全セクションで共通する定数置換、改行挿入はここで実施
    inp::phits::PhitsInput::replaceConstants(&dataLines_);
    inp::InputData::replaceSemicolon(&dataLines_, config_.warnPhitsIncompatible);
	// ここでq: [end]を処理する。発見したら以後を削除
    for(auto it = dataLines_.begin(); it != dataLines_.end(); ++it) {
        if(std::regex_search(it->data, inp::phits::getForceEndCard())) {
            if(config_.verbose) mDebug() << "input ended with [end]!!! at " << it->pos();
            dataLines_ = (decltype(dataLines_)(dataLines_.begin(), it));
            break;
        }
    }

	// ここでsectionsMap_に振り分け。
	std::list<inp::DataLine> tmpList;
	std::smatch sectionMatch;
	inp::phits::Section oldSection = inp::phits::Section::NOTSET;
	bool isValid = false;
	for(auto &dl: dataLines_) {
		if(std::regex_search(dl.data,ip::getDisabledSectionPattern())) {
			isValid = false;
		} else if(std::regex_search(dl.data, sectionMatch, ip::getSectionPattern())) {
			// offされていない[section]発見時
			isValid = true;
			// セクションに所属していない入力はあってはならない。（メタカードは処理済みで存在しないとして）
//            mDebug() <<"section===" << inp::phits::toSectionString(oldSection) << ",tmpList==" << "\n" << tmpList;
            if(tmpList.empty() && oldSection != ip::Section::NOTSET) {
                mWarning(dl.pos()) << "Empty section!!! Ignored.";
                continue;
            }

			// sectionsMap_に追加前に空白行は削除しておく。
			removeEmptyLines(&tmpList);
			// ここで:qp, [end] 処理
			removeAfterEndSectionCard(&tmpList);

			sectionsMap_.emplace(oldSection, std::move(tmpList));
			std::string sectionTitle = sectionMatch.str(1);
			inp::phits::canonicalizeSectionName(&sectionTitle); // 空白削除と小文字化で正準なタイトル文字列に変換。
			oldSection = inp::phits::toEnumSection(sectionTitle);
		} else {
			if(isValid) tmpList.emplace_back(dl);
		}
	}
	// tmpListが残存していたら追加する。空セクションがあればtmpListが空の場合も有り得る
	if(!tmpList.empty()) {
		removeEmptyLines(&tmpList); // 空白行は削除
		removeAfterEndSectionCard(&tmpList); // :qp, [end] 処理
		sectionsMap_.emplace(oldSection, std::move(tmpList));
	}


    // ここからセクション別の処理
    for(auto &p: sectionsMap_) {
        if(p.first != inp::phits::Section::MATERIAL) {
            // コメントアウト処理。materialセクション以外では行頭コメントアウト部分を削除
            InputData::removeComment(config_.mode, &p.second);
        }
        if (p.first != inp::phits::Section::SURFACE && p.first != inp::phits::Section::CELL) {
            // コメントアウト処理。cell, surfaceセクション以外では#以降をコメントとして削除
            for(auto &dl: p.second) {
//                mDebug() << "remove comment before ===" << dl.data;
                inp::comm::removePhitsPostCommentSharp(&dl.data);
//                mDebug() << "remove comment before ===" << dl.data;

            }
        }
    }

//    for(auto &p: sectionsMap_) {
//        mDebug() << "section =====" << toSectionString(p.first);
//        for(auto dl: p.second) mDebug() << dl.data;
//    }






	// セルセクションが複数あった場合どうなるの？ → PHITSではエラーになるのでそのように。
	checkRedefinedSection(ip::Section::CELL, sectionsMap_);
	auto it = sectionsMap_.find(ip::Section::CELL);
	if(it != sectionsMap_.end()) {
		cellCards_ = it->second;

		//InputData::toLowerDataLines(&cellCards_);
		// ここで小文字化してしまうとtfile=TetraFile.eleみたいなのが処理できなくなる。
		// tfile=の引数は小文字から除外する
		std::smatch sm;
		for(auto &dl: cellCards_) {
			if(std::regex_search(dl.data, sm, std::regex(R"(tfile *= *([-+0-9a-zA-Z_.()\[\]\\/]+))", std::regex_constants::icase))) {
				std::string tfileArg = std::string(sm[1].first, sm[1].second);
				std::string frontPart = std::string(dl.data.cbegin(), sm[1].first);
				std::string backPart = std::string(sm[1].second, dl.data.cend());
				utils::tolower(&frontPart);
				utils::tolower(&backPart);
				dl.data = frontPart + tfileArg + backPart;
			} else {
				utils::tolower(&dl.data);
			}
		}
        procMetaCardInMcnpCompatSection(&cellCards_, config_.warnPhitsIncompatible);
	}

	checkRedefinedSection(ip::Section::SURFACE, sectionsMap_);
	it = sectionsMap_.find(ip::Section::SURFACE);
	if(it != sectionsMap_.end()) {
		surfaceCards_ = it->second;
		InputData::toLowerDataLines(&surfaceCards_);
        procMetaCardInMcnpCompatSection(&surfaceCards_, config_.warnPhitsIncompatible);
    }
    checkRedefinedSection(ip::Section::PARAMETERS, sectionsMap_);
    std::list<inp::DataLine> parameterLines;
    it = sectionsMap_.find(ip::Section::PARAMETERS);
    if(it != sectionsMap_.end()){
        parameterLines = it->second;
        procMetaCardInPhitsSection(&parameterLines, config_.warnPhitsIncompatible);
    }
    // materialセクションで"c "コメントを使うかどうかはparameterセクションのicommat次第なので
    // この処理はparameterセクションが確定してからになる。
    bool useCCommentInMatSection = false;
    it = sectionsMap_.find(ip::Section::PARAMETERS);
    if(it != sectionsMap_.end()) {
        static std::regex icommatReg(R"(icommat *= *([-+0-9]+))", std::regex_constants::icase);
        std::smatch sm;
        for(const auto &dl: it->second) {
            if(std::regex_search(dl.data, sm, icommatReg)) useCCommentInMatSection = sm.str(1) == "1";
        }
    }

    if(useCCommentInMatSection) {
        it = sectionsMap_.find(ip::Section::MATERIAL);
        if(it != sectionsMap_.end()) InputData::removeComment(config_.mode, &(it->second));
    }

	checkRedefinedSection(ip::Section::MATERIAL, sectionsMap_);
	it = sectionsMap_.find(ip::Section::MATERIAL);
	if(it != sectionsMap_.end()) {
		materialCards_ = it->second;
		InputData::toLowerDataLines(&materialCards_);
        // PHITS Material cards are NOT COMPATIBLE WITH THAT OF MCNP
        //procMetaCardInMcnpCompatSection(&materialCards_, config_.warnPhitsIncompatible);
        procMetaCardInPhitsSection(&materialCards_, config_.warnPhitsIncompatible);
    }
	checkRedefinedSection(ip::Section::TRANSFORM, sectionsMap_);
	it = sectionsMap_.find(ip::Section::TRANSFORM);
	if(it != sectionsMap_.end()) {
		transformCards_ = it->second;
		InputData::toLowerDataLines(&transformCards_);
        procMetaCardInMcnpCompatSection(&transformCards_, config_.warnPhitsIncompatible);
	}


	ip::PhitsInputSection parameterSection(ip::toSectionString(ip::Section::PARAMETERS),
                                           parameterLines, true, config_.warnPhitsIncompatible);

#ifndef DISABLE_TAB_XSVIEW
    if(config_.xsdir.empty()) {
        /*
         * PHITSではXSDIRファイルに対して、パラメータセクションの指定
         * １．file(7)
         * ２．file(1)/data/xsdir.jnd
         * がまず探索される。
         */
        config_.xsdir = parameterSection.getInputArrayParameter("file", 7);
        if(config_.xsdir.empty()) {
            std::string baseDir = parameterSection.getInputArrayParameter("file", 1);
            if(!baseDir.empty()) {
                config_.xsdir = baseDir + "/data/xsdir.jnd";
            } else {
                config_.xsdir = inp::InputData::getAlternativeXsdirFileName(config_.quiet);
            }
        }
	}
    if(!config_.xsdir.empty()) {
        if(utils::isRelativePath(config_.xsdir) && !dir().empty()) config_.xsdir = dir() + PATH_SEP + config_.xsdir ;
	}
#endif

    /*
	 *  phitsのmaterialセクションは
	 * MAT[1]
	 * 1001 1
	 * みたいな行頭継続パターン無しでの継続がOKになっている。
	 * なのでここでその処理をする。
	 * 要は次のmaterialカードが出現するまで行を連結する。
	 *
	 */


    for(auto it = materialCards_.begin(); it != materialCards_.end();) {
        // Blank lines are ignored in phits
        if(it->data.find_first_not_of(" \t") == std::string::npos) {
            it = materialCards_.erase(it);
            continue;
        }

        // PEND とりあえずMTカードの扱いは保留。MAT[n]に所属する？しない？ → しない。
        // とりあえずmtは削除する。するとdedxfileがnlib同様のパラメータ扱いとなって、既存の文法との整合性が良くなる。
//        if(std::regex_search(it->data, std::regex(R"(^ {0,4}mt)", std::regex::icase))) {
        // どういう文法解釈かわからないがPHITSでは行頭5空白＋MTカードは行継続されないようになっている。
        if(std::regex_search(it->data, std::regex(R"(^ *mt *\d)", std::regex::icase))) {
            it = materialCards_.erase(it);
            continue;
        }

		if(inp::comm::GetMaterialIdStr(it->data).empty()) {
			if(it == materialCards_.begin()) {
                throw std::invalid_argument(utils::location(it->pos()) + " the front of material cardblock is not a valid material card.");
			} else {
				auto str = it->data;
				--it;
				it->data += " " + str;
				++it;
				it = materialCards_.erase(it);
				--it;
			}
		}
		++it;
	}
}




// "set: c1[abs(-10)] c2[ 1.0e-5]"のような文字列から
// {"c1[abs(-10)]", "c2[ 1.0e-5]"} を取得する。
std::vector<std::string> getConstStrings(const std::string &argString)
{
    std::smatch argMatch;
    std::vector<std::string> args;
    auto searchStart = argString.cbegin();
    static std::regex constReg(R"(c\d{1,2}\[([^\]]+)\])", std::regex::icase);  // setカード内の定数定義表現
    while (std::regex_search(searchStart, argString.cend(), argMatch, constReg)) {
        args.push_back(argMatch[0]);
        searchStart = argMatch.suffix().first;
    }
    return args;
}

// "set: %var%[abs(-10)] %particles%[ photon neutron]"のような文字列から
// {"%var%[abs(-10)]", "%particles%[ photon neutron]"} を取得する。
/*
 * 仕様変更2023/08/28
 * set:文１個で定義できる文字列変数は１個のみとする。
 *
 */
std::vector<std::string> getConstStrings2(const std::string &argString)
{
    std::smatch argMatch;
    std::vector<std::string> args;
    auto searchStart = argString.cbegin();
    static std::regex constReg(R"(\%\w+\% *\[([^\]]+)\])", std::regex::icase);  // setカード内の文字列定義表現
    while (std::regex_search(searchStart, argString.cend(), argMatch, constReg)) {
        args.push_back(argMatch[0]);
        searchStart = argMatch.suffix().first;
    }
    return args;
}

/* 文字列定数の出現部分を置換する
 *  %str% が# より前に有る場合に置換対象とする。
 * これはセルセクション以外ではコメントアウトとして機能するため。
 */
void replaceStringConstants(const std::unordered_map<std::string, std::pair<std::regex, std::string>> &existingStrDefMap,
                            const std::regex &constStrReg, std::string *sourceStr)
{
    if(!sourceStr || sourceStr->empty()) return;
    auto it = sourceStr->cbegin();

    std::smatch sm;
//    while(std::regex_search(*sourceStr, sm, constStrReg)) {
    while(std::regex_search(it, sourceStr->cend(), sm, constStrReg)) {
        // 最小でも１個はマッチがないとおかしい。
        if(sm.size() < 1) throw std::invalid_argument("ProgramError: submatch size of string-constant is zero");
        std::string varName = sm.str(1);
        auto defItr = existingStrDefMap.find(varName);
        if(defItr != existingStrDefMap.end()) {
            // defItr->second.firstはregex  置換正規表現
            // defItr->second.secondはstring 置換後文字列
            std::string::size_type replaceStartPos = std::distance(sourceStr->cbegin(), sm[1].first);
            assert(replaceStartPos != 0);
            --replaceStartPos;  // sm[1].firstはサブマッチの先頭なので%を含まないため、%を含んだ位置に動かすために１個戻す
            *sourceStr = std::regex_replace(*sourceStr, defItr->second.first, defItr->second.second);
//          置換した上で置換部分の末尾になるようにここでitを更新しなければならない。
            it = sourceStr->cbegin() + replaceStartPos + defItr->second.second.size();
        } else {
            // ここに来るのは未定義の文字列変数を発見した場合。
            // phitsでは#と文字列変数が同時にあった場合コメントかコンプリメントかわからないので
            // すべてコンプリメントとして置換することになる。ゆえにユーザーがコメントアウトを期待した場合でも
            // 置換を試行することになるので、未定義文字列変数が出てもエラーにはしない。
            // でもiteratorは進める必要が有る。
            it = sm[1].second;

            // エラーにするなら↓のような感じ
//            std::stringstream ss;
//            ss << "Undefined string-constant " << "\"" << varName << "\""
//			   << " is used in the data line = " << *sourceStr;
//			throw  std::runtime_error(ss.str());
        }
    }
}

std::string stringConstantPattern(const std::string &varName)
{
    return std::string(R"(\%)") + varName + R"(\%)";
}


void inp::phits::PhitsInput::replaceConstants(std::list<inp::DataLine> *inputData)
{
    // PHITS定数表現の数値置換
    std::unordered_map<std::string, std::string> constsDefMap;
    std::unordered_map<std::string, std::regex> constsRegMap;
    static std::regex constantNamePattern(R"((\D|^)[cC]\d{1,2}(\D|$))");  // 定数使用の検出
    static std::regex constSetCardReg(R"(^ *set *: *c)", std::regex::icase);  // set:cカードの検出

    std::smatch sm;
    for(auto it = inputData->begin(); it != inputData->end(); ++it) {
        // set:文を探して定数の更新
        if(std::regex_search(it->data, sm, constSetCardReg)) {
//            mDebug() << "Constant definition found, line===" << it->data;
            // set:カード引数は複数の定数をとり得る("set: c1[0] c2[1] c3[c1]"など)のでvectorで受ける
            std::vector<std::string> args = getConstStrings(std::string(sm[0].second-1,it->data.cend()));
            // ここでargsの要素にはset:カードの引数、すなわち定数の定義文が入っている。 "c3[-c4*c5]"など
            // 定数の定義に他の定数が複数使われ得るので、定数置換処理は定数がなくなるまで置換を続ける必要がある。
            for(size_t i = 0; i < args.size(); ++i) {
                bool hasConstant = std::regex_search(args.at(i), sm, inp::phits::getConstantPattern());
                assert(hasConstant);
                // nameは定数名でdefinitionは値の文字列
                // c1[abs(-10)]ならname="c1", definition="abs(-10)"
                std::string name = sm.str(1);
                std::string definition = sm.str(2);
//                mDebug() << "name=" << name << "def=" << definition;
                if(std::regex_search(definition, sm, std::regex(std::string("(\\D|^)") + name + "(\\D|$)"))) {
                    throw std::invalid_argument(utils::location(it->pos()) + " Recursive definition, name=" + name + "definition=" + definition);
                }

                // 定数定義時に定数が出てくる場合があるので、その時は置換する必要がある。
                // また未定義の定数が現れたらエラーにする。
                while (std::regex_search(definition, sm, std::regex(R"((\D|^)([cC]\d{1,2})(\D|$))"))) {
                    std::string constStr = sm.str(2);
                    auto constItr = constsDefMap.find(constStr);
                    if (constItr != constsDefMap.end()) {
                        std::regex constPattern(std::string("(\\D|^)(") + constItr->first + ")(\\D|$)");
                        while(std::regex_search(definition, sm, constPattern)) {
                            std::string::size_type pos = std::distance(definition.cbegin(), sm[2].first);
                            definition.replace(pos, sm.str(2).size(), std::string("(") + constItr->second + ")");
                        }

                    } else {
                        // 未定義の定数が現れたらエラ-にする。
                        throw std::invalid_argument(utils::location(it->pos())
                                                    + " Undefined constant appears at the definition of "
                                                    + name + ". definition=" + definition);
                    }
                }  // 定数定義文字列内の定数置換終わり

                // ここで定数定義にまだ他の定数が残っていたら未定義定数の参照か循環参照が起こっているのでエラー
                if(std::regex_search(definition, sm, constantNamePattern)) {
                    throw std::invalid_argument(utils::location(it->pos()) + " Undefined constant value or cirrular reference,"
                                                + "constName =" + name + ", definition =" + definition);
                }
                // 定数置換後に{}でクオートしなくて良いようにdefinitionからは空白を削除する。
                auto it2 = std::remove_if(definition.begin(), definition.end(), [](char ch){return ch == ' ';});
                if(it2 != definition.end()) definition.erase(it2, definition.end());
                constsDefMap[name] = definition;  // 定数名をキーにして中身の数式文字列を格納
                constsRegMap[name] = std::regex(std::string("(\\D|^)(") + name + ")(\\D|$)");
            }  // 定数定義ループ終わり

            // set文自体は残すと後の他セクションでイレギュラー入力扱いされるので削除する。
            it = inputData->erase(it);
            if(it != inputData->begin()) --it;
        }

        // ここから定数c1-c99を発見次第数値化して置換する。 但しset: c1などsetカードは除く必要がある。
        if(std::regex_search(it->data, constantNamePattern)
        && !std::regex_search(it->data, inp::phits::getSetConstantPattern())) {
            std::smatch constMatch;
            for(auto &nameRegPair: constsRegMap) {
                while(std::regex_search(it->data, constMatch, nameRegPair.second)) {
                    std::string::size_type pos = std::distance(it->data.cbegin(), constMatch[2].first);
                    // 値にして置換
                    double value = fort::eq(constsDefMap.at(nameRegPair.first));
                    it->data.replace(pos, constMatch.str(2).size(), "(" + std::to_string(value) + ")");
//					// 数式文字列置換
//					it->data.replace(pos, sm.str(2).size(), std::string("(") + constsDefMap.at(nameRegPair.first) + ")");
                    //mDebug() << "it->data=" << it->data;
                }
            }
        }
    }// set:と定数置換終わり


    // phits 3.34以降の文字列定数
    static std::regex constStrSetCardReg(R"(^ *set *: *\%)", std::regex::icase);  // set:cカードの検出用
    static std::regex constStrDefReg(R"(\%(\w+)\% *\[([\[\]\w+\-*/%.() ]+)\])");  // 文字列定数の定義検出用
    static std::regex constStrReg(R"(\%(\w+)\%)");                            // 文字列定数の使用検出用
    // key：文字列変数名, value.first:keyの文字列変数regex  value.second:置換後文字列
    std::unordered_map<std::string, std::pair<std::regex, std::string>> constStrDefMap;
    for(auto it = inputData->begin(); it != inputData->end(); ++it) {
		try{
			// まず文字列変数の定義を取得する。
			if(std::regex_search(it->data, sm, constStrSetCardReg)) {
				std::vector<std::string> args = std::vector<std::string> {std::string(sm[0].second-1,it->data.cend())};

                // argsの要素はset:カードの入力。つまり "%particles%[photon neutron]"みたいな感じ
				for(const auto &defStr: args) {
//                    mDebug() << "defStr=========" << defStr;
                    // set:1個に対して文字列変数定義は1個までなので、2個あった場合はエラーにする必要がある。
                    // しかし置換文字列に[]を許容する場合、エスケープ必須にする、などしないと解釈に多様性がでてしまう
                    // ↓の実装は置換後文字列に[]がある場合、閉じていることが前提となっている
                    std::string::size_type leftBracketPos = defStr.find('[');
                    assert(leftBracketPos != std::string::npos);
                    auto rightBracketPos = utils::findMatchedBracket(defStr, leftBracketPos, '[', ']');
                    assert(rightBracketPos != std::string::npos);
                    std::string extraString = defStr.substr(rightBracketPos+1);
                    if(extraString.find_first_not_of(" ") != std::string::npos) {
                        throw std::runtime_error(std::string("Only 1 string constant can be accepted on a set: card. Extra string = ")  + extraString);
                    }

					bool hasStrConst = std::regex_search(defStr, sm, constStrDefReg);
					assert(hasStrConst);
					// %particles%[photon neutron] ならsm.str(1)が"particles", sm.str(2)が"photon neutron"
					std::string varName = sm.str(1);
					std::string definition = sm.str(2);
//					mDebug() << "varName, value===" << varName << definition;

					// 文字列変数定義の中に文字列変数が出たら置換する。
					replaceStringConstants(constStrDefMap, constStrReg, &definition);
                    constStrDefMap[varName] = std::make_pair(std::regex(stringConstantPattern(varName)), definition);
				}

				// set文自体は残すと後の他セクションでイレギュラー入力扱いされるので削除する。
				it = inputData->erase(it);
				if(it != inputData->begin()) --it;
			}

			// 次は文字列変数が使われているところに置換をかける
			if(std::regex_search(it->data, sm, constStrReg) && !std::regex_search(it->data, constStrSetCardReg)) {
				replaceStringConstants(constStrDefMap, constStrReg, &it->data);
			}
		} catch (std::exception &e) {
			throw std::runtime_error(utils::location(it->pos()) + " " + e.what());
		}
    }
}


