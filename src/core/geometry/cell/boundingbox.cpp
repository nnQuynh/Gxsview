/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "boundingbox.hpp"

#include <algorithm>
#include <chrono>
#include <thread>
#include <unordered_set>
#include "core/geometry/surface/surface.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/utils/message.hpp"
#include "core/utils/numeric_utils.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/system_memutils.hpp"
#include "core/utils/time_utils.hpp"

// TODO Planeは依存ファイルが多いのでBBクラス自体は依存したくない。依存する部分は外に出すべし。


//const double geom::BoundingBox::MAX_EXTENT  = geom::Surface::MAX_LENTGH;  // なぜか０
//const double geom::BoundingBox::MAX_EXTENT  = 1E+35;

geom::BoundingBox geom::BoundingBox::universalBox()
{
	return BoundingBox(-MAX_EXTENT, MAX_EXTENT,-MAX_EXTENT, MAX_EXTENT,-MAX_EXTENT, MAX_EXTENT);
}

geom::BoundingBox geom::BoundingBox::emptyBox()
{
	return BoundingBox(0, 0, 0, 0, 0, 0);
}

// xmin, xmax, ymin, ymax, zmin, zmaxを返す。
std::array<double, 6> geom::BoundingBox::range() const
{
	return std::array<double, 6>{{xmin_, xmax_, ymin_, ymax_, zmin_, zmax_}};
}

std::string geom::BoundingBox::info() const
{
	std::stringstream ss;
	ss << "BoundingBox {" << toInputString() << "}";
	return ss.str();
}

std::string geom::BoundingBox::toInputString() const
{
	std::stringstream ss;
	auto r = range();
	ss << "{";
	for(size_t i = 0; i < r.size(); ++i) {
		ss << r.at(i);
		if(i != r.size()-1) ss << ", ";
	}
	ss << "}";
    return ss.str();
}

geom::Plane geom::BoundingBox::planeAt(size_t i) const
{
    assert(i <= 6);
    using Vec=math::Vector<3>;
    static const std::array<Vec, 6> normals {
        Vec{1, 0, 0}, Vec{-1, 0, 0},
        Vec{0, 1, 0}, Vec{0, -1, 0},
        Vec{0, 0, 1}, Vec{0, 0, -1}
    };

    switch(i) {
    case 0:
        return geom::Plane("", normals.at(0), this->xmin_, false);
    case 1:  // x+側のnormalはx-側から反転するので第2引数はマイナス倍
        return geom::Plane("", normals.at(1), -this->xmax_, false);
    case 2:
        return geom::Plane("", normals.at(2), this->ymin_, false);
    case 3:
        return geom::Plane("", normals.at(3), -this->ymax_, false);
    case 4:
        return geom::Plane("", normals.at(4), this->zmin_, false);
    case 5:
        return geom::Plane("", normals.at(5), -this->zmax_, false);
    default:
        throw std::out_of_range(std::string("planeAt i=") + std::to_string(i) );
    }
}


void expandRange(double &v1, double &v2, double factor, double refval)
{
    assert(v1 <= v2);
    // v1 == v2なら大きさゼロなので拡大しない
    if(std::abs(v1-v2) < math::EPS) return;

    if(v1 > -refval && v2 < +refval) {
        // +-両方有限の場合
        double center = 0.5*(v1 + v2);
        v1 = center - (center - v1)*factor;
        v2 = center + (v2 - center)*factor;
    } else if(v1 < -refval) {
        // -側が無限の場合＋側は原点を基準として拡大する
        v2 = (v2 > 0) ? v2*factor : v2/factor;
    } else {
        // +側が無限の場合、マイナス側を原典基準で拡張する
        v1 = (v1 > 0) ? v1/factor : v1*factor;
    }
}
void geom::BoundingBox::expandX(double factor) {expandRange(xmin_, xmax_, factor, 0.1*MAX_EXTENT);}
void geom::BoundingBox::expandY(double factor) {expandRange(ymin_, ymax_, factor, 0.1*MAX_EXTENT);}
void geom::BoundingBox::expandZ(double factor) {expandRange(zmin_, zmax_, factor, 0.1*MAX_EXTENT);}
void geom::BoundingBox::expand(double factor)
{
    // 方向別に拡大する。
    expandX(factor);
    expandY(factor);
    expandZ(factor);
}

bool geom::BoundingBox::empty() const
{
	return xmax_-xmin_ < math::EPS || ymax_-ymin_ < math::EPS || zmax_-zmin_ < math::EPS;
}

bool geom::BoundingBox::isUniversal(bool compareStrinct) const
{
//    mDebug() << "MAX===" << MAX_EXTENT <<  geom::Surface::MAX_LENTGH;
	if(!compareStrinct) {
        return (xmin_ <= -MAX_EXTENT*1e-2) || (xmax_ >= MAX_EXTENT*1e-2 ) ||
                (ymin_ <= -MAX_EXTENT*1e-2) || (ymax_ >= MAX_EXTENT*1e-2) ||
                (zmin_ <= -MAX_EXTENT*1e-2) || (zmax_ >= MAX_EXTENT*1e-2);
	} else {
        return (xmin_ <= -MAX_EXTENT*1e-2) && (xmax_ >= MAX_EXTENT*1e-2 ) &&
                (ymin_ <= -MAX_EXTENT*1e-2) && (ymax_ >= MAX_EXTENT*1e-2) &&
                (zmin_ <= -MAX_EXTENT*1e-2) && (zmax_ >= MAX_EXTENT*1e-2);
	}
}

bool geom::BoundingBox::contains(const geom::BoundingBox &bb)
{
	return bb.xmin_ > xmin_ && bb.xmax_ < xmax_
			&& bb.ymin_ > ymin_ && bb.ymax_ < ymax_
			&& bb.zmin_ > zmin_ && bb.zmax_ < zmax_;
}


