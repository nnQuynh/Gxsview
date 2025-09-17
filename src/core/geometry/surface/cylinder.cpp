/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cylinder.hpp"

#include <sstream>
#include "core/utils/string_utils.hpp"
#include "core/utils/message.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/geometry/surface/sphere.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/nmatrix.hpp"

geom::Cylinder::Cylinder(const std::string name, const math::Point &point,
						 const math::Vector<3> &direction, double rad)
    :Surface("CYLINDER", name), refPoint_(point),
      refDirection_(direction.normalized()), radius_(rad)
{
    boundingPlaneVectors_ = boundingPlanes();
}

std::string geom::Cylinder::toInputString() const
{
	//
	std::stringstream ss;
	ss <<  name() << " ca" << " " <<  refPoint_.x() << " " << refPoint_.y() << " " << refPoint_.z()
	   << " "  << refDirection_.x() << " " << refDirection_.y() << " " << refDirection_.z()
	   << " " << radius_;
	return ss.str();
}

std::unique_ptr<geom::Surface> geom::Cylinder::createReverse() const
{
	std::unique_ptr<Surface> reversedCylinder(new Cylinder(Surface::reverseName(name_), refPoint_, refDirection_, radius_));
	reversedCylinder->setID(ID_*-1);
	return reversedCylinder;
}

bool geom::Cylinder::isForward(const math::Point &p) const
{
	math::Vector<3> perpVec = p - refPoint_
							  - math::dotProd((p - refPoint_), refDirection_)*refDirection_;
    return (!reversed_) ? perpVec.abs() >= radius_ : perpVec.abs() < radius_;
}

geom::Track geom::Cylinder::getTrack(const math::Point &pt, const geom::Surface::Vec3 &direction) const
{
    auto t = getIntersectionParameters(pt, direction);
    if(t.empty()) {
        // 交点なしならTrackは無限遠まで有効か、有効部分なしのどちらか。これは面の前か後ろかによる。
        return isForward(pt) ? Track::createInfinity(pt, direction) : Track();
    }

    // t[0] < t[1]は確定.Segmentは　{(-inf, t0), (t1,inf)}　か　{(t0,t1)}のどちらか
    if(reversed_) {
        return Track(pt, direction, Track::segvec_type{Track::Segment(t[0], t[1], getID())});
    } else {
        return Track(pt, direction, Track::segvec_type{Track::Segment(-math::MAX_LENGTH, t[0], getID()),
                                                       Track::Segment(t[1], math::MAX_LENGTH, Track::INVALID_ID)});
    }
}

std::vector<double> geom::Cylinder::getIntersectionParameters(const math::Point &p, const math::Vector<3> &d) const
{
    // 円筒とdが平行になった場合 明白に解なし
    if(math::isDependent(d, refDirection_)) return std::vector<double>();
    // この辺の式は開発メモを見ること
    auto Avec = p - refPoint_;
    double ad = math::dotProd(refDirection_, d);
    double aA = math::dotProd(refDirection_, Avec);
    double c2 = 1- ad*ad;
    double c1 = 2*(math::dotProd(d, Avec) - ad*aA);
    double c0 = math::dotProd(Avec, Avec) - aA*aA - radius_*radius_;

    auto t = math::solve2ndR(c2, c1, c0, false);
//    mDebug() << "Q===" << refPoint_ - refDirection_*math::dotProd(refDirection_, refPoint_-p);
//    mDebug() << "c===" << c2 << c1 << c0 << t;
    if (t.empty()) return std::vector<double>();
    // 初っ端にdとrefDirection_が平行かチェックしているのでt.size()==1はありえない
    assert(t.size() == 2);
    if(t[0] > t[1]) std::swap(t[0], t[1]);
    return t;
}


