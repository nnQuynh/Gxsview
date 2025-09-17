/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cellcard_utils.hpp"

#include <list>
#include <map>
#include <tuple>
#include "cellcard.hpp"
#include "cardcommon.hpp"
#include "core/utils/message.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/stream_utils.hpp"
#include "core/geometry/surface/surfacemap.hpp"
#include "core/formula/logical/lpolynomial.hpp"

namespace {

bool solveLikeCardDependency(
    const std::unordered_map<std::string, inp::CellCard> &solvedCards,
    const std::unordered_map<std::string, inp::CellCard> &compCards,
    inp::CellCard *card)
{
    using namespace std::literals::string_literals;
    // LogicalExpression::fromStringは不正な式の場合例外を投げるので適切な位置でキャッチする必要がある。
    // 入力ファイルの内のエラー発生場所ががわかるところ、かつルーチンの一番深いところでcatchする
    assert(!card->likeTargetCell.empty());

    try{
        std::string dependingCellName = card->likeTargetCell;
//        mDebug() << "セルの依存解決開始。解決対象===" << card->toString();
//        mDebug() << "依存先のセル名===" << card->likeTargetCell;

        // 依存先セルがsolvedCardsあるいはcompCardsに見つかったら依存性を解決する。
        const inp::CellCard* likedTargetCard;
        auto it = solvedCards.find(card->likeTargetCell);
        if(it == solvedCards.end()) {
            it = compCards.find(card->likeTargetCell);
            if(it == compCards.end()) {
                mWarning() << "Like cell not found (error or multiplex like-but ). liked = " << card->likeTargetCell;
                return false;
            }
        }
        likedTargetCard = &(it->second);



        // likebutの時のlike先パラメータはTRCL以外を引きつぐ
        card->equation = likedTargetCard->equation;
        // ここでequationにセルコンプリメントがあればcomplimentTargetCellに代入しなけれなならない。
        auto compTargets = inp::GetComplimentCellNames(card->equation);  //依存先セル名を保存
        for(auto &dcellName: compTargets) dcellName = utils::canonicalName(dcellName);
        card->compTargetCells = compTargets;

        for(const auto &paramPair: likedTargetCard->parameters){
            card->parameters.insert(paramPair);
        }
        // likebutセルは MAT RHO処理をする。
        if(card->parameters.find("mat") != card->parameters.end()) {
            card->materialName = card->parameters.at("mat");
        } else {
            card->materialName = likedTargetCard->materialName;
        }
        if(card->parameters.find("rho") != card->parameters.end()) {
            card->density = utils::stringTo<double>(card->parameters.at("rho"));
        } else {
            card->density = likedTargetCard->density;
        }
        card->priority = std::max(likedTargetCard->priority + 1, card->priority);


        // これでdependingCellNameの依存関係は解決されたのでcard.likeTargetCellは削除
        card->likeTargetCell.clear();

    } catch (std::exception &e) {
        throw std::runtime_error(utils::location(card->pos()) + " While solving cell dependency, "  + e.what());
    }
    return card->likeTargetCell.empty();
}

bool solveComplimentCardDependency(
    const std::unordered_map<std::string, inp::CellCard> &solvedCards,
    inp::CellCard *dcard)
{
    // LogicalExpression::fromStringは不正な式の場合例外を投げるので適切な位置でキャッチする必要がある。
    // 入力ファイルの内のエラー発生場所ががわかるところ、かつルーチンの一番深いところでcatchする
    for(auto depIt = dcard->compTargetCells.begin(); depIt != dcard->compTargetCells.end();) {
        try{
            std::string dependingCellName = *depIt;
//            mDebug() << "セルの依存解決開始。解決対象===" << dcard->toString();
//            mDebug() << "依存先のセル名===" << dependingCellName;
            // 依存先セルがsolvedCardsに見つかったら依存性を解決する。
            if(solvedCards.find(dependingCellName) != solvedCards.end()) {
                // cardの生成が可能なタイミングになっているのでコンプリメントは式展開する。
//                mDebug() << "セル===" << dependingCellName << "は解決可能！";
                std::smatch sm;
//                std::string regexStr = std::string("# *(") + dependingCellName + ")([ :)(]|$)";
                std::string regexStr = std::string("# *(") + dependingCellName + ")([ #:)(]|$)";
                while(std::regex_search(dcard->equation, sm, std::regex(regexStr))) {
//					while(std::regex_search(dcard.equation, sm, std::regex(R"(#([\d\w\.]+)([ :)]|$))"))) {
                    const inp::CellCard dependedCard = solvedCards.at(sm.str(1));
                    auto sharpPos = static_cast<std::string::size_type>(std::distance(dcard->equation.cbegin(), sm[0].first));
                    auto numEnd = static_cast<std::string::size_type>(std::distance(dcard->equation.cbegin(), sm[1].second));
                    // 依存しているセルのa多項式
                    // polyonmial::toString()は面倒だがマップが必要。(NOTE mapへのポインタをpolynomialに持たせる？)
//                    std::string replacing = " " + lg::complimentedString<std::string>(dependedCard.equation);
                    std::string replacing = " " + lg::complimentedString<std::string>(dependedCard.equation);

//                    mDebug() << "compliment====#" << sm.str(1) << ", replacing====" << replacing;
                    dcard->equation.replace(sharpPos, numEnd - sharpPos, replacing);
                    dcard->priority = std::max(dependedCard.priority + 1, dcard->priority);
                }  // end while loop

                // これでdependingCellNameの依存関係は解決されたのでdcard.dependsから除く
                depIt = dcard->compTargetCells.erase(depIt);
            } else {
                ++depIt;
            }

        } catch (std::exception &e) {
            throw std::runtime_error(utils::location(dcard->pos()) + " While solving cell dependency, "  + e.what());
        }
    }  // dependセル1個処理ループ終わり
    return dcard->compTargetCells.empty();
}

}  // end anonymous namespace


