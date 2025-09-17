/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "tracingraydata.hpp"

#include <iostream>

#include "core/reserved.hpp"
#include "core/utils/message.hpp"
#include "core/math/constants.hpp"

//    // 境界、未定義境界の判定をするためにgetCellNameで以下の領域名が必要
//	std::string undefinedRegionName_;  // 未定義領域の領域名(セル名)
//	std::string undefinedBoundRegionName_;  // 未定義領域境界の領域名
//	std::string boundRegionName_;  // 通常境界の領域名

//  それぞれ  res::UNDEF_CELLNAME(), res::UBOUND_CELLNAME(), res::BOUND_CELLNAME()));

// Traceしたデータを元にpos位置の幅pixWidxのピクセルのデータ名を決定する。
img::TracingRayData::TracingRayData(const math::Point &startPos,
                                    const size_t &i,
                                    const std::vector<std::string> &cells,
                                    const std::vector<std::string> &materials,
                                    const std::vector<double> &tlengths)
    :startPos_(startPos), index_(i)
{
	//assert(cells.size() == tlengths.size());
	if(cells.size() != tlengths.size()) {
		// FXIME何故かここに入ってかつ下のthrowが無視されることがある。さらにその時以後plotterがコマンドを受け付けなくなる。上でcatchして無視しているっぽい
		mDebug() << "i=" << index_;
		mDebug() << "cells=" << cells;
		mDebug() << "tlengths=" << tlengths;
		abort();
		throw std::invalid_argument("TracingRayData() size of cells and tlengths are different");
	}
	assert(!cells.empty());
    assert(cells.size() == materials.size());

	// 同じcellBoundPositionをまたいで同じセルがあった場合一つにまとめる。
	cellNames_.push_back(cells.at(0));
    matNames_.emplace_back(materials.at(0));
	lengths_.push_back(tlengths.at(0));
	for(size_t i = 1; i < cells.size(); ++i) {
		if(i == 0 || cells.at(i) != cellNames_.back()) {
		// 最初の要素か、前回追加したセル名とcells.at(i)が同じ場合はデータを追加。
			cellNames_.push_back(cells.at(i));
            matNames_.push_back(materials.at(i));
			lengths_.push_back(tlengths.at(i));
		} else {
		// 同じセルが連続している場合 track lengthを加算して要素は増やさない。
			lengths_.back() += tlengths.at(i);
		}
	}

	// オブジェクト構築時にセル境界位置を絶対座標化しておく。
	double pos = 0;
	for(size_t i = 0; i < lengths_.size(); ++i) {
		pos +=lengths_.at(i);
		cellBoundPositions_.push_back(pos);
	}
    assert(cellNames_.size() == matNames_.size());
}



// 境界画素(境界ピクセル)はここのルーチンで生成される。
std::string img::TracingRayData::getCellName(const double &pos, const double &pixWidth) const
{
	// コンストラクタでまとめたので、同名セルが境界をまたいで連続することはない。
	//mDebug() << "pos=" << pos << "pwid=" << pixWidth;
	// 一番上のcellBoundPositionはセル境界ではなくtrack lengthの終わりなのでcell境界として扱わない。
	for(size_t i = 0; i < cellBoundPositions_.size()-1; ++i) {
		double distance = cellBoundPositions_.at(i) - pos;
		if(std::abs(distance) <= 0.5*pixWidth   // 「セル境界がpixel境界上かpixel内部にあり」
		&& ( (std::abs(distance) != 0.5*pixWidth)  // かつ「セル境界がpixel境界上には無いか
			|| (std::abs(distance) == 0.5*pixWidth && distance > 0) )) { // 上側pixel境界上にある」。

			// ここまで来たらcell境界が最低一つはpixelの内部(かpix上側境界上)にあると言える。
			if(i == cellBoundPositions_.size() - 1) {
				// 一番上のcellBoundPositionの判定では誤差が積もって
				// 本来pixel上側とcell最上側境界がcell内に含まれてしまうケースがある。
				mDebug() << "pos=" << pos << ",Cboundpos=" << cellBoundPositions_.at(i) << "distance=" << distance;
//				return cellNames_.at(i) == res::Cell::UNDEF_CELL_NAME ? res::Cell::UBOUND_CELL_NAME : res::Cell::BOUND_CELL_NAME;
                return cellNames_.at(i) == res::UNDEF_CELLNAME ? res::UBOUND_CELLNAME : res::BOUND_CELLNAME;
			// 現在セルか次のセルがundefならundefbound。
//			} else if(cellNames_.at(i) == res::Cell::UNDEF_CELL_NAME
//					|| cellNames_.at(i+1) == res::Cell::UNDEF_CELL_NAME) {
            } else if(cellNames_.at(i) == res::UNDEF_CELLNAME
                    || cellNames_.at(i+1) == res::UNDEF_CELLNAME) {
//					ここで二重定義領域の境界を見つけようとしても無駄。tracingdataに重複領域が出てくることはないから。
//					|| cellNames_.at(i) == res::Cell::DOUBLE_NAME
//					|| cellNames_.at(i+1) == res::Cell::DOUBLE_NAME) {
                return res::UBOUND_CELLNAME;
			} else {
                return res::BOUND_CELLNAME;

			}

		} else {
			// ここに来たらセル境界はpixel内あるいは上側pixel境界にはない
			// pixel上側を超えるcell境界が見つかればそのcell名を返す。
			if(cellBoundPositions_.at(i) > pos + 0.5*pixWidth) {
				return cellNames_.at(i);
			}
		}
    }  // end i loop

	// ここまででデータが見つからなければ最後のcellを適用する。
	// pixelがtrack lengthからはみ出ていた場合警告する。
	if(pos > cellBoundPositions_.back()) {
		std::cerr << "Warning: x=" << pos + 0.5*pixWidth << "is out of track length(="
				  << cellBoundPositions_.back() << "). last cell data was used." << std::endl;
		//mDebug() << pos + 0.5*pixWidth - cellBoundPositions_.back();
	}
    return cellNames_.back();
}

