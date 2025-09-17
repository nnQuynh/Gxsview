/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "mcnpinput.hpp"

#include <deque>


#include "core/io/input/dataline.hpp"
#include "core/io/input/ijmr.hpp"
#include "core/io/input/inputdata.hpp"
#include "core/io/input/cellcard.hpp"
#include "core/io/input/common/commoncards.hpp"
#include "core/io/input/mcnp/mcnpcards.hpp"
#include "core/io/input/mcnp/modecard.hpp"
#include "core/physics/physconstants.hpp"
#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"

namespace {
// regexにmatchしたdataカード全てをlistにして返す
std::list<inp::DataLine> getDataCardsByRegex(const std::regex &reg, const std::list<inp::DataLine> &dataLines)
{
	std::list<inp::DataLine> retList;
	for(auto &dl: dataLines) {
		if(std::regex_search(dl.data, reg)) {
			retList.push_back(dl);
		}
	}
	return retList;
}

void expandVerticalInput(std::list<inp::DataLine> &cards)
{
//    std::list<inp::DataLine> &cards = cardsVec_.at(i);
    std::smatch sm;
    for(auto it = cards.begin(); it != cards.end();it++) {
        if(std::regex_search(it->data, sm, std::regex(R"(^ {0,4}#(.*)$)"))) {
//            mDebug() << "Vertical Input !!!!! data===" << it->data;
            int vinputStartLine = it->line;  // start line number of the vertical input
            auto vinputFile = it->file;

            std::vector<std::string> vcardEntries = utils::splitString(" ", sm.str(1));
            it = cards.erase(it);  // remove titles line

            while(it != cards.end()) {
                // if valid card comes, the vertical input is ended.
                if (inp::mcnp::isValidMcnpCard(it->data) || it->data.find_first_not_of(" \t") == std::string::npos) break;

                std::vector<std::string> params = utils::splitString(" ", it->data);
                it = cards.erase(it);
                if(params.size() == vcardEntries.size()) {
                    // case1 optional integer is omitted.
                    for(size_t j = 0; j < vcardEntries.size(); ++j) vcardEntries.at(j) += " " + params.at(j);
                } else if(params.size() == vcardEntries.size() + 1) {
                    // case2 optional integer exists
                    for(size_t j = 0; j < vcardEntries.size(); ++j) vcardEntries.at(j) += " " + params.at(j+1);
                } else {
                    // case 3 error
                    throw std::invalid_argument(utils::location(it->pos()) + " Number of vertical input parameters is invalid.");
                }
            }

            // Here, it points a usual input dataline. The vertical input is ended)
            for(auto bit = vcardEntries.rbegin(); bit != vcardEntries.rend(); ++bit) {
                it = cards.insert(it, inp::DataLine(vinputFile, vinputStartLine, std::move(*bit)));
            }
//            mDebug() << "vcards===" << vcardEntries;
        }  // end 1 vertical input
    }
}







}  // end anonymous namespace

