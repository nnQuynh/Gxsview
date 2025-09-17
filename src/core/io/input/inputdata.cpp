/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "inputdata.hpp"

#include <array>
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <regex>

#ifdef ENABLE_GUI
#include <QMetaType>
#endif

#include "mcmode.hpp"
#include "dataline.hpp"
#include "core/io/input/common/commoncards.hpp"
#include "core/io/input/original/original_metacard.hpp"
#include "core/io/input/mcnp/mcnp_metacards.hpp"
#include "core/io/input/phits/phits_metacards.hpp"
#include "core/utils/utils.hpp"
#include "core/utils/system_utils.hpp"







/*
 * MCNPでのxsdirと断面積ファイルのの探索順序は下記の通り
 * 	1.XSDIR = cross-section directory file name on the MCNP execution line,
 * 	2.DATAPATH = datapath in the INP file message block,
 * 	3.the current directory,
 * 	4.the DATAPATH entry on the first line of the XSDIR file,
 * 	5.the UNIX environmental variable setenv DATAPATH datapath,
 * 	6.the individual data table line in the XSDIR file (see below under Access Route), or
 * 	7.the directory specified at MCNP compile time in the BLOCK DATA subroutine.
 * 	なのでxsdirの非明示時の自動探索優先は1．カレントディレクトリ 2．環境変数。
 *
 * PHITSではこれらに加えてparameterセクションでの設定
 * 1.file(7)=
 * 2.file(1)/data/xsdir.jnd
 * が優先的に使用される。
 */
std::string inp::InputData::getAlternativeXsdirFileName(bool quiet)
{
	std::string xsdirFileName;
	// 明示的指定がなければ./xsdirを探す。 実はwindowsはパスセパレータに/を用いてOKなので./xsdirで通じるはず。
	if(utils::exists("./xsdir")) {
		xsdirFileName = "./xsdir";
    } else if(std::getenv("DATAPATH")) {
		// 次は環境変数DATAPATH.環境変数はWindowsの場合SJISなのでUTF8に変換する
        xsdirFileName = utils::systemEncodingToUtf8(std::string(std::getenv("DATAPATH"))) + PATH_SEP + "xsdir";
//        if(!quiet) mDebug() << "XSDIR was not set in the input file. $DATAPATH was used. xsdir=" << xsdirFileName;

	} else {
        if(!quiet) mWarning() << "xsdir file was not specified nor found in current directory or environmental variable."
				   << " Cross section files won't be read.";
	}
	return xsdirFileName;
}

void inp::InputData::toLowerDataLines(std::list<inp::DataLine> *lines)
{
	for(auto &dl: *lines) {
		utils::tolower(&dl.data);
	}
}

inp::InputData::InputData(const std::shared_ptr<const std::filesystem::path> &absInpPath, const conf::Config &config)
    :absInputFilePath_(absInpPath), config_(config)
{
#ifdef ENABLE_GUI
    qRegisterMetaType<std::pair<inp::ptrack::FORMAT, std::string>>("std::pair<inp::ptrack::FORMAT, std::string");
#endif
    assert(absInputFilePath_->is_absolute());
}

bool inp::InputData::confirmXsdir() const
{
	std::string xsdirFile = xsdirFilePath();
    if(xsdirFile.empty()) {
        if(!config_.quiet) mWarning() << "XSDIR file is not set (empty).";
		return false;
	} else if(!utils::exists(xsdirFile)) {
        if(!config_.quiet) mWarning() << "XSDIR file =" << xsdirFile << "not exists.";
		return false;
	} else {
        if(config_.verbose) mDebug() << "XSDIR file exists. file =" << xsdirFile;
#ifdef ENABLE_GUI
        emit fileOpenSucceeded(std::make_pair(absInputFilePath_->u8string(), xsdirFile));
#endif
		return true;
	}
}