// 直線とBBが交差するか判定する。
bool geom::BoundingBox::hasIntersection(const math::Point &pt, const math::Vector<3> &dir) const
{
	(void) pt;
	(void) dir;
	// TODO BBと直線の交差判定を実装する。そうしたらDimDeclaratorの自動推定にBBが使える
	return true;
}

void geom::BoundingBox::transform(const math::Matrix<4> &matrix)
{
	using Pt = math::Point;
    // universal Box is invariant.
    if(isUniversal(true)) return;
    // To transform BB, transforming conrner points.
	std::vector<Pt> points {
		Pt{xmin_, ymin_, zmin_},
		Pt{xmin_, ymin_, zmax_},
		Pt{xmin_, ymax_, zmin_},
		Pt{xmin_, ymax_, zmax_},
		Pt{xmax_, ymin_, zmin_},
		Pt{xmax_, ymin_, zmax_},
		Pt{xmax_, ymax_, zmin_},
		Pt{xmax_, ymax_, zmax_},
	};
	for(auto &pt: points) {
		math::affineTransform(&pt, matrix);
	}
	*this = std::move(geom::BoundingBox::fromPoints(points));
}

void geom::BoundingBox::translation(const math::Vector<3> &transVec)
{
	xmin_ += transVec.x();
	xmax_ += transVec.x();
	ymin_ += transVec.y();
	ymax_ += transVec.y();
	zmin_ += transVec.z();
	zmax_ += transVec.z();
}

std::vector<std::vector<geom::Plane>> geom::BoundingBox::boundingSurfaces(bool isInward) const
{
	using Vec = math::Vector<3>;
    if(isInward) {
        std::vector<geom::Plane> planes;
        planes.emplace_back("", Vec{ 1,  0,  0},  xmin_);
        planes.emplace_back("", Vec{-1,  0,  0}, -xmax_);
        planes.emplace_back("", Vec{ 0,  1,  0},  ymin_);
        planes.emplace_back("", Vec{ 0, -1,  0}, -ymax_);
        planes.emplace_back("", Vec{ 0,  0,  1},  zmin_);
        planes.emplace_back("", Vec{ 0,  0, -1}, -zmax_);
        return std::vector<std::vector<Plane>>{std::move(planes)};
    } else {
        return std::vector<std::vector<Plane>> {
            std::vector<Plane>{Plane("", Vec{-1,  0,  0}, -xmin_)},
            std::vector<Plane>{Plane("", Vec{ 1,  0,  0},  xmax_)},
            std::vector<Plane>{Plane("", Vec{ 0, -1,  0}, -ymin_)},
            std::vector<Plane>{Plane("", Vec{ 0,  1,  0},  ymax_)},
            std::vector<Plane>{Plane("", Vec{ 0,  0, -1}, -zmin_)},
            std::vector<Plane>{Plane("", Vec{ 0,  0,  1},  zmax_)}
        };
    }

}

geom::BoundingBox geom::BoundingBox::fromString(const std::string &str)
{
	std::vector<std::string> argVec = utils::splitString(",", utils::dequote(std::make_pair('{', '}'), str, true), true);
	auto params = utils::stringVectorTo<double>(argVec);
	if(params.size() != 6) 	throw std::invalid_argument("BoundingBox::fromSTring requires 6 parameters");

	return BoundingBox(params[0], params[1], params[2], params[3], params[4], params[5]);
}



geom::BoundingBox::BoundingBox(double x1, double x2, double y1, double y2, double z1, double z2)
	:xmin_(x1), xmax_(x2), ymin_(y1), ymax_(y2), zmin_(z1), zmax_(z2)
{
	if(xmin_ > xmax_ || ymin_ > ymax_ || zmin_ > zmax_) {
//		std::stringstream ss;
//		ss << "box min is larger than max." << this->info();
//		throw std::invalid_argument(ss.str());
        *this = BoundingBox::emptyBox();
	}
}

namespace {
using Pt = math::Point;
auto xpCompare = [](const Pt *pt1, const Pt *pt2){ return pt1->x() < pt2->x();};
auto ypCompare = [](const Pt *pt1, const Pt *pt2){ return pt1->y() < pt2->y();};
auto zpCompare = [](const Pt *pt1, const Pt *pt2){ return pt1->z() < pt2->z();};
auto xCompare = [](const Pt &pt1, const Pt &pt2){ return pt1.x() < pt2.x();};
auto yCompare = [](const Pt &pt1, const Pt &pt2){ return pt1.y() < pt2.y();};
auto zCompare = [](const Pt &pt1, const Pt &pt2){ return pt1.z() < pt2.z();};
}

// pointer版
geom::BoundingBox geom::BoundingBox::fromPoints(std::initializer_list<const math::Point *> lst)
{
	using cPt = const math::Point;
	std::vector<const math::Point*> points(lst.begin(), lst.end());
	std::sort(points.begin(), points.end(), [](cPt *p1, cPt *p2){return p1->x() < p2->x();});
	points.erase(std::unique(points.begin(), points.end(), [](cPt *p1, cPt *p2){return math::isSamePoint(*p1, *p2);}), points.end());
	if(points.size() < 4) return BoundingBox::universalBox();

    double xmin = MAX_EXTENT, xmax = -MAX_EXTENT, ymin = MAX_EXTENT, ymax = -MAX_EXTENT, zmin = MAX_EXTENT, zmax = -MAX_EXTENT;
    for(const auto& pt: points) {
        if(pt->x() > xmax) xmax = pt->x();
        if(pt->x() < xmin) xmin = pt->x();
        if(pt->y() > ymax) ymax = pt->y();
        if(pt->y() < ymin) ymin = pt->y();
        if(pt->z() > zmax) zmax = pt->z();
        if(pt->z() < zmin) zmin = pt->z();
    }
	return BoundingBox(xmin, xmax, ymin, ymax, zmin, zmax);
}