/*
 * #  2 → 2を返す
 * (#2) → 2を返す。
 * # (2) →何も返さない。 surface complimentなのでcomplimentCell名ではないから
 */
// 論理多項式の文字列を受けとって依存先のセル名のベクトルを返す
std::vector<std::string> inp::GetComplimentCellNames(const std::string &str)
{
//    mDebug() << "\n### Enter GetComplimentCellNames, str===" << str;
    std::vector<std::string> retVec;
    std::string::size_type sharpPos, prevSharpPos = 0, targetEndPos, targetStartPos;
    while(sharpPos = str.find_first_of("#", prevSharpPos), sharpPos != std::string::npos) {
        targetStartPos = str.find_first_not_of(" ", sharpPos+1);
        if(targetStartPos == std::string::npos) throw std::invalid_argument("Equation ends with #. str=" + str);

//        targetEndPos = str.find_first_of(" :)(", targetStartPos+1);
        targetEndPos = str.find_first_of("# :)(", targetStartPos+1);

        std::string complimentTargetName = str.substr(targetStartPos, targetEndPos - targetStartPos);
//        mDebug() << "compliment target===" << complimentTargetName;
        if(complimentTargetName.empty()) {
            throw std::invalid_argument("Empty depending cell is detected. (maybe program error), str=" + str);
        } else if(complimentTargetName.front() == '(') {
            //throw std::invalid_argument("Cell name starts with \"(\". (maybe surf compliment hasn't processed), str="+str);
        } else {
            retVec.emplace_back(complimentTargetName);
        }
        prevSharpPos = sharpPos + 1;
    }
//    mDebug() << "### Exit GetComplimentCellNames, result===" << retVec;
    return retVec;
}




/*
 * unsolvedCardのlike-butを解決する。
 * 解決済みのカードはsolvedCardsへ移す。
 */