std::string img::TracingRayData::getMatName(const double &pos, const double &pixWidth) const
{
    return getName(pos, pixWidth, matNames_, res::UNDEF_MATNAME, res::UBOUND_MATNAME, res::BOUND_MATNAME);
}

const std::string img::TracingRayData::toString() const
{
	std::stringstream ss;
	ss << "index=" << index_ << ", cells=";
	for(size_t i = 0; i < cellNames_.size(); ++i) {
		if(i != 0) ss << " ";
		ss << cellNames_.at(i);
	}
	ss << ", lengths=";
	for(size_t i = 0; i < lengths_.size(); ++i) {
		if(i != 0) ss << " ";
		ss << lengths_.at(i);
	}
    return ss.str();
}

std::string img::TracingRayData::getName(
    double pos,
    double pixWidth,
    const std::vector<std::string> &container,
    const std::string &undefStr,
    const std::string &undefBoundStr,
    const std::string &boundStr) const
{
    // コンストラクタでまとめたので、同名セルが境界をまたいで連続することはない。
    //mDebug() << "pos=" << pos << "pwid=" << pixWidth;
    // 一番上のcellBoundPositionはセル境界ではなくtrack lengthの終わりなのでcell境界として扱わない。
    for(size_t i = 0; i < cellBoundPositions_.size()-1; ++i) {
        double distance = cellBoundPositions_.at(i) - pos;
        if(std::abs(distance) <= 0.5*pixWidth   // 「セル境界がpixel境界上かpixel内部にあり」
            && ( (std::abs(distance) != 0.5*pixWidth)  // かつ「セル境界がpixel境界上には無いか
                || (std::abs(distance) == 0.5*pixWidth && distance > 0) )) { // 上側pixel境界上にある」。

            // ここまで来たらcell境界が最低一つはpixelの内部(かpix上側境界上)にあると言える。
            if(i == cellBoundPositions_.size() - 1) {
                // 一番上のcellBoundPositionの判定では誤差が積もって
                // 本来pixel上側とcell最上側境界がcell内に含まれてしまうケースがある。
                mDebug() << "pos=" << pos << ",Cboundpos=" << cellBoundPositions_.at(i) << "distance=" << distance;
                //				return container.at(i) == res::Cell::UNDEF_CELL_NAME ? res::Cell::UBOUND_CELL_NAME : res::Cell::BOUND_CELL_NAME;
                return container.at(i) == undefStr ? undefBoundStr : boundStr;
                // 現在セルか次のセルがundefならundefbound。
                //			} else if(container.at(i) == res::Cell::UNDEF_CELL_NAME
                //					|| container.at(i+1) == res::Cell::UNDEF_CELL_NAME) {
            } else if(container.at(i) == undefStr
                || container.at(i+1) == undefStr) {
                return undefBoundStr;
            } else {
                return boundStr;
            }

        } else {
            // ここに来たらセル境界はpixel内あるいは上側pixel境界にはない
            // pixel上側を超えるcell境界が見つかればそのcell名を返す。
            if(cellBoundPositions_.at(i) > pos + 0.5*pixWidth) {
                return container.at(i);
            }
        }
    }  // end i loop

    // ここまででデータが見つからなければ最後のcellを適用する。
    // pixelがtrack lengthからはみ出ていた場合警告する。
    if(pos > cellBoundPositions_.back()) {
        std::cerr << "Warning: x=" << pos + 0.5*pixWidth << "is out of track length(="
                  << cellBoundPositions_.back() << "). last cell data was used." << std::endl;
        //mDebug() << pos + 0.5*pixWidth - cellBoundPositions_.back();
    }
    return container.back();
}