// signalを出せるようにコンストラクタから分離した
// 今の実装では引数は絶対パス指定になっている。
void inp::InputData::init()
{
    if(config_.mode == McMode::AUTO) config_.mode =  inp::guessMcModeFromFile(absInputFilePath_->u8string());

	// phits.in のセクションなしfile=に対応する必要ない。phits.inの並列実行時入力ファイル固定に対応する必要はない。
	// 入力ファイルを直接指定すれば良いだけ。
    dataLines_ = this->readFile("", absInputFilePath_);    // こここでインクルード処理完了
    // PEND インライン拡張入力を削除しないように修正したい。

    // replace tabchar by eight spaces.
    for(auto &line: dataLines_) line.data = std::regex_replace(line.data, std::regex("\t"), "        ");

	// コメントアウトは実は共通ではない。mcnpではtitle部分がコメント業の場合それをtitleとして取得する。
	// ゆえにカードブロック処理はコメント削除に先んじることになる。
	/*
	 * メタカードの処理は以下の順
	 *
     * --------MCNP/PHITSほぼ共通の処理
     * ・ファイルインクルード(inflがコメントアウトされていないことを確認しつつ)
     * ※MCNPのREADカード＋&行継続及び、PHITSのinfl:カードでの\行継続はエラーとなっているので
     * 　ここでは行末継続パターンは考えなくて良い。
	 * -------- ここからphits/mcnpの差が生じる
     *
     * MCNP:
     * ・行頭コメント処理
     * ・行末&行連結の処理
     * ・行頭5空白での行連結
     * 行継続はコメント削除後に実施する必要がある。(連結先を正しく認識するため)
     *
     *
     * PHITS：
     * ・定数定義の置換: (setはファイル全体で適用されるのでセクション分け前に適用する。)
     *	-------- ここからセクション依存
     * ・行頭コメント処理
     * ・行末\行連結の処理 (行連結はセクション依存しないが、セクション依存する行頭コメントの後に実施する必要がある)
     * ・改行挿入
	 *
	 */

}



void inp::InputData::dump(std::ostream &os) const
{
	for(auto& x: dataLines_) {
		os << x << std::endl;
	}
}


void inp::InputData::dumpData(std::ostream &os) const
{
	for(auto& x: dataLines_) {
		os << x.data << std::endl;
	}
}



void inp::InputData::dump(std::ostream &os, const std::list<inp::DataLine> &dataList)
{
	for(auto& x: dataList) {
		os << x << std::endl;
	}
}


void inp::InputData::dumpData(std::ostream &os, const std::list<inp::DataLine> &dataList)
{
	for(auto& x: dataList) {
		os << x.data << std::endl;
	}
}



