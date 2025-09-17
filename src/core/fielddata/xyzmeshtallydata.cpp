/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "xyzmeshtallydata.hpp"

#include <algorithm>
#include <bitset>
#include <limits>
#include <fstream>
#include <sstream>
#include <vector>

#include "core/utils/container_utils.hpp"
#include "core/utils/file_utils.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/container_utils.hpp"
#include "meshtallyheader.hpp"
#include "core/io/input/phits/phitsmeshtallyfile.hpp"

using namespace std::literals;

namespace {

const double MIN_VALUE = std::numeric_limits<double>::min()*100;
const double NEAREST_DISTANCE = 1e-15;

double getDist(double x1, double y1, double z1, double x2, double y2, double z2)
{
    return std::sqrt((x1-x2)*(x1-x2) + (y1-y2)*(y1-y2) + (z1-z2)*(z1-z2));
}
double getDistProd(double x1, double y1, double z1, double x2, double y2, double z2, bool debugFlag = false)
{
    if(debugFlag) {
        mDebug() << "gridCenter ===" << x1 << y1 << z1;
        mDebug() << "displacement vector ===" << x1-x2 << y1-y2 << z1-z2;
    }
    return abs((x1-x2)*(y1-y2)*(z1-z2));
}



}  // end anonymous namespace



std::shared_ptr<const fd::XyzMeshTallyData> fd::XyzMeshTallyData::createFromMcnpFile(
    const std::shared_ptr<const fd::MeshTallyHeader> &header,
    std::ifstream &ifs,
    bool withEnergyColumn)
{
    const size_t DATA_INDEX = withEnergyColumn ? 4 : 3;
    const size_t RERR_INDEX = DATA_INDEX + 1;

    std::vector<double> dvec, data, rerrs;
    const size_t numData = (header->grids[0].size()-1)*(header->grids[1].size()-1)*(header->grids[2].size()-1);
    data.reserve(numData);
    rerrs.reserve(numData);
    std::string buff;

    for(size_t i = 0; i < numData; ++i) {
        std::getline(ifs, buff);
        utils::sanitizeCR(&buff);
//        mDebug() << "buf===" << buff;
        if(ifs.eof()) throw std::invalid_argument("While reading meshtal data values, unexpected EOF");
        dvec = utils::stringVectorTo<double>(utils::splitString(" ", buff, true));
        data.emplace_back(dvec.at(DATA_INDEX));
        rerrs.emplace_back(dvec.at(RERR_INDEX));
    }

    return std::make_shared<const fd::XyzMeshTallyData>(header, data, rerrs);
}

std::vector<std::shared_ptr<const fd::AbstractMeshFieldValues>>
    fd::XyzMeshTallyData::createDatasetFromPhitsFile(const std::shared_ptr<const fd::MeshTallyHeader> &header, std::ifstream &ifs, inp::phits::AXISTYPE axis)
{
    if(header->type != MESHTYPE::PHITS_XYZ) {
        throw std::invalid_argument("Only xyz mesh is implemented for phits tally.");
    }

    std::vector<std::shared_ptr<const fd::AbstractMeshFieldValues>> tallyDataVec;

//    mDebug() << "header ===\n" << header->info();
    const size_t nx = header->grids[0].size()-1, ny = header->grids[1].size()-1,
                 nz = header->grids[2].size()-1, ne = header->grids[3].size()-1;
    const size_t numValues = nx*ny*nz*ne;  // Number of tallied values.
    size_t numBlocks;         // Number of data block. 1 block is corresponding 1 sectional data.
    size_t numValuesInBlock;  // Number of tallied values in a block,
    size_t numBlockInEgroup;  // Number of data block in a energy group

    if(axis == inp::phits::AXISTYPE::XY) {
        numValuesInBlock = nx*ny;
    } else if(axis == inp::phits::AXISTYPE::YZ) {
        numValuesInBlock = ny*nz;
    } else if(axis == inp::phits::AXISTYPE::ZX) {
        numValuesInBlock = nz*nx;
    } else {
        throw std::runtime_error("Axis type = "s + inp::phits::axisToStr(axis) + " is not implemented yet.");
    }
    numBlocks = numValues/numValuesInBlock;
    numBlockInEgroup = numBlocks/ne;

    std::vector<std::vector<double>>dataSet(ne);
    for(auto &eachData: dataSet) eachData.resize(numBlockInEgroup*numValuesInBlock);

    std::string buff;
    size_t xindex, yindex, zindex;
    // ここからデータブロック読み取り
    for(size_t i = 0; i < numBlocks; ++i) {
        size_t eindex = i%ne;
        std::vector<double> values;
        size_t count = 0;
        utils::seekAndGetData(inp::phits::tallyHeadingReg(), ifs, false);
        while(std::getline(ifs, buff)) {
            if(ifs.eof()) throw std::runtime_error("Unexpected EOF while reading phits mesh tally data.");
            auto tmpVec = utils::stringVectorTo<double>(utils::splitString(" ", buff, true));
            values.insert(values.end(), tmpVec.begin(), tmpVec.end());
            count += tmpVec.size();
            if(count >= numValuesInBlock) break;
        }
        for(size_t j = 0; j < values.size(); ++j) {
            if(axis == inp::phits::AXISTYPE::XY) {
                xindex = j%nx;
                yindex = ny - j/nx -1;
                zindex = i/ne;
            } else if(axis == inp::phits::AXISTYPE::YZ) {
                xindex = i/ne;
                yindex = ny -j/nz - 1;
                zindex = j%nz;
            } else if(axis == inp::phits::AXISTYPE::ZX) {
                xindex = nx - j/nz - 1;
                yindex = i/ne;
                zindex = j%nz;
            } else {
                throw std::runtime_error("Invalid axis string = "s + inp::phits::axisToStr(axis));
            }
//            mDebug() << "index xyz v ===" << getIndex(header, xindex, yindex, zindex) << xindex << yindex << zindex << values.at(j);
            dataSet.at(eindex).at(getIndex(header, xindex, yindex, zindex)) = values.at(j);
        }
        utils::seekAndGetData(inp::phits::tallyHeadingReg(), ifs, false); // passing extra "hc:"
    }


    for(size_t k = 0; k < dataSet.size(); ++k) {
        std::vector<double> errs(dataSet.at(k).size(), 0);
        tallyDataVec.emplace_back(std::make_shared<const fd::XyzMeshTallyData>(header, dataSet.at(k), errs));
    }
    return tallyDataVec;
}

