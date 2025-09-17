/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CELLCARD_UTILS_HPP
#define CELLCARD_UTILS_HPP

#include <string>
#include <unordered_map>
#include <vector>
#include "core/math/nmatrix.hpp"

namespace geom {
class SurfaceMap;
}

namespace inp{

struct CellCard;

/*
 * #  2 → 2を返す
 * (#2) → 2を返す。
 * # (2) →何も返さない。 surface complimentなのでcomplimentCell名ではないから
 */
// 論理多項式の文字列を受けとって依存先のセル名のベクトルを返す
std::vector<std::string> GetComplimentCellNames(const std::string &str);

// cardのlike依存を解決する。
void solveLikeBut(
    std::unordered_map<std::string, inp::CellCard> &nonLikeCards,
    std::unordered_map<std::string, inp::CellCard> &compCards,
    std::unordered_map<std::string, inp::CellCard> &likeCards);

void applyExplicitTRCL(
    const std::unordered_map<size_t, math::Matrix<4>> &trMatrixMap,
    const std::shared_ptr<geom::SurfaceMap> &surfaceMap,
    std::unordered_map<std::string, inp::CellCard> *cards);


void solveCompliment(
    std::unordered_map<std::string, inp::CellCard> &solvedCards,
    std::unordered_map<std::string, inp::CellCard> &compCards);




}  // end namespace inp

#endif // CELLCARD_UTILS_HPP