// inputFileのstartLine	からendLineまでデータを読み込み、リストにして返す
std::list<inp::DataLine> inp::InputData::readFile(const std::string &parentFileName,
                                                  const std::shared_ptr<const std::filesystem::path> &absFilePath, bool echo,
                                                  std::size_t startLine, std::size_t endLine,
                                                  std::function<bool(std::string)> stopFunction)
{
    assert(absFilePath->is_absolute());
//    absFileName = utils::dequote('\"', absFileName);

    /*
	 * inputFileNameは相対パス、絶対パスどちらの場合もあり得る
	 * 入力ファイルの場合相対/絶対どちらでも差は出ない
	 * 問題はincludeする場合。この時パスの起点を
	 * ・カレントディレクトリとするか
	 * ・includeしている入力ファイルのディレクトリ
	 * のどちらに設定するか。
	 * → 明らかに入力ファイルのディレクトリとするのが正しい。
	 *
	 * ゆえにreadFileを再帰的に呼ぶ場合(＝includeを使用している場合)、
	 * 曖昧さを除くため(パスが存在する場合)パスを追加して呼ぶ
	 * またreadFileのinputFileNameはUTF8とすること。
	 *
	 */

    // windows環境ではファイル名はsjisでなければならない
    std::ifstream ifs(utils::utf8ToSystemEncoding(absFilePath->u8string()).c_str());
	if(ifs.fail()) {
        std::string message = "No such a input file \"" + absFilePath->u8string() + "\"";
		throw std::runtime_error(message);
	} else {
#ifdef ENABLE_GUI
		//mDebug() << "In InputData::readFile: path, parent, inpfile ==="<< path << "," << parentFileName << "," << inputFileName;
        emit fileOpenSucceeded(std::make_pair(parentFileName, absFilePath->u8string()));
#else
		(void) parentFileName;
#endif
	}

    std::list<DataLine> retlist;
	std::size_t lineNumber = 0;
	std::string buff;
	std::smatch sm;


	while(getline(ifs, buff)) {
		++lineNumber;
		utils::sanitizeCR(&buff);
        if(stopFunction && stopFunction(buff)) return retlist;

		// lineNumber < startLineなら開始行へ到達するまで早送り
		if(lineNumber < startLine) {
			while(getline(ifs, buff)) {
				++lineNumber;
				if(lineNumber == startLine) {
                    std::cout << "Start reading file =" << absFilePath->u8string()
							  << ":" << lineNumber << std::endl;
					break;
				}
				// 早送り中にEOFに来たらエラー
				if(ifs.eof()) {
					std::stringstream ss;
                    ss<< "Error: Unexpected EOF while reading file = " << absFilePath->u8string()
							  << ". start line=" << startLine << ", EOF line=" << lineNumber;
                    throw std::invalid_argument(ss.str());
				}
			}
		}
		// endLineを超えていたらbreakする。
        if(lineNumber > endLine) break;


		// ファイル名は大文字小文字区別ありなのでここで小文字化してはいけない
		// #以外の後置コメントパターンは即時処理して良い
		// MCNPでは「行頭継続＋後置コメント」のみはblank-line-delimiterと区別されるので
		// ここで後置コメントを削除すると区別がつかなくなるという問題がある。

		// MCNP READカード処理.
        // READカードパターンは行頭4文字以内から"read"なのでカード自体は行頭コメントの影響を受けない。
		// 但し引数はコメントアウトされたりして影響を請けるので考慮する必要がある。
		if(std::regex_search(buff, sm, mcnp::getReadCardPattern())) {
            // READカードを発見したらその行はコメント化して保存する
            retlist.emplace_back(DataLine(absFilePath, lineNumber, std::string("c Include by READ card = ") + buff, echo));

			// 前置コメントパターンはREADカードパターンと競合するのでREADの引数は含まれないことが保証されている。
			auto readCardResult = mcnp::procReadCard(sm.suffix());
            auto includedFilePath = std::make_shared<std::filesystem::path>(readCardResult.first);
			bool echoFlag = readCardResult.second;

            if(includedFilePath->u8string().empty()) {
                throw std::invalid_argument(utils::location(absFilePath->u8string() + ":" + std::to_string(lineNumber)) + " Read card requires a FILE parameter.");
			}
			// include対象が相対パスか絶対パスか判断してパスを追加
            if(includedFilePath->is_relative()) *includedFilePath = std::filesystem::absolute(*includedFilePath);

			// 再帰呼出し。echo=falseならNOECHOで読み込む
			try {
                auto includedVec = readFile(absFilePath->u8string(), includedFilePath, echoFlag && echo);
				retlist.insert(retlist.end(), includedVec.begin(), includedVec.end());
			} catch (std::runtime_error &re) {
				std::stringstream ss;
                ss << utils::location(absFilePath->u8string() + ":" + std::to_string(lineNumber)) << " " << "While reading included file, " << re.what();
                // 最初にエラーが発生した時点で例外を投げてそれ以上の読み込みは止める。どうせ入力内容に矛盾が生じてエラーの嵐になるから
				throw std::runtime_error(ss.str());
			}

		// PHITS includeカード処理
//		} else if (std::regex_search(buff, sm, phits::getIncludeCardPattern())) {
		} else if (std::regex_search(buff, sm, std::regex(R"(^ *[iI][nN][fF][lL]:)"))) {
            std::shared_ptr<std::filesystem::path> includedFilePath;
			std::pair<std::size_t, std::size_t> range;
			try {
				auto inflResult = phits::procInflCard(buff);
                includedFilePath = std::make_shared<std::filesystem::path>(inflResult.first);
				range = inflResult.second;
			} catch (std::invalid_argument &ia) {
                (void) ia;
                throw std::runtime_error(utils::location(absFilePath->u8string() + ":" + std::to_string(lineNumber)) + " Invalid infl: card, str=" + buff);
			}

			// 今のcard patternではemptyになるはずは無いが一応チェック
            if(includedFilePath->string().empty()) {
				std::cerr << "Warning! Argument of infl card is empty, ignored." << std::endl;
			} else {
                // include対象が相対パスなら親ディレクトリを追加
                if(includedFilePath->is_relative()) *includedFilePath = std::filesystem::absolute(*includedFilePath);

                try{
					// infl:にはnoechoオプションは無い
                    auto includedVec = readFile(absFilePath->u8string(), includedFilePath, false, range.first, range.second);
                    retlist.insert(retlist.end(), includedVec.begin(), includedVec.end());
				} catch(std::runtime_error &re) {
					std::stringstream ss;
                    ss << utils::location(absFilePath->u8string() + ":" + std::to_string(lineNumber)) << " " << "While reading an included file, " << re.what();
                    throw std::invalid_argument(ss.str());
                }
			}
		} else {
			//mDebug() << "data=" << DataLine(inputFileName, lineNumber, buff, echo);
            retlist.emplace_back(DataLine(absFilePath, lineNumber, buff, echo));
		}
	}  // getline終わり

    if(!parentFileName.empty() && !retlist.empty()) {
//		retlist.emplace_back(DataLine(inputFileName, lineNumber, std::string("c End file =") + inputFileName, echo));
        retlist.back().data += "$ END file = " + absFilePath->u8string();
	}
	return retlist;
}