math::Point geom::Cylinder::getIntersection(const math::Point &p, const math::Vector<3> &d) const
{
    assert(d.isUnit());
    auto t = getIntersectionParameters(p, d);
    if(t.empty()) return math::Point::INVALID_VECTOR();
    // 前方の最近接交点を探す。t[0] < t[1]は確定
    // 問題はt=0なら現在の点を交点とすべきかどうか。表面の場合面の直上はisForward=trueなので
    // 表面ならt=0を交点とする。
    if(t[0] > 0 || (!reversed_ && t[0] == 0)) {
        return p + t[0]*d;
    } else if (t[1] > 0  || (!reversed_ && t[1] == 0)) {
        return p + t[1]*d;
    } else {
        return math::Point::INVALID_VECTOR();
    }

//	// 円筒とdが平行になった場合 明白に解なし
//	if(math::isDependent(d, refDirection_)) return math::Vector<3>::INVALID_VECTOR();
//	// まずrefDirection_に垂直でpointを通る面(alphaPlane)への射影を求める
//	geom::Plane alphaPlane("", refDirection_, math::dotProd<3>(p, refDirection_));
//	math::Point p_a = geom::Plane::projection(alphaPlane, p);
//	math::Point p0_a = geom::Plane::projection(alphaPlane, refPoint_);
//	math::Vector<3> d_a = geom::Plane::projection(alphaPlane, d + p) - p_a;
//	// 円筒とdが平行になった場合を避ければd_aは0ベクトルにならないはず
//	// …だが演算精度の限界で0になることもある
//	if(d_a.abs() < math::Vector<3>::EPS) {
//		return math::Vector<3>::INVALID_VECTOR();
//	}
//	geom::Sphere sp("", p0_a, radius_);
//	auto section_a = sp.getIntersection(p, d_a);
//	if(!section_a.isValid()) return math::Vector<3>::INVALID_VECTOR();
//	return p + (section_a-p).abs() * 1.0/(math::cosine(d, d_a))*d.normalized();
}

std::string geom::Cylinder::toString() const
{
	std::stringstream ss;
	ss << Surface::toString() << ", ref point = " << refPoint_ << ", ref dir = " << refDirection_
	   << ", radius = " << radius_;
	return ss.str();
}



std::unique_ptr<geom::Cylinder> geom::Cylinder::createCylinder(const std::string &name,
										 const std::vector<double> &params,
                                         const std::shared_ptr<math::Matrix<4>> &trMatrix,
										 TYPE type, bool warnPhitsCompat)
{
	(void) warnPhitsCompat;
	math::Point refPoint;
	math::Vector<3> refDir;
	double radius;

	switch(type) {
	case TYPE::CX:
		Surface::CheckParamSize(3, "C/X", params);
		refPoint = math::Point{0, params.at(0), params.at(1)};
		refDir = math::Vector<3>{1, 0, 0};
		radius = params.at(2);
		break;
	case TYPE::CY:
		Surface::CheckParamSize(3, "C/Y", params);
		refPoint = math::Point{params.at(0), 0, params.at(1)};
		refDir = math::Vector<3>{0, 1, 0};
		radius = params.at(2);
		break;
	case TYPE::CZ:
		Surface::CheckParamSize(3, "C/Z", params);
		refPoint = math::Point{params.at(0), params.at(1), 0};
		refDir = math::Vector<3>{0, 0, 1};
		radius = params.at(2);
		break;
	case TYPE::CXO:
		Surface::CheckParamSize(1, "CX", params);
		refPoint = math::Point{0, 0, 0};
		refDir = math::Vector<3>{1, 0, 0};
		radius = params.at(0);
		break;
	case TYPE::CYO:
		Surface::CheckParamSize(1, "CY", params);
		refPoint = math::Point{0, 0, 0};
		refDir = math::Vector<3>{0, 1, 0};
		radius = params.at(0);
		break;
	case TYPE::CZO:
		Surface::CheckParamSize(1, "CZ", params);
		refPoint = math::Point{0, 0, 0};
		refDir = math::Vector<3>{0, 0, 1};
		radius = params.at(0);
		break;
	case TYPE::CA:
		Surface::CheckParamSize(7, "CA", params);
		refPoint = math::Point{params.at(0), params.at(1), params.at(2)};
		refDir = math::Vector<3>{params.at(3), params.at(4), params.at(5)};
		radius = params.at(6);
		break;
	default:
		std::cerr << "ProgramError: Invalid Cylinder type." << std::endl;
		std::exit(EXIT_FAILURE);
	}
	std::unique_ptr<Cylinder> cyl(new Cylinder(name, refPoint, refDir, radius));
    if(trMatrix) cyl->transform(*trMatrix.get());
	return cyl;
}

geom::BoundingBox geom::Cylinder::generateBoundingBox() const
{
	// 円筒外側領域のBBは全空間
	if(!reversed_) return BoundingBox::universalBox();

	// BoundingBoxはAABBなのでaxisが軸方向でなければ無限大にする。
	const double LARGE = BoundingBox::MAX_EXTENT;
	if(math::isDependent(refDirection_, math::Vector<3>{1, 0, 0})) {
		return BoundingBox(-LARGE, LARGE,
						   refPoint_.y()-radius_, refPoint_.y()+radius_,
						   refPoint_.z()-radius_, refPoint_.z()+radius_);
	} else if(math::isDependent(refDirection_, math::Vector<3>{0, 1, 0})) {
		return BoundingBox(refPoint_.x()-radius_, refPoint_.x()+radius_,
							-LARGE, LARGE,
						   refPoint_.z()-radius_, refPoint_.z()+radius_);
	} else if(math::isDependent(refDirection_, math::Vector<3>{0, 0, 1}))  {
		return BoundingBox(refPoint_.x()-radius_, refPoint_.x()+radius_,
						   refPoint_.y()-radius_, refPoint_.y()+radius_,
							-LARGE, LARGE);
	} else {
		return BoundingBox::universalBox();
	}
}