void inp::solveLikeBut(
    std::unordered_map<std::string, inp::CellCard> &solvedCards,
    std::unordered_map<std::string, inp::CellCard> &compCards,
    std::unordered_map<std::string, inp::CellCard> &likeCards)
{
    while(!likeCards.empty()) {
        auto likeCardCount = likeCards.size();
        for(auto it = likeCards.begin(); it != likeCards.end();) {
            inp::CellCard *lcard = &(it->second);

            // 依存性が解決できたらsolvedCardsに追加し、dependingCardsから削除する。
            //mDebug() << "解決試行：解決対象従属セルカード===" << dcard->toInputString();
            if(solveLikeCardDependency(solvedCards, compCards, lcard)) {
//                mDebug() << "like依存性解決成功結果===" << lcard->toString();
                if(!lcard->compTargetCells.empty()) {
                    compCards.emplace(lcard->name, *lcard);
                } else {
                    solvedCards.emplace(lcard->name, *lcard);
                }
                it = likeCards.erase(it);
            } else {
//                mDebug() << "直ちには解決不能(多重like-but)。card===" << lcard->toInputString();
                ++it;
            }
        }
        // whileループを1回通過して解決されたカードが1個もない場合は循環参照等で解決不能になっている。のでfatal
        if(likeCardCount == likeCards.size() && !likeCards.empty()) {
            // エラー表示には行番号で並んでいた方が都合が良いので行番号をキーにしたmapに詰め替える。
            std::map<int, inp::CellCard> depCards;
            for(auto it = likeCards.cbegin(); it != likeCards.cend(); ++it) {
                depCards.emplace(it->second.line, it->second);
            }
            std::string message;
            for(auto it = depCards.cbegin(); it != depCards.cend(); ++it) {
                // 最初のカードだけは絶対パスにしてあとは相対パスで。
                // 見やすいand InputViewerで位置がわかるように。
                if(it == depCards.cbegin()) {
                    message += utils::location(it->second.pos()) + " ";
                } else {
					message += std::string(it->second.file->filename().string()) + ":" + std::to_string(it->second.line) + " ";
                }
            }
            message += "Cell dependncy cannot be resolved, ";
            message += "depending on non-existing cell(s) or circular dependency.\n";
            for(const auto &cellPair: likeCards) {
                std::stringstream cellss;
                cellss << "Cell " << cellPair.first
                       << " depends on a cell by like but = " << cellPair.second.likeTargetCell << std::endl;
                message += cellss.str();
            }
            throw std::runtime_error(message);
        }
    }
}

void inp::applyExplicitTRCL(
    const std::unordered_map<size_t, math::Matrix<4>> &trMatrixMap,
    const std::shared_ptr<geom::SurfaceMap> &surfaceMap,
    std::unordered_map<std::string, inp::CellCard> *cards)
{
    // ############################## （同階層の）TRCLの解決 ################################
    /*
     * TRCLを処理してsurfaceMap_に書き込む
     * 1. TR行列を作成
     * 2．セルカードの多項式内のsurface名をTR後のものに置換
     * 3．TRしたsurfaceを新たに作成(※他のセルからはTRしていないsurfaceを参照しているのでTR前surfaceは削除してはならない)
     * 4．作成したsurfaceをsurfaceマップに登録
    */
    std::list<std::tuple<std::string, std::string, std::string>>  trCreatingSurfaceList;
    for(auto &cardPair: *cards) {
//        mDebug() << "cellName===" << cardPair.first << "card ===" << cardPair.second.toString();
        /*
         * solveTrclは
         *  TRCLによってセルカードの多項式中に含まれるsurface名をTR後のものに変更し、
         *  "TR対象surface名, TRCLしたセル名、TRSF文字列"のタプルリストを返す。
         */

        auto tmpList = cardPair.second.solveTrcl();
//        mDebug() << "After card ===" << cardPair.second.toString();
//        for(const auto &tup: tmpList) {
//            mDebug() << "surf===" << std::get<0>(tup) << ", cell===" << std::get<1>(tup) << ", trsf===" << std::get<2>(tup);
//        }


        trCreatingSurfaceList.insert(trCreatingSurfaceList.end(), tmpList.begin(), tmpList.end());
    }
    // TRCLで発生した新しいSurfaceの作成と登録
    for(auto &surfTuple: trCreatingSurfaceList) {
        //        mDebug() << "TRで新たに作成するsurfaceタプル(TR対象surface, 発生cell, trsf)="
        //                 << std::get<0>(surfTuple) << ", " << std::get<1>(surfTuple) << ", " << std::get<2>(surfTuple);
        surfaceMap->registerTrSurface(trMatrixMap, surfTuple);
    }

}


