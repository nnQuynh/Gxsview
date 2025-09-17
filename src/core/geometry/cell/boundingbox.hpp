/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef BOUNDINGBOX_HPP
#define BOUNDINGBOX_HPP

#include <array>
#include <atomic>
#include <cmath>
#include <limits>
#include <memory>
#include <unordered_set>
#include <ostream>
#include <set>
#include <vector>

#include "component/picojson/picojson.h"
#include "core/math/nvector.hpp"
#include "core/math/constants.hpp"


namespace geom {

class Plane;

/*
 * バウンディングボックス。AABB(軸平行境界ボックス)
 */

class BoundingBox
{
	typedef math::Vector<3> Vec;
	friend bool isOverlapping(const BoundingBox b1, const BoundingBox &b2);
	friend bool isSameBB(const BoundingBox b1, const BoundingBox &b2);
	friend bool hasIntersection(const BoundingBox bb, const Plane &pl);
public:
    struct jkey {
        static constexpr char BOUNDINGBOX[] = "bb";
        static constexpr char REGION[] = "region";
    };
    static constexpr double MAX_EXTENT = math::MAX_LENGTH;
	static BoundingBox universalBox();
	static BoundingBox emptyBox();
	// b1, b2両者を包含するBDを作成する。
	static BoundingBox OR (const BoundingBox &b1, const BoundingBox &b2);
	// b1, b2の重なる部分を包含するBDを作成する
	static BoundingBox AND (const BoundingBox &b1, const BoundingBox &b2);


    BoundingBox():xmin_(0), xmax_(0), ymin_(0), ymax_(0), zmin_(0), zmax_(0){;}
    BoundingBox(double v):xmin_(-std::abs(v)), xmax_(std::abs(v)), ymin_(-std::abs(v)), ymax_(std::abs(v)), zmin_(-std::abs(v)), zmax_(std::abs(v)){;}
	BoundingBox(double x1, double x2, double y1, double y2, double z1, double z2);
	BoundingBox(const std::array<double, 6> &arr)
		:BoundingBox(arr[0], arr[1], arr[2], arr[3], arr[4], arr[5]){;}

    // 中心座標を返す
    math::Point center() const {return 0.5*math::Point{xmin_+xmax_, ymin_+ymax_, zmin_+zmax_};}
	std::string info() const;
	std::array<double, 6> range() const;
    double volume() const {return (xmax_-xmin_)*(ymax_-ymin_)*(zmax_-zmin_);}
	std::string toInputString() const;
    // bbを構成する面を返す。i=0:x負側面, i=1:x正側面, i=2:y負側面...
    geom::Plane planeAt(size_t i) const;
    //
    double xmin() const {return xmin_;}
    double xmax() const {return xmax_;}
    double ymin() const {return ymin_;}
    double ymax() const {return ymax_;}
    double zmin() const {return zmin_;}
    double zmax() const {return zmax_;}

	// xyzそれぞれの方向にfactor倍に拡大する。
    void expandX(double factor);
    void expandY(double factor);
    void expandZ(double factor);
    void expand(double factor);
	bool empty() const;
	/*
	 *  無限大ボックスならtrueを返す。
	 * 引数がtrueなら±xyz全ての方向に無限大の場合のみtrueを返し、
	 * 引数がfalseなら何れか一つの方向でも無限大の広がりがあればtrueを返す。
	 */
	bool isUniversal(bool compareStrinct) const;
	// thisがbbを完全に包含している場合trueを返す。
	bool contains(const BoundingBox &bb);

	// 未実装。つかわないこと
	bool hasIntersection(const math::Point &pt, const math::Vector<3> &dir) const;

	// アフィン変換の適用
	void transform(const math::Matrix<4> &matrix);
	// 平行移動のみの時は安いコストのこちらを使う
	void translation(const math::Vector<3> &transVec);
	// bb を構成する面を返す
    std::vector<std::vector<Plane> > boundingSurfaces(bool isInward) const;

	// 文字列"{xmin,xmax,ymin,ymax,zmin,zmax}"からBoundingBoxを作成
	static BoundingBox fromString(const std::string &str);
	static BoundingBox fromPoints(std::initializer_list<const math::Point *> lst);
    static BoundingBox fromPoints(const std::vector<math::Point> &points);
	// 面からのBB構築は時間が爆発する場合があるのでtimeoutFlagを設定する。
    static BoundingBox fromPlanes(std::atomic_bool *timeoutFlag, const std::vector<std::vector<std::shared_ptr<const Plane>>> &planeVectorVector);
	// 第2引数のvectorに第三引数のvectorをマージする
    static std::vector<std::vector<std::shared_ptr<const Plane>>> mergePlaneVectorsAnd(
        const std::atomic_bool *timeoutFlag,
        const std::vector<std::vector<std::shared_ptr<const Plane>>> &vecs1,
        const std::vector<std::vector<std::shared_ptr<const Plane>>> &vecs2);

	// 8個の頂点を返す
	std::vector<math::Point> vertices() const;

    picojson::value json() const;
    static geom::BoundingBox fromJsonObject(const picojson::object &obj);

private:


	/*
	 * BoundingBox は直方体
	 * 内部表現は
	 *  xmin, xmax, ymin, ymax, zmin, zmaxの6データ
	 */
    double xmin_, xmax_, ymin_, ymax_, zmin_, zmax_;


};

// b1 と b2が交差していればtrue。完全に離れているか完全に含まれていればfalse
bool isOverlapping(const BoundingBox b1, const BoundingBox &b2);
// 同一性判定関数
bool isSameBB(const BoundingBox b1, const BoundingBox &b2);

// 面とBBが交差するならtrue
bool hasIntersection(const BoundingBox bb, const Plane &pl);

std::ostream &operator << (std::ostream &os, const geom::BoundingBox &bb);





}
// end namespace geom

#endif // BOUNDINGBOX_HPP