void geom::Cylinder::transform(const math::Matrix<4> &matrix)
{
    Surface::transform(matrix);
//	if(matrix != math::Matrix<4>::ZERO()) {
	if(!math::isSameMatrix(matrix, math::Matrix<4>::ZERO())) {
		math::affineTransform<3>(&refPoint_, matrix);
		refDirection_ = refDirection_*matrix.rotationMatrix();
	}
}

std::vector<std::vector<std::shared_ptr<geom::Plane>>> geom::Cylinder::boundingPlanes() const
{
    using PlanePtr = std::shared_ptr<Plane>;
	// 円筒の4側面を返す。方向はrefDirection_, 半径radius_ 軸上の1点 refPoint_
	auto vPair = math::get2OrthogonalUnitVectors(refDirection_);
	auto v1 = vPair.first, v2 = vPair.second;
	// 面の法線はaxis_をv1, v2周りに±90度回転させて作成する。
	double t1 = std::tan(0.5*math::PI);
    double rad05pi = std::acos(std::sqrt(1.0/(1+t1*t1)));
    math::Vector<3> n1p = refDirection_*math::generateRotationMatrix2(-v2, -rad05pi);
    math::Vector<3> n1m = refDirection_*math::generateRotationMatrix2( v2, -rad05pi);
    math::Vector<3> n2p = refDirection_*math::generateRotationMatrix2(-v1, -rad05pi);
    math::Vector<3> n2m = refDirection_*math::generateRotationMatrix2( v1, -rad05pi);


	// 裏面の場合は面をAND連結なので4要素ベクトル1つに、表面はOR連結なので1要素ベクトル4つに
	if(reversed_) {
        return std::vector<std::vector<PlanePtr>> {
            std::vector<PlanePtr>{
                std::make_shared<Plane>("", n1p, refPoint_ + radius_*(-n1p), false),
                std::make_shared<Plane>("", n1m, refPoint_ + radius_*(-n1m), false),
                std::make_shared<Plane>("", n2p, refPoint_ + radius_*(-n2p), false),
                std::make_shared<Plane>("", n2m, refPoint_ + radius_*(-n2m), false)
            }
        };
	} else {
		double f = 0.5*std::sqrt(2);  // 内接面はr/√2の位置にある。
        return std::vector<std::vector<PlanePtr>> {
           std::vector<PlanePtr>{std::make_shared<Plane>("", n1p, refPoint_ + f*radius_*(n1p), false)},
           std::vector<PlanePtr>{std::make_shared<Plane>("", n1m, refPoint_ + f*radius_*(n1m), false)},
           std::vector<PlanePtr>{std::make_shared<Plane>("", n2p, refPoint_ + f*radius_*(n2p), false)},
           std::vector<PlanePtr>{std::make_shared<Plane>("", n2m, refPoint_ + f*radius_*(n2m), false)},
		};
    }
}



std::shared_ptr<geom::Surface> geom::Cylinder::makeDeepCopy(const std::string &newName) const
{
    return std::make_shared<Cylinder>(newName, refPoint_, refDirection_, radius_);
}


#ifdef ENABLE_GUI
#include <vtkCylinder.h>
#include <vtkImplicitBoolean.h>
vtkSmartPointer<vtkImplicitFunction> geom::Cylinder::generateImplicitFunction() const
{
	auto cylinder = vtkSmartPointer<vtkCylinder>::New();
	cylinder->SetRadius(radius_);
	cylinder->SetCenter(refPoint_.x(), refPoint_.y(), refPoint_.z());
	cylinder->SetAxis(refDirection_.x(), refDirection_.y(), refDirection_.z());

	if(reversed_) {
		return cylinder;
	} else {
		return Surface::getVtkCompliment(cylinder);
	}

//	// 表面の場合はvtkでは陰関数が逆になるので大体積から引いて反転させる
//	auto bop = vtkSmartPointer<vtkImplicitBoolean>::New();
//	auto cylinder2 = vtkSmartPointer<vtkCylinder>::New();
//	cylinder2->SetCenter(refPoint_.x(), refPoint_.y(), refPoint_.z());
//	cylinder2->SetAxis(refDirection_.x(), refDirection_.y(), refDirection_.z());
//	cylinder2->SetRadius(LARGE_DOUBLE);

//	bop->AddFunction(cylinder2);
//	bop->AddFunction(cylinder);
//	bop->SetOperationTypeToDifference();
//	return bop;
}
#endif