geom::BoundingBox geom::BoundingBox::fromPoints(const std::vector<math::Point> &points)
{
//	//重複点は除く
//	std::sort(points.begin(), points.end(), [](cPt &p1, cPt &p2){return p1.x() < p2.x();});
//	points.erase(std::unique(points.begin(), points.end(), [](cPt &p1, cPt &p2){return math::isSamePoint(p1, p2);}), points.end());

	if(points.empty()) return emptyBox(); 	// 点がないならemptyを返す。

    // FIXME 点が足りない場合はuniversalではなく1次元、あるいは2次元的boxを作るのが正しい場合もある。
    //       fromPlanesでBBを作る時にbounding planeに無限遠平面を加えていれば潰れboxの作成に変更して問題ないはず
    //       さらに問題なのはfromPoints(std::initializer_list<const math::Point *> lst)はまた異なる実装になっているということ
    // つまり boundingPlane±xyz無限遠平面を加えるように他所を変更してから、pointの存在範囲を包含するbbを作成するように変更する


    // このpointsはBoundingBox内部の点ではなく、boungingbox境界の点なので、１点からは生成できない
	if(points.size() == 1) return universalBox();  // 1点ならuniversal
	// 点数4以下は閉じたboxを作れないのでuniversalを返す。
	// が、異なる2点を選べなかった場合に包含されるのでsizeを直接調べる必要はない。

	/*
	 * pointsから面を作成し、残りの点が全て面上にあるかをチェックする。
	 * 問題は
	 * ・そもそも異なる3点が取れない。
	 * ・面を作る時に使う3点が同一線上にあると例外発生。
	 */

	// 最初に異なる2点を選ぶ。
	const math::Point *point1 = &points.front();
	const math::Point *point2 = nullptr;
	for(size_t i = 1; i < points.size(); ++i) {
		if(!math::isSamePoint(*point1, points.at(i))) {
			point2 = &points.at(i);
			break;
		}
	}
	// 異なる2点が得られなかったので諦めてuniversalを返す。
	if(point2 == nullptr) return BoundingBox::universalBox();


	// 次に2点と同じ直線上にない3点目を選ぶ
	math::Vector<3> vec12 = *point1 - *point2;
	const math::Point *point3 = nullptr;
	for(size_t i = 1; i < points.size(); ++i) {
		if(!math::isDependent(vec12, *point1 - points.at(i))) {
            point3 = &points.at(i);
			break;
		}
	}
    std::pair<double, double> xmm(BoundingBox::MAX_EXTENT, -BoundingBox::MAX_EXTENT);
    std::pair<double, double> ymm(BoundingBox::MAX_EXTENT, -BoundingBox::MAX_EXTENT);
    std::pair<double, double> zmm(BoundingBox::MAX_EXTENT, -BoundingBox::MAX_EXTENT);
    for(const auto &pt: points) {
        xmm.first = std::min(xmm.first, pt.x());
        xmm.second = std::max(xmm.second, pt.x());
        ymm.first = std::min(ymm.first, pt.y());
        ymm.second = std::max(ymm.second, pt.y());
        zmm.first = std::min(zmm.first, pt.z());
        zmm.second = std::max(zmm.second, pt.z());
    }

	// 同一線上にない3点目が得られなかった場合
	if(point3 == nullptr) {
		// 閉じられないが1次元だけは束縛できる可能性がある。
		std::array<double, 6> arr{xmm.first, xmm.second, ymm.first, ymm.second, zmm.first, zmm.second};
		if(math::isDependent(vec12, math::Vector<3>{1, 0, 0})) {
			arr[2] = -BoundingBox::MAX_EXTENT;
			arr[3] =  BoundingBox::MAX_EXTENT;
			arr[4] = -BoundingBox::MAX_EXTENT;
			arr[5] =  BoundingBox::MAX_EXTENT;
		} else if(math::isDependent(vec12, math::Vector<3>{0, 1, 0})) {
			arr[0] = -BoundingBox::MAX_EXTENT;
			arr[1] =  BoundingBox::MAX_EXTENT;
			arr[4] = -BoundingBox::MAX_EXTENT;
			arr[5] =  BoundingBox::MAX_EXTENT;
		} else if(math::isDependent(vec12, math::Vector<3>{0, 0, 1})) {
			arr[0] = -BoundingBox::MAX_EXTENT;
			arr[1] =  BoundingBox::MAX_EXTENT;
			arr[2] = -BoundingBox::MAX_EXTENT;
			arr[3] =  BoundingBox::MAX_EXTENT;
		} else {
			// 軸平行でなければuniversal
			return BoundingBox::universalBox();
		}
		return BoundingBox(arr);
	}

	// 一直線上にない3点が取れたので平面を作成する。
	Plane plane("", *point1, *point2, *point3, Plane::NormalType::MCNP);

	bool isAllOnThePlane = true;
	for(size_t i = 3; i < points.size(); ++i) {
		if(std::abs(plane.distanceToPoint(points.at(i))) > math::EPS) isAllOnThePlane = false;
	}
	if(isAllOnThePlane) {
		// 全点が同一平面上にあってもその面が軸平行なら面の法線方向に無限大の大きさを持つBBが作成できる。
		auto normal = plane.normal();
		std::array<double, 6> arr{xmm.first, xmm.second, ymm.first, ymm.second, zmm.first, zmm.second};

		if(math::isDependent(normal, math::Vector<3>{1, 0, 0})) {
			arr[0] = -BoundingBox::MAX_EXTENT;
			arr[1] =  BoundingBox::MAX_EXTENT;
		} else if(math::isDependent(normal, math::Vector<3>{0, 1, 0})) {
			arr[2] = -BoundingBox::MAX_EXTENT;
			arr[3] =  BoundingBox::MAX_EXTENT;
		} else 	if(math::isDependent(normal, math::Vector<3>{0, 0, 1})) {
			arr[4] = -BoundingBox::MAX_EXTENT;
			arr[5] =  BoundingBox::MAX_EXTENT;
		} else {
			//mWarning() << "all the points are on the same plane. pts ===" << points;
			return BoundingBox::universalBox();
		}
		return BoundingBox(arr);
	}
	return BoundingBox(xmm.first, xmm.second, ymm.first, ymm.second, zmm.first, zmm.second);
}



