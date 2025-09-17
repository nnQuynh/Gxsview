/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TRACINGRAYDATA_HPP
#define TRACINGRAYDATA_HPP

#include <cassert>
#include <string>
#include <vector>

#include "core/math/nvector.hpp"


namespace img {

class TracingRayData {
public:
	TracingRayData(){;}
	TracingRayData(const math::Point &startPos,
                   const size_t &i,
                   const std::vector<std::string> &cells,
                   const std::vector<std::string> &materials,
                   const std::vector<double> &tlengths);

	// pos(cm)の位置のcell名を返す posは走査開始点を0cmとした座標系。
	std::string getCellName(const double &pos, const double &pixWidth) const;
    std::string getMatName(const double &pos, const double &pixWidth) const;
	const std::vector<double> &cellBoundPositions() const {return cellBoundPositions_;}
	const std::vector<std::string> &cellNames() const {return cellNames_;}
	const math::Point start() const {return startPos_;}
	const std::string toString() const;

private:
	math::Point startPos_;
	size_t index_;  // 何番目のデータか保持している。(PEND本来外部で持つべきか。)
    std::vector<std::string> cellNames_;
    std::vector<std::string> matNames_;
	std::vector<double> lengths_;
    std::vector<double> cellBoundPositions_; // Ray内でのcell境界の位置。始点が0

    // common routine for getCellName and getMatName
    std::string getName(double pos, double pixWidth, const std::vector<std::string> &container,
        const std::string &undefStr, const std::string &undefBoundStr, const std::string &boundStr) const;
};


}  // namespace img
#endif // TRACINGRAYDATA_HPP