void inp::solveCompliment(
    std::unordered_map<std::string, inp::CellCard> &solvedCards,
    std::unordered_map<std::string, inp::CellCard> &compCards)
{
    // ################################ 補集合の解決 ######################
    //mDebug() << "comlpiment, like-but展開開始";

    //    mDebug() << "依存性解決前の独立セルカード";
    //    for(auto card: *solvedCards) {
    //        mDebug() << card.second.toString();
    //    }
    //    mDebug() << "従属補集合セルカード";
    //    for(auto card: compCards) {
    //        mDebug() << card.second.toString();
    //    }

    // 次に依存関係の解決。この時依存先がTRCLしているなら依存先の論理多項式はTRCL後の名前にする。
    while(!compCards.empty()) {
        auto compCardCount = compCards.size();
        for(auto it = compCards.begin(); it != compCards.end();) {
            inp::CellCard *dcard = &(it->second);

//           論理式中の依存セル名正準化をする。対象先のカード先頭相当のセル名は正準化済み
            /*
             * Cellcard::FromStringの方へ移したので不要
            std::smatch dcMatch;
            auto searchStartIt = dcard->equation.cbegin();
            while(std::regex_search(searchStartIt, dcard->equation.cend(), dcMatch, std::regex(R"(# *([0-9a-zA-Z_]*))"))) {
                std::string dcellName = utils::canonicalName(dcMatch.str(1));
                auto sharpPos = std::distance(dcard->equation.cbegin(), dcMatch[0].first);
                auto replacedEndPos = sharpPos + dcellName.size() +1;
                dcard->equation.replace(dcMatch[0].first, dcMatch[0].second, "#" + dcellName);
                searchStartIt = dcard->equation.cbegin(); // これは有効なiteratorか？
                std::advance(searchStartIt, replacedEndPos);
            }*/

            // 依存性が解決できたらsolvedCardsに追加し、dependingCardsから削除する。
            //mDebug() << "解決試行：解決対象従属セルカード===" << dcard->toInputString();
//            if(inp::CellCard::solveCardDependency(nameIndexMap, solvedCards, dcard)) {
            if(solveComplimentCardDependency(solvedCards, dcard)) {
                //mDebug() << "依存性解決成功結果===" << dcard->toInputString();
                solvedCards.emplace(dcard->name, *dcard);
                it = compCards.erase(it);
            } else {
                //mDebug() << "解決不能でした===" << dcard->toInputString();
                ++it;
            }
        }

        // whileループを1回通過して解決されたカードが1個もない場合は循環参照等で解決不能になっている。のでfatal
        if(compCardCount == compCards.size() && !compCards.empty()) {
            // エラー表示には行番号で並んでいた方が都合が良いので行番号をキーにしたmapに詰め替える。
            std::map<int, inp::CellCard> depCards;
            for(auto it = compCards.cbegin(); it != compCards.cend(); ++it) depCards.emplace(it->second.line, it->second);
            std::string message;
            for(auto it = depCards.cbegin(); it != depCards.cend(); ++it) {
                // 最初のカードだけは絶対パスにしてあとは相対パスで。
                // 見やすいand InputViewerで位置がわかるように。
                if(it == depCards.cbegin()) {
                    message += utils::location(it->second.pos()) + " ";
                } else {
					message += std::string(it->second.file->filename().string()) + ":" + std::to_string(it->second.line) + " ";
                }
            }
            message += "Cell dependncy cannot be resolved, ";
            message += "depending on non-existing cell(s) or circular dependency.\n";
            for(const auto &cellPair: compCards) {
                std::stringstream cellss;
                cellss << "Cell " << cellPair.first
                       << " depends on cell(s) " << PRINTABLE<std::vector<std::string>>(cellPair.second.compTargetCells) << std::endl;
                message += cellss.str();
            }
            throw std::runtime_error(message);
        }
    }
    //    mDebug() << "依存性解決 後 の独立セルカード";
    //    for(auto card: *solvedCards) {
    //        mDebug() << card.second.toString();
    //    }
}