struct InfiniteLine{
    InfiniteLine(const math::Vector<3> &dir, const math::Point &pt)
        :dir_(dir), pt_(pt)
    {
        if(dir_.isZero()) throw std::invalid_argument("Line vector should not zero vector.");
        dir_.normalize();
    }
    math::Vector<3> dir_;
    math::Point pt_;
};




/*
 * BB定義平面vectorから(BBの内側or境界上にある)有効な点のvectorを返す。
 */
std::vector<math::Point> getValidPoints(std::vector<std::shared_ptr<const geom::Plane>> planes, const std::atomic_bool *timeoutFlag)
{
//mDebug() << "\nCalculating corner points from planes. num planes ===" << planes.size();
//for(auto &pl: planes) {
//    mDebug() << "    " << pl->toString();
//}
    using Pt = math::Point;
    using BB = geom::BoundingBox;
    if(timeoutFlag && timeoutFlag->load()) throw std::runtime_error("BoundingBox::fromPlanes timeout.");
    if(planes.size() <= 2) return std::vector<math::Point>();     //2面以下の場合は交点なし

//    // セルが閉じていない場合のBB計算が正しくなるように,vector<Plane>に無限遠近くの立方体6平面を追加する。
//    // ただしこれは微小な数値誤差normal=1e-12,1,0などが加わっている時にまともな結果を返さない。
//    static const std::vector<std::shared_ptr<const geom::Plane>> infPlanes {
//        std::make_shared<const geom::Plane>("", math::Vector<3>{-1,  0,  0}, -geom::BoundingBox::MAX_EXTENT),
//        std::make_shared<const geom::Plane>("", math::Vector<3>{ 1,  0,  0}, -geom::BoundingBox::MAX_EXTENT),
//        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0, -1,  0}, -geom::BoundingBox::MAX_EXTENT),
//        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0,  1,  0}, -geom::BoundingBox::MAX_EXTENT),
//        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0,  0, -1}, -geom::BoundingBox::MAX_EXTENT),
//        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0,  0,  1}, -geom::BoundingBox::MAX_EXTENT),
//    };
//    std::copy(infPlanes.cbegin(), infPlanes.cend(), std::back_inserter(planes));




    // 交点を求める。どの平面によって生成されたかも記憶しておく。
    // (面上の点は誤差で表裏判定が不安定になるから判定を避けるために使う)
    using PlaneSet = std::unordered_set<std::shared_ptr<const geom::Plane>>;
    std::vector<std::pair<math::Point, PlaneSet>> pointsInfo;


//    utils::SimpleTimer timer;
//    timer.start();

//    for(const auto &pl: planes) mDebug() << "plane===" << pl->toString();
    // 3平面の交点の式を使う
    for(size_t i = 0; i < planes.size()-2; ++i) {
        for(size_t j = i+1; j < planes.size()-1; ++j) {
            const math::Vector<3> &n1 = planes.at(i)->normal();
            const math::Vector<3> &n2 = planes.at(j)->normal();
            math::Vector<3> n1xn2 = math::crossProd(n1, n2);
            if(n1xn2.isZero()) continue;  // 平面１，２が平行なら交点なし
            for(size_t k = j+1; k < planes.size(); ++k) {
                const math::Vector<3> &n3 = planes.at(k)->normal();
                double denom = math::dotProd(n1xn2, n3);
                if(std::abs(denom) < math::Vector<3>::EPS) continue;  // 面1,2の交線とn3が平行なら交点なし
                // n1,n2,n3は1に規格化されているのでdenomは１になるはず。
                math::Point pt
                        = (planes.at(i)->distance()*math::crossProd(n2, n3)
                        + planes.at(j)->distance()*math::crossProd(n3, n1)
                        + planes.at(k)->distance()*n1xn2)/denom;
//                mDebug() << "\nn1n2n3===" << n1 << n2 << n3;
//                mDebug() << "d1d2d3===" << planes.at(i)->distance() << planes.at(j)->distance() << planes.at(k)->distance();
//                mDebug() << "point===" << pt.toString();

                if(pt.isValid()) {
                    pointsInfo.emplace_back(std::make_pair(std::move(pt), PlaneSet{planes.at(i), planes.at(j), planes.at(k)}));
                }
            }
            if(timeoutFlag && timeoutFlag->load()) throw std::runtime_error("BoundingBox::fromPlanes timeout.");
        }
    }

//     // 一旦２平面から１直線を求めて、１直線と１平面から１点を求める。 ←　無限遠で交差したりしなかったりするバグがある fixed/bug0066参照
//    for(size_t i = 0; i < planes.size()-2; ++i) {
//        for(size_t j = i+1; j < planes.size()-1; ++j) {
//            auto line = geom::Plane::intersection(planes.at(i), planes.at(j));
//            if(!line.isValid()) continue;
//            for(size_t k = j+1; k < planes.size(); ++k) {
//                if(k == i || k== j) continue;
//                auto pt = geom::Plane::intersection(planes.at(k), line);
//                if(pt.isValid()) {
//                    pointsInfo.emplace_back(std::make_pair(std::move(pt), PlaneSet{planes.at(i), planes.at(j), planes.at(k)}));
//                }
//            }
//            if(timeoutFlag && timeoutFlag->load()) throw std::runtime_error("BoundingBox::fromPlanes timeout.");
//        }
//    }


//    // 3平面から1点を求めるやりかた　←　(非効率なので廃止)他の方式の５倍位遅い
//    for(size_t i = 0; i < planes.size()-2; ++i) {
//        for(size_t j = i+1; j < planes.size()-1; ++j) {
//            for(size_t k = j +1; k < planes.size(); ++k) {
//                std::shared_ptr<const geom::Plane> pl1 = planes.at(i);
//                auto pl2 = planes.at(j);
//                auto pl3 = planes.at(k);
//                math::Point pt = geom::Plane::intersection(pl1, pl2, pl3);
//                if(pt.isValid()) {
//                    pointsInfo.emplace_back(std::make_pair(std::move(pt), PlaneSet{pl1, pl2, pl3}));
//                }
//            }
//            if(timeoutFlag && timeoutFlag->load()) throw std::runtime_error("BoundingBox::fromPlanes timeout.");
//        }
//    }


//    timer.stop();
//    mDebug() << "Calculating intersection of 3 planes =====" << timer.musec() << "micro-sec";


//    // DEBUG用にsort
//    std::sort(pointsInfo.begin(), pointsInfo.end(), [](const std::pair<math::Point, PlaneSet> &pinfo1, const std::pair<math::Point, PlaneSet> &pinfo2) {
//        auto pt1 = pinfo1.first, pt2 = pinfo2.first;
//        if(!utils::isSameDouble(pt1.x(), pt2.x())) return pt1.x() < pt2.x();
//        if(!utils::isSameDouble(pt1.y(), pt2.y())) return pt1.y() < pt2.y();
//        return pt1.z() < pt2.z();
//    });

//mDebug() << "ALL 交点points=";
//for(auto info: pointsInfo) {
//    mDebug() << "pt=" << std::get<0>(info).toString();
//}




    // BBは論理積で繋がれた面セットのすべての面の表側に入らなければならない。
    // 故に面の裏にある点はBB外であるため、BB構築前に除去する。
    for(const auto &plane: planes) {
        // pointsInfoはvector<pair<Point, set<Plane*>>なので
        // 要素のfirstが点で、secondが点を計算するのに使われた面
        for(auto it = pointsInfo.begin(); it != pointsInfo.end();) {
            const PlaneSet & plSet = std::get<1>(*it);
            if(plSet.find(plane) == plSet.end() && !plane->isForward(std::get<0>(*it) + 10*math::Point::delta()*plane->normal())) {
//                mDebug() << "point =" << std::get<0>(*it) <<" is  outside of plane=" << plane->toString();
                it = pointsInfo.erase(it);
            } else {
                ++it;
            }
        }
    }
    std::vector<math::Point> points;
    for(const auto& info: pointsInfo) points.emplace_back(std::get<0>(info));


    // sort, uniqueで重複点は削除
    std::sort(points.begin(), points.end(), [](const math::Point &pt1, const math::Point &pt2) {
        if(!utils::isSameDouble(pt1.x(), pt2.x())) return pt1.x() < pt2.x();
        if(!utils::isSameDouble(pt1.y(), pt2.y())) return pt1.y() < pt2.y();
        return pt1.z() < pt2.z();
    });
    auto itr = std::unique(points.begin(), points.end(), [](const Pt &pt1, const Pt &pt2){return math::isSamePoint(pt1, pt2);});
    points.erase(itr, points.end());

//mDebug() << "残存points: 点数===" << points.size();
//for(auto pt: points) {
//    mDebug() << "pt====" << pt.toString();
//}
//assert(!"Debug end");


    // セルが閉じていない場合のBB計算が正しくなるように,vector<Plane>に無限遠近くの立方体6平面を追加したい
    // が、本当に無限遠近くにおいてしまうと面の法線ベクトルの数値誤差(1e-15)などでうまくいかなくなるので
    // 置く距離を既存の交点から求めて設置し、planeVectorsとの交点を追加する。
    // 位置は 既存の点及び面の原点からの近接点の存在する範囲、、あたりから推定する。
    std::array<double,6> range{+BB::MAX_EXTENT, -BB::MAX_EXTENT, +BB::MAX_EXTENT, -BB::MAX_EXTENT, +BB::MAX_EXTENT, -BB::MAX_EXTENT};
    std::vector<Pt> refPoints = points;
    for(const auto& pl: planes) {
//        mDebug() << "平面最近接点==" << refPoints.emplace_back(pl->distance()*pl->normal());
        refPoints.emplace_back(pl->distance()*pl->normal());
    }
    for(const auto &pt: refPoints) {
//        mDebug() << "refpt==="<<pt.toString();
        if(pt.x() < range[0]) range[0] = pt.x();
        if(pt.x() > range[1]) range[1] = pt.x();
        if(pt.y() < range[2]) range[2] = pt.y();
        if(pt.y() > range[3]) range[3] = pt.y();
        if(pt.z() < range[4]) range[4] = pt.z();
        if(pt.z() > range[5]) range[5] = pt.z();
    }
//    mDebug() << "Bounding infint range before extension===" << range;
    // 裕度を適用
    double factor = 100;
    std::array<double, 6> refRange{
        range[0] + factor*(range[0] - range[1]), range[1] + factor*(range[1] - range[0]),
        range[2] + factor*(range[2] - range[3]), range[3] + factor*(range[3] - range[2]),
        range[4] + factor*(range[4] - range[5]), range[5] + factor*(range[5] - range[4]),
    };
  /*
     * ここでrange[0]とrange[1]のようにrangeの幅がゼロになる場合がある。
     * 例えばPlane{normal{1,-1,0},0}とPlane{normal{1,11,0},0}が交差する場合、
     * 交点は0しか無く、plane最近点も{0,0,0}しか無くx方向、y方向のrangeは０にしかならない。
     * この場合はなにか適当な非ゼロの値さえ入っていれば用に足りる。例えば100とか。
     */
    if(refRange[1] - refRange[0] <= 0) {
        refRange[0] = -1.0*factor;
        refRange[1] = factor;
    }
    if(refRange[3] - refRange[2] <= 0) {
        refRange[2] = -1.0*factor;
        refRange[3] = factor;
    }
    if(refRange[5] - refRange[4] <= 0) {
        refRange[4] = -1.0*factor;
        refRange[5] = factor;
    }

//    mDebug() << "Bounding infint range ===" << refRange;
    const std::vector<std::shared_ptr<const geom::Plane>> infPlanes {
        std::make_shared<const geom::Plane>("", math::Vector<3>{-1,  0,  0}, -refRange[1]),
        std::make_shared<const geom::Plane>("", math::Vector<3>{ 1,  0,  0},  refRange[0]),
        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0, -1,  0}, -refRange[3]),
        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0,  1,  0},  refRange[2]),
        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0,  0, -1}, -refRange[5]),
        std::make_shared<const geom::Plane>("", math::Vector<3>{ 0,  0,  1},  refRange[4]),
    };

    // 無限平面とのplanesの交点を求める。
     std::vector<std::pair<math::Point, PlaneSet>> infPointsInfo;
    for(size_t i = 0; i < planes.size()-1; ++i) {
        for(size_t j = i+1; j < planes.size(); ++j) {
            std::shared_ptr<const geom::Plane> pl1 = planes.at(i);
            std::shared_ptr<const geom::Plane> pl2 = planes.at(j);
            for(const auto &infPl: infPlanes) {
                math::Point pt = geom::Plane::intersection(pl1, pl2, infPl);
                if(pt.isValid()) {
                    infPointsInfo.emplace_back(std::make_pair(pt, PlaneSet{pl1, pl2, infPl}));
                }
            }
        }
    }
    // 論理式への適合をチェックして棄却
    for(const auto &plane: planes) {
        for(auto it = infPointsInfo.begin(); it != infPointsInfo.end();) {
            const PlaneSet & plSet = it->second;
            if(plSet.find(plane) == plSet.end() && !plane->isForward(it->first + 10*math::Point::delta()*plane->normal())) {
//                mDebug() << "point =" << std::get<0>(*it) <<" is  outside of external bound plane=" << plane->toString();
                it = infPointsInfo.erase(it);
            } else {
                ++it;
            }
        }
    }