size_t fd::XyzMeshTallyData::getIndex(const std::shared_ptr<const fd::MeshTallyHeader> &header, size_t xindex, size_t yindex, size_t zindex)
{
    return xindex*(header->grids[1].size()-1)*(header->grids[2].size()-1) + yindex*(header->grids[2].size()-1) + zindex;
}



fd::XyzMeshTallyData::XyzMeshTallyData(const std::shared_ptr<const MeshTallyHeader> &header, std::vector<double> &data, std::vector<double> &rErrs)
    :header_(header), data_(data), rerrs_(rErrs)
{
//	minValue_ = *std::min_element(data_.begin(), data_.end());
    // Do not consitder 0. 0 is not minimum but "Not counted" or "undefined";
    minValue_ = *std::min_element(data_.begin(), data_.end(), [](double d1, double d2){
        if(d1 < MIN_VALUE) {
            if(d2 < MIN_VALUE){
                return true;
            } else {
                return false;
            }
        } else {
            if(d2 < MIN_VALUE){
                return true;
            } else {
                return d1 < d2;
            }
        }
    });
    maxValue_ = *std::max_element(data_.begin(), data_.end());
}




//double fd::XyzMeshTallyData::getValue(double x, double y, double z, bool enableInterpolation, bool isLogInterpolation, bool useMinValue) const
double fd::XyzMeshTallyData::getValue(double x, double y, double z, bool enableInterpolation, bool isLogInterpolation) const
{
    assert(data_.size() == rerrs_.size());
    assert(data_.size() == (header_->grids[0].size()-1)*(header_->grids[1].size()-1)*(header_->grids[2].size()-1));
    assert(!data_.empty() && !header_->grids[0].empty() && !header_->grids[1].empty() && !header_->grids[2].empty());

	// グリッド領域外判定
	// グリッド上はグリッド外と判定する。とloser_bound結果とかの取扱が楽。
	// 但しグリッド境界と面が位置するとそこのデータがなくなるので少し見栄えは悪くなる。
//    if(useMinValue) {
//        if(x < header_->grids[0].front() || y < header_->grids[1].front() || z < header_->grids[2].front()) return this->getMin();
//        if(x > header_->grids[0].back() || y > header_->grids[1].back() || z > header_->grids[2].back()) return this->getMin();
//    } else {
//        if(x < header_->grids[0].front() || y < header_->grids[1].front() || z < header_->grids[2].front()) return std::numeric_limits<double>::quiet_NaN();
//        if(x > header_->grids[0].back() || y > header_->grids[1].back() || z > header_->grids[2].back()) return std::numeric_limits<double>::quiet_NaN();
//    }

    if(x < header_->grids[0].front() || y < header_->grids[1].front() || z < header_->grids[2].front()) return std::numeric_limits<double>::quiet_NaN();
    if(x > header_->grids[0].back() || y > header_->grids[1].back() || z > header_->grids[2].back()) return std::numeric_limits<double>::quiet_NaN();


    /*
	 *  二分探索でx,y,zインデックスを求める。
	 * が、多分thread_localに前回のindexをキャッシュしておいて、
	 * そこから線形探索したほうが多分速い
	 */

	// indexはdistanceから1引く(グリッド境界に一致しなければ)
    size_t xindex = std::distance(header_->grids[0].begin(), std::lower_bound(header_->grids[0].begin(), header_->grids[0].end(), x));
    size_t yindex = std::distance(header_->grids[1].begin(), std::lower_bound(header_->grids[1].begin(), header_->grids[1].end(), y));
    size_t zindex = std::distance(header_->grids[2].begin(), std::lower_bound(header_->grids[2].begin(), header_->grids[2].end(), z));
    if(header_->grids[0].front() != x) xindex -= 1;
    if(header_->grids[1].front() != y) yindex -= 1;
    if(header_->grids[2].front() != z) zindex -= 1;
    size_t index0 = getElementIndex(xindex, yindex, zindex);
    // 補間しないならここで終わり。   // 計数されていない場合も補間はしない。
    if(!enableInterpolation || std::abs(data_.at(index0)) < MIN_VALUE) return data_.at(index0);



    std::array<double, 3> currentElementCenter{
        0.5*(header_->grids[0].at(xindex) + header_->grids[0].at(xindex+1)),
        0.5*(header_->grids[1].at(yindex) + header_->grids[1].at(yindex+1)),
        0.5*(header_->grids[2].at(zindex) + header_->grids[2].at(zindex+1))
    };

    int dx = (x > currentElementCenter[0]) ? 1 : -1;
    int dy = (y > currentElementCenter[1]) ? 1 : -1;
    int dz = (z > currentElementCenter[2]) ? 1 : -1;
//    int dx = (x > gridCenter_[0].at(xindex)) ? 1 : -1;
//    int dy = (y > gridCenter_[1].at(yindex)) ? 1 : -1;
//    int dz = (z > gridCenter_[2].at(zindex)) ? 1 : -1;
    // 自分自身と隣接する８つのmesh要素の位置を表すindexセット
	std::array<std::array<size_t, 3>, 8> indices {
		std::array<size_t, 3>{xindex,    yindex,    zindex},
		std::array<size_t, 3>{xindex+dx, yindex,    zindex},
		std::array<size_t, 3>{xindex,    yindex+dy, zindex},
		std::array<size_t, 3>{xindex+dx, yindex+dy, zindex},
		std::array<size_t, 3>{xindex,    yindex,    zindex+dz},
		std::array<size_t, 3>{xindex+dx, yindex,    zindex+dz},
		std::array<size_t, 3>{xindex,    yindex+dy, zindex+dz},
		std::array<size_t, 3>{xindex+dx, yindex+dy, zindex+dz}
	};
	// もろメッシュ中心上ならそのままリターン
//    double dist0 = getDist(gridCenters_, indices[0], x, y, z);
    double dist0 = getDist(currentElementCenter[0], currentElementCenter[1], currentElementCenter[2], x, y, z);
	if(dist0 < NEAREST_DISTANCE) return data_.at(index0);

    bool hasXneighbor = !(xindex == 0 && dx < 0) && !(xindex == header_->grids[0].size()-2 && dx > 0);
    bool hasYneighbor = !(yindex == 0 && dy < 0) && !(yindex == header_->grids[1].size()-2 && dy > 0);
    bool hasZneighbor = !(zindex == 0 && dz < 0) && !(zindex == header_->grids[2].size()-2 && dz > 0);
//    bool hasXneighbor = !(xindex == 0 && dx < 0) && !(xindex == gridCenters_[0].size()-1 && dx > 0);
//    bool hasYneighbor = !(yindex == 0 && dy < 0) && !(yindex == gridCenters_[1].size()-1 && dy > 0);
//    bool hasZneighbor = !(zindex == 0 && dz < 0) && !(zindex == gridCenters_[2].size()-1 && dz > 0);
	std::bitset<3> hasNeighbor;
	const size_t X=0, Y=1, Z=2;
	hasNeighbor[X] = hasXneighbor;
	hasNeighbor[Y] = hasYneighbor;
	hasNeighbor[Z] = hasZneighbor;

	/*
	 * ここで
	 * 1．3方向何れにも隣接データない→ 所属グリッドのデータを返す。
	 * 2．1方向だけにデータがある →
	 * 3．2方向にデータがある
	 * 4．3方向にデータがある
	 * の4通りが考えられる。
	 */
	std::vector<std::pair<size_t, size_t>> counterIndices;
	std::array<double, 8> distProds{-1, -1, -1, -1, -1, -1, -1, -1}, values{0, 0, 0, 0, 0, 0, 0, 0};
	if(hasNeighbor.count() == 0) {
		// 隣接なしの孤立
		return data_.at(index0);
	} else if(hasNeighbor.count() == 1) {
		// 1次元
		counterIndices.resize(1);
		if(hasNeighbor[X]) {
			counterIndices.at(0) = std::make_pair(0, 1);
		} else if (hasNeighbor[Y]) {
			counterIndices.at(0) = std::make_pair(0, 2);
		} else {
			counterIndices.at(0) = std::make_pair(0, 4);
		}
	} else if(hasNeighbor.count() == 2) {
		// 2次元 xy xz yzの三通り
		counterIndices.resize(2);
		if(hasNeighbor[X] && hasNeighbor[Y]) {
			counterIndices.at(0) = std::make_pair(0, 3);
			counterIndices.at(1) = std::make_pair(1, 2);
		} else if(hasNeighbor[X] && hasNeighbor[Z]) {
			counterIndices.at(0) = std::make_pair(0, 5);
			counterIndices.at(1) = std::make_pair(1, 4);
		} else {
			counterIndices.at(0) = std::make_pair(0, 6);
			counterIndices.at(1) = std::make_pair(2, 4);
		}
	} else {
		// 3次元
		counterIndices.resize(4);
		counterIndices.at(0) = std::make_pair(0, 7);
		counterIndices.at(1) = std::make_pair(1, 6);
		counterIndices.at(2) = std::make_pair(2, 5);
		counterIndices.at(3) = std::make_pair(3, 4);
	}


    for(const auto &p: counterIndices) {
//        distProds[p.first] = getDistProd(gridCenters_, indices[p.second], x, y, z);
        const std::array<size_t, 3> &xyzIndex1 = indices[p.second];
        distProds[p.first]
            = getDistProd(
                0.5*(header_->grids[0].at(xyzIndex1[0]) + header_->grids[0].at(xyzIndex1[0]+1)),  // x position. center of the neighbor emelent
                0.5*(header_->grids[1].at(xyzIndex1[1]) + header_->grids[1].at(xyzIndex1[1]+1)),
                0.5*(header_->grids[2].at(xyzIndex1[2]) + header_->grids[2].at(xyzIndex1[2]+1)),
                x, y, z);
        values[p.first] = data_.at(getElementIndex(indices[p.first]));
        const std::array<size_t, 3> &xyzIndex2 = indices[p.first];
        distProds[p.second]
            = getDistProd(
                0.5*(header_->grids[0].at(xyzIndex2[0]) + header_->grids[0].at(xyzIndex2[0]+1)),
                0.5*(header_->grids[1].at(xyzIndex2[1]) + header_->grids[1].at(xyzIndex2[1]+1)),
                0.5*(header_->grids[2].at(xyzIndex2[2]) + header_->grids[2].at(xyzIndex2[2]+1)),
                x, y, z);
		values[p.second] = data_.at(getElementIndex(indices[p.second]));
        if(isLogInterpolation) {
            // if tallied value is zero, ignore it. Do not forget remove its weight.
            if(std::abs(values[p.first]) < MIN_VALUE) {
                values[p.first] = 0;
                distProds[p.first] = 0;
            } else {
                values[p.first] = std::log(values[p.first]);
            }

            if(std::abs(values[p.second]) < MIN_VALUE) {
                values[p.second] = 0;
                distProds[p.second] = 0;
            } else {
                values[p.second] = std::log(values[p.second]);
            }
        }
	}
	double retval = 0, wtot = 0;
	for(size_t i = 0; i < distProds.size(); ++i) {
		if(distProds[i] >= 0) {
			retval += distProds[i]*values[i];
			wtot += distProds[i];
		}
	}
//    mDebug() << "retval, expretval ===" << retval/wtot << std::exp(retval/wtot);
    return isLogInterpolation ? std::exp(retval/wtot) : retval/wtot;
}

void fd::XyzMeshTallyData::clear()
{
    header_.reset();
    data_.clear();
    rerrs_.clear();
}

std::string fd::XyzMeshTallyData::info() const
{
    if(!valid()) return "";
	static const std::vector<std::string> xyz{"x", "y", "z"};
    std::stringstream ss;
	for(size_t i = 0; i < 3; ++i) {
        ss << xyz[i] << " = " << header_->grids[i].front() << "/" << header_->grids[i].back() << ", n = " << header_->grids[i].size();
		if(i != 2) ss << std::endl;
	}
    return ss.str();
}

bool fd::XyzMeshTallyData::valid() const
{
    return !(header_->grids[0].empty() || header_->grids[1].empty() || header_->grids[2].empty() || data_.empty() || rerrs_.empty());
}

size_t fd::XyzMeshTallyData::getElementIndex(size_t xindex, size_t yindex, size_t zindex) const
{
    return getIndex(header_, xindex, yindex, zindex);

}

size_t fd::XyzMeshTallyData::getElementIndex(const std::array<size_t, 3> &indices) const
{
    return getElementIndex(indices[0], indices[1], indices[2]);
}