void inp::InputData::removeComment(McMode mode, std::list<DataLine> *inputData)
{
    (void) mode;  // mode依存のコメント削除はここでやらなくなった
	// 行頭c空白 コメント行の削除
    inputData->remove_if([&](const DataLine& dl){return std::regex_search(dl.data, comm::getPreCommentPattern());});
}

// 後置連結->前置連結 の順に行連結を行う。拡張入力は連結する方としてもされる方としても扱わない。
// 第二引数は前置継続パターンを処理するかのフラグ
void inp::InputData::concatLine(std::list<DataLine> *inputData, bool enablePre, bool warnPhitsCompat)
{
    std::smatch sm;
	// 後置継続パターンの処理. セクション名が"cell", "surface"以外なら#コメント
    for(auto it = inputData->begin(); it != inputData->end(); ++it) {
		// 間違った入力データ構造になるので、この段階では拡張入力の行継続は展開しない。
		if(std::regex_search(it->data, sm, inp::org::getOriginalCommandPattern())) continue;

		std::string continuedLine = "";
		if(std::regex_search(it->data, sm, comm::getMcnpPostContinuePattern())) {
			if(warnPhitsCompat) mWarning(it->pos()) << "End-of-line continue pattern \"&\" is not phits-compatible.";
			continuedLine = sm.prefix();
		} else if(std::regex_search(it->data, sm, comm::getPhitsPostContinuePattern())) {
			continuedLine = sm.prefix();
		}

		if(!continuedLine.empty()) {
			// 後置継続パターンが出たら次の行のデータに前方連結し、現在行は削除
			std::list<inp::DataLine>::iterator next_it = it;
			// 拡張入力行には連結しないので通常入力行まで進める。
			while(++next_it, std::regex_search(next_it->data, sm, inp::org::getOriginalCommandPattern())) {
				if(next_it == inputData->end()) {
                    throw std::invalid_argument(utils::location(it->pos()) + "Continue pattern in the last line is invalid.");
				}
			}

			next_it->data = continuedLine + " " + next_it->data;
			it = inputData->erase(it);
			--it;
			continuedLine.clear();
		}
	}



	if(!enablePre) return;  //前置連結メタカード処理をしない場合はここでリターン
	// 前置継続パターンの処理。拡張入力行は前置パターンと重複しないので拡張入力のことは考慮しなくて良い。
    for(std::list<inp::DataLine>::iterator it = inputData->begin(); it != inputData->end(); ++it) {
		//mDebug() << "Checking pre-continue pattern. data=" << it->data << ", cont===" << ();
        if(std::regex_search(it->data, sm, comm::getPreContinuePattern())) {
			// 旧：先頭に5個以上空白があっても空白しかない行はblank-line-delimiterとして扱うので連結処理しない
			// 新：mcnp入力では「前置継続＋後置コメント」のみの行をdelimiter扱いしない。
			//    コレに対応するために先にdelimiterで入力を分割した後で継続行連結をする。
			//    ゆえにここでdelimiter扱いしてはならない。
			//if(it->data.find_first_not_of(" \t") == std::string::npos) continue;

			// 先頭行でcontカードが出たらおかしい。
            if(it == inputData->begin()) throw std::invalid_argument(utils::location(it->pos()) + " Continue pattern is invalid in the beginning");

            // 前置行継続パターンが出たら前の行にデータ連結し、連結元は削除
            std::list<inp::DataLine>::iterator prev_it = it;
            --prev_it;
            prev_it->data = prev_it->data + " " + std::string(sm.suffix());
            it = inputData->erase(it);
            --it;
		}
    }
}