//mDebug() << "残存境界点: 点数===" << infPointsInfo.size();
//for(auto it = infPointsInfo.begin(); it != infPointsInfo.end(); ++it) {
//    mDebug() << "bound pt=====" << it->first;
//}

    for(auto it = infPointsInfo.begin(); it != infPointsInfo.end(); ++it) {
        // 追加時に無限に戻す
        Pt infPt = it->first;
        std::array<double, 3> pos{infPt.x(), infPt.y(), infPt.z()};
        if(std::abs(infPt.x() - refRange[0]) < math::Point::delta()) pos[0] = -BB::MAX_EXTENT;
        if(std::abs(infPt.x() - refRange[1]) < math::Point::delta()) pos[0] =  BB::MAX_EXTENT;
        if(std::abs(infPt.y() - refRange[2]) < math::Point::delta()) pos[1] = -BB::MAX_EXTENT;
        if(std::abs(infPt.y() - refRange[3]) < math::Point::delta()) pos[1] =  BB::MAX_EXTENT;
        if(std::abs(infPt.z() - refRange[4]) < math::Point::delta()) pos[2] = -BB::MAX_EXTENT;
        if(std::abs(infPt.z() - refRange[5]) < math::Point::delta()) pos[2] =  BB::MAX_EXTENT;
        points.emplace_back(Pt(pos));
    }

    return points;
}