void inp::mcnp::McnpInput::init()
{
	// titleはセルカードを含むブロックの1行目なのでここでは取得しない
    inp::InputData::init();

	// SC, titleの他、セル名や面名にi j m rを使い得るようにするのでdataList一括のijmr展開はダメ
	// 必要箇所に来たところでinp::DataLine::expandIjmr(std::string*)みたいなのを使う

	/*
	 * Inputdata::initでinclude処理と行中コメント削除をしてしまうと
	 * ここで「継続と後置コメントのみ」の行はここでは削除されているので
	 * blank-line-delimiterとして扱われてしまう
	 *
	 * MCNPでは
	 * ・継続行パターンのみ＋後置コメント  → 前の行に連結したうえで後置コメント削除
	 * ・blank-line-delimiterかつ前置継続行（後置コメントなし)→ blank-line-delimiter扱い
	 * ゆえにここではまだ後置コメントは削除してはならない。(blank-line-delimiterと区別できなくなる)
	 *
	 */

	// まず空白行でカード集ごとに分割。
	std::list<inp::DataLine> tmpDataList;
	for(auto &dl: dataLines_) {
		//mDebug() << std::string("data===") + "\"" + dl.data + "\"";
		// blank-line-delimiter判定。 空白とタブ以外の文字は無い場合。
		if(dl.data.find_first_not_of(" \t") != std::string::npos) {
			// 非デリミタ行
			//mDebug() << "Not delimter !!!!";
			tmpDataList.emplace_back(dl);
		} else {
			//mDebug() << "Blank-line-delimtier";
			// dl.dataがデリミタ かつ tmpDataListがemptyということは連続blank-line-delimite
            if(tmpDataList.empty()) {
                if(!config_.quiet) mWarning(dl.pos(), "sequential multiple blank-line-delimter found. Input file reading ended.");
				//break;
			} else {
				cardsVec_.emplace_back(std::move(tmpDataList));
				tmpDataList.clear();
			}
		}
	}
	if(!tmpDataList.empty())cardsVec_.emplace_back(std::move(tmpDataList));



    if(cardsVec_.empty()) throw std::runtime_error(absInputFilePath_->u8string() + " is empty.");
	// 末尾の空白は別に認めてもいいのでcardsVecを後ろから空白が続く時は削除する。
	while(cardsVec_.back().empty()) cardsVec_.pop_back();


    /*
     * The structure of mcnp input is
     * 1. messageblock(optional)
     * 2. title
     * 3. cell-block
     * 4. surf-block
     * later than 5. enything-else-is-acceptable
     *
     * Therefore
     * 1st Remove message block,
     * 2nd Remove title(even comment-outed line shoud be treated as title!)
     * 3rd Remove comments
     */

    /*
     * Message blockの解釈は以下の通り
     * message:以下,次のblank-line-delimiterまでがmessageblockになる。
     * ・コメントアウトは普通の入力業と同じ
     * ・(継続行パターンが無くても)複数行継続
     * ・内容はコマンドライン引数と同じ(inp以外)
     *
     */


    const std::list<inp::DataLine> &messageBlock = cardsVec_.front();
    inp::DataLine messageDataLine = messageBlock.front();
    std::smatch sm;
    if(std::regex_search(messageDataLine.data, sm, std::regex(R"(^ *message:(.*)$)", std::regex_constants::icase))) {
        // 1st block is a message-block
        message_ = sm.str(1);
        // concat message block
        for(auto it = messageBlock.cbegin(); it != messageBlock.cend(); ++it) {
            if(it != messageBlock.cbegin()) message_ += " " + it->data;
        }
        // remove message block
        cardsVec_.pop_front();
        //mDebug() << "message_===" << message_;
    }

	// ブロック数のチェックとタイトル取得  
    if(cardsVec_.size() < 3 || cardsVec_.size() >= 4) {
		std::stringstream errss;
        for(size_t i = 0; i < cardsVec_.size(); ++i) {
			// フルパスだとわけわからんからここでファイル名だけにする。
			errss << std::string(cardsVec_.at(i).front().file->filename().string()) + ":" + std::to_string(cardsVec_.at(i).front().line);
            if(i != cardsVec_.size()-1) errss << ", ";
		}
		std::string errmess = errss.str();
        if(cardsVec_.size() < 3) {
            std::stringstream ss;
            ss << utils::location(cardsVec_.front().front().pos())
               << " Number of card blocks should be more than 3, actual="
               << cardsVec_.size() << ". Blocks started at " << errmess;
            throw std::invalid_argument(ss.str());
        } else {
            if(!config_.quiet)mWarning(cardsVec_.front().front().pos(),
                "Number of card blocks should be more than 3, actual=",
                cardsVec_.size(), ". Blocks started at ", errmess);
        }
    }

    title_ = cardsVec_.front().front().data;
    cardsVec_.front().pop_front();

//    mDebug() << "title===" << title_;
//    mDebug() << "CardsVec size===" << cardsVec_.size();
//    for(size_t i = 0; i < cardsVec_.size(); ++i) {
//        mDebug() << "i ===" << i << "CardsSize====" << cardsVec_.at(i).size();
//        mDebug() << cardsVec_.at(i);
//    }



	// mcnpではタイトル行がコメント行の場合でもタイトル行として解釈するので、コメント処理はタイトル取得後
	for(size_t i = 0; i < cardsVec_.size(); ++i) {
		for(auto it = cardsVec_.at(i).begin(); it !=  cardsVec_.at(i).end(); ++it) {
			comm::removeMcnpPostComment(&(it->data));    // mcnp式後置コメントの除去
			comm::removePhitsPostCommentsExceptSharp(&(it->data));  // phits式後置コメントの除去
		}
		// 行頭コメントアウト行のカット
        InputData::removeComment(config_.mode, &cardsVec_.at(i));

        // vertical入力をhorizontal入力に変換
        // cardsVec_.at() は std::list<inp::DataLine>
        // Vertical Input(MCNP)
        expandVerticalInput(cardsVec_.at(i));

        // 継続行連結はコメント削除後にしないと、コメントを挟んだ場合、コメント行に連結されてしまう
		inp::InputData::concatLine(&cardsVec_.at(i), true, false);



















	}

//    mDebug() << "\n 継続処理、コメント除去後";
//    mDebug() << "title===" << title_;
//    mDebug() << "CardsVec size===" << cardsVec_.size();
//    for(size_t i = 0; i < cardsVec_.size(); ++i) {
//        mDebug() << "i ===" << i << "CardsSize====" << cardsVec_.at(i).size();
//        mDebug() << cardsVec_.at(i);
//    }



    // 最初に構築すべきはMaterialsなので、そのためのvector<ptype>をDatacardsから取得する
    assert(cardsVec_.size() >= 3);

//    for(size_t i = 0; i < cardsVec_.size(); ++i) {
//        mDebug() << "\ncard block number i === " << i;
//        for(auto &dl: cardsVec_.at(i)) {
//            mDebug() << dl;
//        }
//    }


	cellCards_ = cardsVec_.at(0);
	surfaceCards_ = cardsVec_.at(1);
	// Material名にstringを受け入れたい。かつModeとかぶらないように、カード名の次の入力は数値という条件を追加。



	/*
	 *
	 * materialCards_ = getDataCardsByRegex(std::regex(R"(^ {0,4}m(\"\w+\"|[0-9]+) +)", std::regex_constants::icase), cardsVec_.at(2));
	 * transformCards_ = getDataCardsByRegex(inp::comm::TrCard::regex(), cardsVec_.at(2));
	 * ↑だと↓のような6013の継続行をミスっているイリーガルな入力がエラーにならない
	 * M1 6000 1.0
	 * M2 6012 0.989
	 *   6013 0.011
	 * M3 6012 1.0
	 *
	 * 一行レベルでの正規表現マッチングでmatcard抜き出ししているから。
	 */

	// 真面目なデータカードからのmat,trカード抽出
	const std::regex matCardRegex(R"(^ {0,4}m(\"\w+\"|[0-9]+) +)", std::regex_constants::icase);
	const std::regex trCardRegex = inp::comm::TrCard::regex();
	const std::regex errorRegex(R"(^ {0,4}[0-9]+)");  // 数字から始まるカードは明らかにエラー
	for(const auto &dl: cardsVec_.at(2)) {
		if(std::regex_search(dl.data, matCardRegex)) {
			materialCards_.emplace_back(dl);
		} else if(std::regex_search(dl.data, trCardRegex)) {
			transformCards_.emplace_back(dl);
		} else if(std::regex_search(dl.data, errorRegex))
            throw std::runtime_error(utils::location(dl.pos()) + std::string(" \"") + dl.data +"\" is an invalid data card.");
	}


	// mcnp/phits共通カードはここで小文字化する。 TODO セルカードはtfile=があるのでできればここではまだ小文字化したくない
	InputData::toLowerDataLines(&cellCards_);
	InputData::toLowerDataLines(&surfaceCards_);
	InputData::toLowerDataLines(&materialCards_);
	InputData::toLowerDataLines(&transformCards_);

	/*
	 * ここでijmr展開したいが、 セルカードでのijmrは
	 * ・fill=でuniv番号指定でRを使用する。
	 * ・TRCL, FILL時TRCLで ijmr 全て使用する。
	 * わけであり、セル名に文字列を認めるのなら、引数、セル名を区別する必要があり、
	 * またi,j,m,rは予約語としてセル名、サーフェイス名として認めない措置が必要。
	 *
	 * → 結局CellCard::fromStringにijmr展開を移したのでここでは扱わない。
	 *
	 * TODO surfaceCardsは？
	 * material, transformはここで展開する。
	 */
	for(auto &dl: transformCards_) {
		inp::ijmr::expandIjmrExpression(" ", &dl.data);
	}


	/*
	 *  mcnpのxsdir設定は
	 * 1．実行時にxsdir=で指定する。 → コンストラクタでxsdirFileName_にセット済み
	 * 2. メッセージブロックでの指定
	 * 3．入力ファイルのメッセージブロックでのDATAPATH=datapath の下のxsdir
	 * 4．カレントディレクトリ
	 * 5．環境変数
	 */
    if(config_.xsdir.empty()) {
		if(!xsdirArg().empty()) {
            config_.xsdir = xsdirArg();
        } else if(!datapath().empty()) {
            config_.xsdir  =  datapath() + PATH_SEP + "xsdir";
		} else {
            config_.xsdir  = InputData::getAlternativeXsdirFileName(config_.quiet);
		}
	}
    if(!config_.xsdir.empty()) {
        if(utils::isRelativePath(config_.xsdir)
            && !dir().empty()) config_.xsdir  = dir() + PATH_SEP + config_.xsdir;

	}
	// TODO データカードは個別カードに振り分けたほうが良いかも。全カードのregex適用するのは無駄だから。

	// DEBUG
    if(config_.verbose)mDebug() << cellCards_;
    if(config_.verbose)mDebug() << surfaceCards_;
}


