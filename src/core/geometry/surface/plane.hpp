/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef PLANE_HPP
#define PLANE_HPP

#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <stdexcept>
#include <vector>

#include "core/math/nvector.hpp"
#include "core/geometry/surface/surface.hpp"
#include "core/geometry/surface/line.hpp"
#include "vtksurfaceheaders.hpp"


namespace geom{

class BoundingPlaneInfo;
class BoundingBox;
class Track;

// Bounding planeとして使用する場合はnameを空にすること。
class Plane : public Surface
{
	friend bool isSamePlane(const Plane &p1, const Plane &p2);
	friend bool isSamePlane(const std::shared_ptr<const Plane> &p1, const std::shared_ptr<const Plane> &p2);
	friend bool operator < (const Plane &pl1, const Plane &pl2);
public:
	enum TYPE{P, PX, PY, PZ};
    enum class NormalType{ClockWise, CounterClock, MCNP};
	/*
	 * normalとdistanceについて。
	 * 面の位置はnormal*distanceに存在すると扱う。
	 * 即ちVectorとPointをコンストラクタに取る時
	 * Plane(Vec{1, 0, 0}, Point{10, 0, 0})と
	 * Plane(Vec{-1, 0, 0}, Point{-10, 0, 0})は
	 * 同じ位置に存在し、法線が逆向きとなる。
	 *
	 *
	 * ・コンストラクタ  Plane(normal, point)
	 *   は内部で Plane(normal, distance = pt*normal)を呼ぶ。
	 * ・コンストラクタPlane(normal, distance)は
	 *     distance_ = distance/normal.abs();
	 *
	 * では一体メンバ変数normal_, distance_がなにを意味するかと言うと
	 * notmal_ は法線ベクトル(裏面でもちゃんと裏を向かせる)
     * distance_ は原点から面までの距離（符号つき）
     * normal_*distance_が面上の原点最近接点となる。
     *
     * 陰関数は法線ベクトルをnとすると
     * n.x()*X + n.y()*Y + n.z()*Z - distance_ = 0
	 *
     * また、
     * a*x + b*y + c*z -d = 0の面のインスタンスは
     * Plane(Vec{a,b,c}, d)で作成できる。
     *
     * 裏面と表面の違いはというと、
	 * ・isForwardで距離0になった時の扱い
	 * ・ID値が対応する表面のID×-1
     * だけ。それ以外は同じ。
	 */
    Plane(const std::string &name, const math::Vector<3> &normal, double distance,
          bool hasBoundingPlane = true);
    Plane(const std::string &name, const math::Vector<3> &normal, const math::Point &pt,
          bool hasBoundingPlane = true);
    Plane(const std::string &name, const math::Point &p1, const math::Point &p2, const math::Point &p3,
          NormalType flag, bool hasBoundingPlane = true);
	// リファクタリングする。
	const math::Vector<3> &normal() const {return normal_;}
	double distance() const {return distance_;}
	// 入力ファイルにそのまま使える形式での文字列出力
	std::string toInputString() const override;
	// 点ptとの距離。ptが法線側にある場合は正、逆側なら負
	double distanceToPoint(const math::Point &pt) const;
	// ベクトルnと同じ側を向く(n*normal_>0)ように法線ベクトルを裏返す(かそのまま)。面の位置は変わらない。
	void alignNormal(const math::Vector<3> &n);

	// virtualの実装
	std::unique_ptr<Surface> createReverse() const override;
	bool isForward(const math::Point &p) const override;
    Track getTrack(const math::Point &point, const Vec3 &direction) const override;
	math::Point getIntersection(const math::Point& point, const math::Vector<3>& direction) const override;
	std::string toString() const override; // ndリファクタリングこkまでOK
	void transform(const math::Matrix<4> &matrix) override;

    std::shared_ptr<Surface> makeDeepCopy(const std::string &newName) const override;

private:
	// normal_は必ず単位ベクトルであること。コンストラクタで保証するべし。
	math::Vector<3> normal_;  // 法線ベクトル
	double distance_;  // 原点からの距離

    std::vector<std::vector<std::shared_ptr<Plane>>> boundingPlanes() const;
    // 直線P=S+tDとの交点のtを返す。個数は１か０
    std::vector<double> getIntersectionParams(const math::Point &point, const Vec3 &direction) const;




// staticメンバ
public:
	// MCNP入力文字列相当からPlaneを生成。removeSign==trueなら面名のマイナスは除去する(が法線方向は変わらない)
	// 文字列ではTR番号およびTRSFは含まないこと。
	static std::unique_ptr<Plane> fromString(const std::string &srcStr, bool removeSign);
	//だいたいこれで生成
	static std::unique_ptr<Plane> createPlane(const std::string &name,
											  const std::vector<double> &params,
                                              const std::shared_ptr<math::Matrix<4>> &trMatrix,
											  TYPE type,
											  bool warnPhitsCompat);
	static TYPE strToType(const std::string &str);
	//  面plへの点ptの(法線方向への)射影
	static math::Point projection(const Plane &pl, const math::Point &pt);
	// 面の同一性チェック
	static bool isSamePlane(const Plane &p1, const Plane &p2);
	// 面の同一性チェック。指しているplaneのnormalとplaneが同じならばtrue。
	// operator==(shared_ptr<Plane>, shared_ptr<Plane>)は指している先が同じ時にtrueなので注意。
	static bool isSamePlane(const std::shared_ptr<const Plane> &p1, const std::shared_ptr<const Plane> &p2);

	// 3平面から交点を返す。交点なしならmath::Point::INVALID_VECTORが返る
	static math::Point intersection(const Plane &p1, const Plane &p2, const Plane &p3);
	static math::Point intersection(const std::shared_ptr<const Plane> &p1,
									const std::shared_ptr<const Plane> &p2,
									const std::shared_ptr<const Plane> &p3);

    // 2平面から直線を返す。交線なしならmath::Vector<2>::INVALID_VECTORが返る
    static geom::Line intersection(const std::shared_ptr<const Plane> &p1, const std::shared_ptr<const Plane> &p2);
    static geom::Line intersection(const Plane &p1, const Plane &p2);

    // 1平面と１直線から交点を返す。Plane::getIntersectionは前方限定だがここではLineクラスは方向なしの無限直線である。
    static math::Point intersection(const Plane &plane, const Line &line);
    static math::Point intersection(const std::shared_ptr<const Plane> &plane, const Line &line);

	BoundingBox generateBoundingBox() const override;
#ifdef ENABLE_GUI
public:
	virtual vtkSmartPointer<vtkImplicitFunction> generateImplicitFunction() const override;
#endif
};



bool operator < (const Plane &pl1, const Plane &pl2);

}  // end namespace geom
#endif // PLANE_HPP