geom::BoundingBox geom::BoundingBox::fromPlanes(std::atomic_bool *timeoutFlag, const std::vector<std::vector<std::shared_ptr<const Plane>>> &planeVectorVector)
{
//	 3平面から1点ずつ求め、面の表側に入っていない点は削除し、4点以上でこれらの点を含むBBを作成する
//    mDebug() << "\n#### ENTER  BB::fromPlanes. planeVecs Size ===" << planeVectorVector.size();
    if(planeVectorVector.empty()) return BoundingBox::universalBox();  // boundingBoxなしなら当然無限大

    std::vector<std::vector<std::shared_ptr<const Plane>>> planeVectors = planeVectorVector;

//for(size_t i = 0; i < planeVectors.size(); ++i) {
//    mDebug() << "i=========" << i;
//    for(const auto& pl: planeVectors.at(i))  mDebug() << "pl===" << pl->toString();
//}

    std::vector<math::Point> validPoints;
    for(const auto &planes: planeVectors) {
        //4面未満はbox作成不可なのでユニバーサルBoxを適当にカットして半無限BOXを返す
        if(planes.size() < 4) {
            auto tmpBB2 = BoundingBox::universalBox();
            // AABBなので軸平行面以外ではカットしない。
            for(auto &plane: planes) tmpBB2 = BoundingBox::AND(tmpBB2, plane->generateBoundingBox());
//            bb = BoundingBox::OR(bb, tmpBB2);
            auto bbPoints = tmpBB2.vertices();
            validPoints.insert(validPoints.end(), bbPoints.begin(), bbPoints.end());
            continue;
        }

        std::vector<math::Point> points = getValidPoints(planes, timeoutFlag);
//        mDebug() << "\nNumber of valid points: ===" << points.size();
//        for(const auto pt: points) mDebug() << "valid new point===" << pt.toString();

//        BoundingBox tmpBB = BoundingBox::fromPoints(points);
//        mDebug() << "tmpBB===" << tmpBB.toInputString();
        // planesのBB同士とORをとるとUniversalになるので
        // このループ内でuniversalBoxが発生したらuniversalBox確定なのでreturnする。
//        if(tmpBB.isUniversal(true)) return BoundingBox::universalBox();
//		if(!tmpBB.empty()) bb = BoundingBox::OR(bb, tmpBB);
//        mDebug() << "bb is updated to ===" << bb.toInputString();

        validPoints.insert(validPoints.end(), points.begin(), points.end());
	}

//    mDebug() << "\n\nFinal valid points:";
//    for(const auto&pt: validPoints) mDebug() << "POINT===" << pt.toString();

    return BoundingBox::fromPoints(validPoints);
//    return bb;
}