void inp::InputData::expandIjmr(std::list<DataLine> *inputData, bool warnPhitsCompat)
{
	std::smatch sm;
//	const std::string separators = (mode == McMode::MCNP)? " =": " ";  // phitsでは"="は除去しない。
	const std::string separators = " ";  // phitsでは"="は除去しない。

	//std::cout << "seps=(" << separators << ")" << std::endl;
    for(auto& dl: *inputData) {
        try {
			// セクション文字列ではijmr展開しない
			if(!std::regex_search(dl.data, sm, inp::phits::getSectionPattern())) {
				dl.data = inp::DataLine::expandIJMR(dl, separators, warnPhitsCompat);
				utils::trim(&(dl.data));
			}
        } catch(std::invalid_argument &e) {
            throw std::invalid_argument(utils::location(dl.pos()) + " While expanding imr-expression, string = \"" + dl.data + "\"" + e.what());
        }
	}
}



void inp::InputData::replaceSemicolon(std::list<DataLine> *inputData, bool warnPhitsCompat)
{
	std::smatch sm;
    for(std::list<DataLine>::iterator it = inputData->begin(); it != inputData->end(); ++it) {
		if(std::regex_search(it->data, sm, inp::org::getOriginalCommandPattern())) continue;

        if(it->data.find(";") != std::string::npos) {
			auto dataVec = utils::splitString(";", it->data, true);
			if(!dataVec.empty() && warnPhitsCompat) {
                // ne=Nの後の;はphits非互換なので警告する。
                if(std::regex_search(dataVec.at(0), std::regex(R"( *n[aetrxyz] * =)"))) {
					mWarning(it->pos()) << "\";\" after number of group is not phits-compatible.";
				}
			}
            auto tmpfile = it->file;
            const std::size_t line = it->line;
            // ";"を含む現在行*itを削除
            it = inputData->erase(it);
            // eraseの返り値は次の要素なので巻き戻さなくて調度良い。
            for(auto &dat: dataVec) {
                // insertの返り値は挿入した要素, 挿入位置はposとpos-1の間
                it = inputData->insert(it, DataLine(tmpfile, line, dat));
                ++it;
            }
            --it; // ループ最初で加算されるので1つ巻き戻しておく必要がある。
        }
    }
}
