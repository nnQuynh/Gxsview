/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef QUADRIC_HPP
#define QUADRIC_HPP

#include "surface.hpp"

#include <memory>
#include <string>
#include <vector>

#include "core/math/nvector.hpp"
#include "core/math/nmatrix.hpp"
#include "core/geometry/cell/boundingbox.hpp"

#include "vtksurfaceheaders.hpp"

#ifdef USE_CSGJS
namespace csgjs{
struct Model;
}
#endif

namespace geom {

class Track;


class Quadric : public Surface
{
public:
    enum class QTYPE{UNDEFINED, WHOLE_SPACE, EMPTY_SET, // 未定義、全空間、空集合
                     // rank1
                     PLANE, PARALLEL_PLANES,  //  1平面 平行2平面、交差2面、
                     PARABOLIC_CYLINDER,      // 放物柱
                     // rank2
                     LINE, INTERSECTING_PLANES,                   //  直線、交差2面
                     ELLIPTIC_CYLINDER, HYPERBOLIC_CYLINDER,      //楕円柱, 双曲柱、
                     ELLIPTIC_PARABOLOID, HYPERBOLIC_PARABOLOID,  // 楕円放物面, 双極放物面,
                     // rank3
                     POINT,  // 1点
                     ELLIPTICAL_CONE, ELLIPSOID, HYPERBOLOID_ONE, HYPERBOLOID_TWO  //  楕円錐面, 楕円面、一葉双曲面、二葉双曲面
                    };

    enum MNEMONIC_TYPE{SQ, GQ};
    Quadric(const std::string &name, const std::vector<double> &params, bool doInit = true);

	// virtualの実装
	std::string toInputString() const override;
	std::unique_ptr<Surface> createReverse() const override;
	std::string toString() const override;
	void transform(const math::Matrix<4> &matrix) override;
	bool isForward(const math::Point &p) const override;
    const math::Vector<3> normal(const math::Point &pt) const;
    Track getTrack(const math::Point &pt, const Vec3 &direction) const;
	math::Point getIntersection(const math::Point& point, const math::Vector<3>& direction) const override;
    geom::BoundingBox generateBoundingBox() const override;
    std::shared_ptr<Surface> makeDeepCopy(const std::string &newName) const override;

    std::vector<double> parameters() const {return std::vector<double>{A_, B_, C_, D_, E_, F_, G_, H_, J_, K_};}

private:
    // A-KはMCNP/PHITSマニュアルの定義に準ずる
    double A_, B_, C_, D_, E_, F_, G_, H_, J_, K_;
    /*
     * コンストラクタで
     * ・二次曲面の種類
     * ・陰関数の係数
     * ・標準化空間への変換行列
     * を取得し、その後曲面の種類別にboundingPlanes、CSGモデル作成を行う
     */
    QTYPE qtype_;  // 二次曲面の種類
    std::vector<double> params_;  // CSGモデル作成のためのパラメータ(要素は非負に規格化している)
    math::Matrix<4> realToNormalMatrix_;  // 標準化空間へのアフィン変換行列
    bool isInverted_;  // 標準化するときに内外が逆転するかどうか
    geom::BoundingBox bb_;

    std::vector<std::vector<std::shared_ptr<Plane>>> boundingPlanes();
    std::vector<double> getIntersectionParams(const math::Point &pt, const Surface::Vec3 &dir) const;
    void init(); // qtype_, params_などを計算する。


#ifdef USE_CSGJS
    std::shared_ptr<csgjs::Model> constructCsgModel(int div, const BoundingBox &bb) const override final;
#endif

#ifdef ENABLE_GUI
public:
    virtual vtkSmartPointer<vtkImplicitFunction> generateImplicitFunction() const override;
#endif


// ######## STATIC ##########################
public:
    // MCNPのmnemonicとパラメータから二次曲面をunique_ptrで生成する
	static std::unique_ptr<Quadric> createQuadric(const std::string &name,
												  const std::vector<double> &params,
                                                  const std::shared_ptr<math::Matrix<4>> &trMatrix,
                                                  MNEMONIC_TYPE type,
												  bool warnPhitsCompat);
    static std::string QtypeToStr(QTYPE qtype);
};


}  // end namespace geom
#endif // QUADRIC_HPP