std::vector<std::vector<std::shared_ptr<const geom::Plane>>>
	geom::BoundingBox::mergePlaneVectorsAnd(const std::atomic_bool *timeoutFlag,
                                            const std::vector<std::vector<std::shared_ptr<const Plane>>> &vecs1,
                                            const std::vector<std::vector<std::shared_ptr<const Plane>>> &vecs2)
{
	if(timeoutFlag && timeoutFlag->load()) throw std::runtime_error("BoundingBox::mergePlaneVectorAnd timeout");
	// 第二第三引数のどちらかが空なら他方を返す。
	if(vecs1.empty()) {
		return vecs2;
	} else if(vecs2.empty()) {
		return vecs1;
	}

//    mDebug() << "Enter  mergePlaneVectorsAnd";
//    mDebug() << "vecvec1=";
//    for(size_t i = 0; i < vecs1.size(); ++i) {
//        mDebug() << "i=" << i;
//        for(auto plane: vecs1.at(i)) {
//            mDebug() << "    pl=" << plane.toString();
//        }
//    }
//    mDebug() << "vecvec2=";
//    for(size_t i = 0; i < vecs2.size(); ++i) {
//        mDebug() << "i=" << i;
//        for(auto plane: vecs2.at(i)) {
//            mDebug() << "    pl=" << plane.toString();
//        }
//    }

	// 危険。ここで場合の数でベクトル要素数が一気にO(n^2)で爆発する場合がある。
	std::size_t size1 = 0, size2 = 0;
	for(auto &vec1: vecs1) size1 += vec1.size();
	for(auto &vec2: vecs2) size2 += vec2.size();
	// mDebug() << "free mem=" <<  utils::getFreeMemMB()*0.4 << "required=" << sizeof(Plane)*size1*size2*1e-6;
    if(utils::getAvailMemMB()*0.5 <= sizeof(std::shared_ptr<const Plane>)*size1*size2*1e-6) {
		throw std::runtime_error  ("BoundingBox::mergePlaneVectorAnd no enough memory");
	}


    std::vector<std::vector<std::shared_ptr<const Plane>>> retVec;
	for(auto &vec1: vecs1) {
		if(timeoutFlag && timeoutFlag->load()) throw std::runtime_error("BoundingBox::mergePlaneVectorAnd timeout");
		for(auto &vec2: vecs2) {
			//vec1.insert(vec1.end(), vec2.begin(), vec2.end());
            std::vector<std::shared_ptr<const Plane>> planes = vec1;
			planes.insert(planes.end(), vec2.begin(), vec2.end());

            // 同じplaneは削除する。
			std::sort(planes.begin(), planes.end());
            // planesの要素がPlaneのときはnormalとdistanceで比較していた
//			auto it = std::unique(planes.begin(), planes.end(), [](const Plane &p1, const Plane &p2) {
//			    return  math::isSamePoint(p1.normal(), p2.normal()) && utils::isSameDouble(p1.distance(), p2.distance());
//			});
            auto it = std::unique(planes.begin(), planes.end());
			planes.erase(it, planes.end());

			// ・ここでPlaneの矛盾を検出し、その場合成分除去をしたい
			// normal*distanceが等しく、normalが等しくなければ同じ位置にある正反対の面なので
			// それらが同じvectorに含まれていれば矛盾となる。
			bool isInvalid = false;
			if(!planes.empty()) {
				for(size_t i = 0; i < planes.size()-1; ++i) {
					for(size_t j = i+1; j <  planes.size(); ++j) {
                        math::Point p1 = planes.at(i)->distance()*planes.at(i)->normal();
                        math::Point p2 = planes.at(j)->distance()*planes.at(j)->normal();
						if(math::isSamePoint(p1, p2)
                                && utils::isSameDouble(math::dotProd(planes.at(i)->normal(), planes.at(j)->normal()), -1.0)){
							isInvalid = true;
							break;
						}
					}
					if(isInvalid) break;
				}
			}

			if(!isInvalid) retVec.emplace_back(std::move(planes));
		}
	}

//    mDebug() << "returnVec=";
//    for(size_t i = 0; i < retVec.size(); ++i) {
//        mDebug() << "i=" << i;
//        for(const auto &plane: retVec.at(i)) {
//            mDebug() << "    pl=" << plane.toString();
//        }
//    }

	return retVec;
}