std::string inp::mcnp::McnpInput::datapath() const
{
	auto dpath = datapathArg();
	if(dpath.empty()) {
		return dpath;
	} else if(utils::isRelativePath(dpath)) {
        return dir() + PATH_SEP + dpath;
	} else {
		return dpath;
	}
}

const std::string inp::mcnp::McnpInput::xsdirArg() const
{
	std::smatch sm;
	std::string xsdirArg;
	if(std::regex_search(message_, sm, std::regex(R"(xsdir[= ] *(\S*))", std::regex_constants::icase))) {
		xsdirArg = sm.str(1);
		utils::trim(&xsdirArg);
	}
	return xsdirArg;
}

const std::string inp::mcnp::McnpInput::datapathArg() const
{
	std::smatch sm;
	std::string datapath;
	if(std::regex_search(message_, sm, std::regex(R"(datapath[= ] *(\S*))"))) {
		datapath = sm.str(1);
		utils::trim(&datapath);
	}
	return datapath;
}


std::vector<phys::ParticleType> inp::mcnp::McnpInput::particleTypes() const
{
    std::list<inp::DataLine> modeLineList = getDataCardsByRegex(ModeCard::regex(), cardsVec_.at(2));

	inp::DataLine modeLine;
    if(modeLineList.size() == 0) {
		mWarning() << "MODE card is missing, MODE N was applied.";
		modeLine.data = "MODE N"; // Nがデフォルト値
    } else if(modeLineList.size() != 1) {
		std::string err = "Multiple mode cards, location =";
        for(auto &dl: modeLineList) err += " " + dl.pos();
        mWarning(modeLineList.front().pos()) << err;
        modeLine = modeLineList.front();
	} else {
        modeLine = modeLineList.front();
	}

	auto modecard = mcnp::ModeCard(modeLine.data);

	std::string arg = modecard.argument();
	utils::tolower(&arg);
	auto modeArgVec = utils::splitString(" ", arg, true);
	std::vector<phys::ParticleType> ptypes;
	for(auto &modeStr: modeArgVec) {
		ptypes.emplace_back(phys::strToParticleType(modeStr));
	}

    if(config_.verbose) mDebug() << "particle types:" << ptypes;
//	for(size_t i = 0; i < ptypes.size(); ++i) {
//		mDebug() << "   i===" << i << phys::particleTypeTostr(ptypes.at(i));
//	}
	return ptypes;
}