// b1またはb2を包含するBD(但しAABB)を作成。どちらかがemptyBoxならemptyでない方を返す
geom::BoundingBox geom::BoundingBox::OR(const BoundingBox &b1, const geom::BoundingBox &b2)
{
	if(b1.empty()) {
		return b2;
	} else if(b2.empty()) {
		return b1;
	} else {
	//	mDebug() << "OR for BB1=" << b1.toString() << " BB2=" << b2.toString();
	//	mDebug() << "OR result=" << BoundingBox(std::min(b1.xmin, b2.xmin), std::max(b1.xmax, b2.xmax),
	//											std::min(b1.ymin, b2.ymin), std::max(b1.ymax, b2.ymax),
	//											std::min(b1.zmin, b2.zmax), std::max(b1.zmax, b2.zmax)).toString();
		return BoundingBox(std::min(b1.xmin_, b2.xmin_), std::max(b1.xmax_, b2.xmax_),
						   std::min(b1.ymin_, b2.ymin_), std::max(b1.ymax_, b2.ymax_),
						   std::min(b1.zmin_, b2.zmin_), std::max(b1.zmax_, b2.zmax_));
	}
}
// b1かつb2を包含するBDを作成
geom::BoundingBox geom::BoundingBox::AND(const geom::BoundingBox &b1, const geom::BoundingBox &b2)
{
//	mDebug() << "AND for BB1=" << b1.toString() << " BB2=" << b2.toString();
	if(!isOverlapping(b1, b2)) {
		//mDebug() << "No overlap, in BB AND operation";
		return BoundingBox::emptyBox();
	}
	std::vector<double> xb{b1.xmin_, b1.xmax_, b2.xmin_, b2.xmax_};
	std::vector<double> yb{b1.ymin_, b1.ymax_, b2.ymin_, b2.ymax_};
	std::vector<double> zb{b1.zmin_, b1.zmax_, b2.zmin_, b2.zmax_};

	std::sort(xb.begin(), xb.end());
	std::sort(yb.begin(), yb.end());
	std::sort(zb.begin(), zb.end());

//	mDebug() << "AND result=" << BoundingBox(xb.at(1), xb.at(2), yb.at(1), yb.at(2), zb.at(1), zb.at(2)).toString();
	return BoundingBox(xb.at(1), xb.at(2), yb.at(1), yb.at(2), zb.at(1), zb.at(2));
}

std::vector<math::Point> geom::BoundingBox::vertices() const
{
	return std::vector<math::Point> {
		Vec{xmin_, ymin_, zmin_},
		Vec{xmin_, ymin_, zmax_},
		Vec{xmin_, ymax_, zmin_},
		Vec{xmin_, ymax_, zmax_},
		Vec{xmax_, ymin_, zmin_},
		Vec{xmax_, ymin_, zmax_},
		Vec{xmax_, ymax_, zmin_},
		Vec{xmax_, ymax_, zmax_}
    };
}

picojson::value geom::BoundingBox::json() const
{
    namespace pj = picojson;
    std::vector<pj::value> values;
    for(const auto &v: this->range()) values.emplace_back(v);
    pj::object obj;
    obj.insert(std::make_pair(jkey::REGION, values));
    return pj::value(obj);
//    return pj::value(values);
}

geom::BoundingBox geom::BoundingBox::fromJsonObject(const picojson::object &obj)
{
    picojson::array pjArray = obj.at(jkey::REGION).get<picojson::array>();
    std::array<double, 6> regArray;
    if(pjArray.size() != regArray.size()) throw std::runtime_error("Number of data in BoundingBox JSON data should be 6");

    for(size_t i = 0; i < pjArray.size(); ++i) {
        regArray.at(i) = pjArray.at(i).get<double>();
    }
    return geom::BoundingBox(regArray);
}


bool geom::isOverlapping(const geom::BoundingBox b1, const geom::BoundingBox &b2)
{
	if(b1.xmin_ > b2.xmax_ || b1.xmax_< b2.xmin_
	|| b1.ymin_ > b2.ymax_ || b1.ymax_< b2.ymin_
	|| b1.zmin_ > b2.zmax_ || b1.zmax_< b2.zmin_) {
		return false;
	} else {
		return true;
	}
}



bool isForwardPoint(const math::Point &pt, const std::set<geom::Plane> &pset)
{
	for(auto &pl: pset) {
		if(pl.isForward(pt)) return true;
	}
	return false;
}
bool isIncluded(const std::unordered_set<const geom::Plane*> &ppSet, const std::set<geom::Plane> &pset)
{
	for(auto &plane: pset) {
		if(ppSet.find(&plane) != ppSet.end()) return true;
	}
	return false;
}



bool geom::isSameBB(const geom::BoundingBox b1, const geom::BoundingBox &b2)
{
	return  utils::isSameDouble(b1.xmin_, b2.xmin_) && utils::isSameDouble(b1.xmax_, b2.xmax_) &&
			utils::isSameDouble(b1.ymin_, b2.ymin_) && utils::isSameDouble(b1.ymax_, b2.ymax_) &&
			utils::isSameDouble(b1.zmin_, b2.zmin_) && utils::isSameDouble(b1.zmax_, b2.zmax_);
}

bool geom::hasIntersection(const geom::BoundingBox bb, const geom::Plane &pl)
{
	// BBの格子点が全て面の同じ側にあればfalse
	auto points = bb.vertices();
	bool forward = pl.isForward(points.front());
	for(size_t i = 1; i < points.size(); ++i) {
		if(forward != pl.isForward(points.at(i))) return true;
	}
	return false;
}

std::ostream &geom::operator <<(std::ostream &os, const geom::BoundingBox &bb)
{
    os << bb.toInputString();
    return os;
}