#include <regex>
bool inp::mcnp::McnpInput::isPhotonuclearEnabled() const
{
    const size_t PHOTONUCLEAR_TARGET = 3;
    // return true if 4th argument of PHYS:P is nonzero
    // TODO implement this.
    std::regex pPhysRegex(R"(^ {0,4}phys: *p *(.*)$)", std::regex_constants::icase);
    std::list<inp::DataLine> pPhysCardList = getDataCardsByRegex(pPhysRegex, cardsVec_.at(2));
    if(pPhysCardList.empty()) {
        return false;
    } else if(pPhysCardList.size() >= 2) {
        auto it = pPhysCardList.cbegin();
        ++it;
        mWarning() << it->pos() << "PHYS:P card is duplicated. Ignored.";
    }

    auto pPhysString = inp::DataLine::expandIJMR(pPhysCardList.front(), " ", false);
    std::smatch sm;
    if(std::regex_search(pPhysString, sm, pPhysRegex)) {
        std::string pPhysArgString = sm.str(1);
        auto args = utils::splitString(" ", pPhysArgString, true);
        if(args.size() < PHOTONUCLEAR_TARGET || !utils::isInteger(args.at(PHOTONUCLEAR_TARGET))) return false;
        return utils::stringTo<int>(args.at(PHOTONUCLEAR_TARGET)) != 0;
    }

    return false;
}
