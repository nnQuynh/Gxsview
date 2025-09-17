/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QString>
#include <QtTest>

#include <algorithm>
#include <memory>
#include "core/geometry/surface/cone.hpp"
#include "core/geometry/surface/cylinder.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/geometry/surface/sphere.hpp"
#include "core/geometry/surface/torus.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/cell/bb_utils.hpp"

#include "core/utils/message.hpp"
#include "core/utils/numeric_utils.hpp"

using namespace geom;
using Pt = math::Point;
using Vec = math::Vector<3>;




class BoundingboxTest : public QObject
{
	Q_OBJECT

public:
	BoundingboxTest();

private Q_SLOTS:
    void testSphere();
    void testFromPlanes2();
    void testPlaneAt();
    void testIntersectionPoints1();
    void testFromPlanes1();
    void testFromPlanes();
    void testTorus();
    void testCylinder();
    void testCone();
    void testPlane();
private:
	std::atomic_bool timeoutFlag;
};

#define MDEBUG(arg) mDebug() << #arg"=" << arg;
#define VERIFYRESULTS(arg1, arg2)  \
	for(size_t i = 0; i < arg1.size(); ++i) {QVERIFY(utils::isSameDouble(arg1.at(i), arg2.at(i)));}


BoundingboxTest::BoundingboxTest() { timeoutFlag.store(false);}

void BoundingboxTest::testSphere()
{
    Sphere sphere("sphere", math::Point{0,0,0}, 1);
    auto rev = sphere.createReverse();
    auto planeVecs = rev->boundingPlaneVectors();
    auto bbox = BoundingBox::fromPlanes(&timeoutFlag, planeVecs);
    auto result = bbox.range();
    std::array<double, 6> expect{-1, 1, -1, 1, -1, 1};
    mDebug() << "result====" << result;
    mDebug() << "expected==" << expect;
    VERIFYRESULTS(result, expect)

    const math::Point center{10, 20, -30};
    const double rad = 15;
    Sphere sp("sp1", center, rad);
    auto spr = sp.createReverse();
    auto planeVectors = spr->boundingPlaneVectors();
    auto bb = BoundingBox::fromPlanes(&timeoutFlag, planeVectors);
    auto result1 = bb.range();
    decltype(result1) expect1{-5, 25, 5, 35, -45, -15};
//    mDebug() << "result====" << result1;
//    mDebug() << "expected==" << expect1;
    VERIFYRESULTS(result1, expect1)
}


void BoundingboxTest::testFromPlanes2()
{
    // 2葉双曲面のBB
    // + side
    std::vector<std::shared_ptr<const Plane>> pVec1 {
        std::make_shared<Plane>("", Vec{1,         0,         0},         0),
        std::make_shared<Plane>("", Vec{0,         1,         0},       -10),
        std::make_shared<Plane>("", Vec{0,        -1,         0},       -10),
        std::make_shared<Plane>("", Vec{0,         0,         -1},      -10),
        std::make_shared<Plane>("", Vec{0,         0,         1},       -10),
        std::make_shared<Plane>("", Vec{0.301511, -0.953463,  0},         0),
        std::make_shared<Plane>("", Vec{0.301511, +0.953463,  0},         0),
        std::make_shared<Plane>("", Vec{0.301511,  0,        -0.953463},  0),
        std::make_shared<Plane>("", Vec{0.301511,  0,        +0.953463},  0),
    };
    auto bb1 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec1});
    mDebug() << "bb1===" << bb1.toInputString();
    auto result1 = bb1.range();
    std::array<double,6> expects1{0, BoundingBox::MAX_EXTENT, -10, 10, -10, 10};  // FIXME 33 は不正確だから真面目に計算し直すこと
    for(size_t i =0; i < expects1.size(); ++i) {
        QVERIFY(utils::isSameDouble(expects1.at(i), result1.at(i), 1e-4));
    }


    // -side
    std::vector<std::shared_ptr<const Plane>> pVec2 {
        std::make_shared<Plane>("", Vec{-1,        0,         0},         0),
        std::make_shared<Plane>("", Vec{0,         1,         0},       -10),
        std::make_shared<Plane>("", Vec{0,        -1,         0},       -10),
        std::make_shared<Plane>("", Vec{0,         0,         -1},      -10),
        std::make_shared<Plane>("", Vec{0,         0,         1},       -10),
        std::make_shared<Plane>("", Vec{-0.301511, -0.953463,  0},         0),
        std::make_shared<Plane>("", Vec{-0.301511, +0.953463,  0},         0),
        std::make_shared<Plane>("", Vec{-0.301511,  0,        -0.953463},  0),
        std::make_shared<Plane>("", Vec{-0.301511,  0,        +0.953463},  0),
    };
    auto bb2 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec2});
    mDebug() << "bb2===" << bb2.toInputString();
    auto result2 = bb2.range();
    std::array<double,6> expects2{-BoundingBox::MAX_EXTENT, 0, -10, 10, -10, 10};  // FIXME 33 は不正確だから真面目に計算し直すこと
    for(size_t i =0; i < expects2.size(); ++i) {
//        mDebug() << "i===" << i <<"result, expect ===" << result1.at(i) << expects.at(i);
        QVERIFY(utils::isSameDouble(expects2.at(i), result2.at(i), 1e-4));
    }


//    // with small numeric err (1e-17)
    // 倍精度実数でも1e-15くらいの数値誤差は避けられない
    // 行列演算すると1e-くらいの数値誤差は混入する。
    double err = 6.12323e-14;
//    double err = 0;
    std::vector<std::shared_ptr<const Plane>> pVec3 {
        std::make_shared<Plane>("1", Vec{err,         1,         0},       -10),
        std::make_shared<Plane>("2", Vec{err,        -1,         0},       -10),
        std::make_shared<Plane>("3", Vec{err,         0,         -1},      -10),
        std::make_shared<Plane>("4", Vec{err,         0,         1},       -10),
        std::make_shared<Plane>("5", Vec{-0.301511, -0.953463,  0},         0),
        std::make_shared<Plane>("6", Vec{-0.301511, +0.953463,  0},         0),
        std::make_shared<Plane>("7", Vec{-0.301511,  0,        -0.953463},  0),
        std::make_shared<Plane>("8", Vec{-0.301511,  0,        +0.953463},  0),
        std::make_shared<Plane>("9", Vec{-1,        0,         0},         0),
    };
    auto bb3 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec3});
    mDebug() << "bb3===" << bb3.toInputString();
    auto result3 = bb3.range();
    std::array<double,6> expects3{-BoundingBox::MAX_EXTENT, 0, -10, 10, -10, 10};  // FIXME 33 は不正確だから真面目に計算し直すこと
    for(size_t i =0; i < expects3.size(); ++i) {
//        mDebug() << "i===" << i <<"result, expect ===" << result1.at(i) << expects.at(i);
        QVERIFY(utils::isSameDouble(expects3.at(i), result3.at(i), 1e-4));
    }
}




void BoundingboxTest::testPlaneAt()
{
    std::array<double, 6> refRange{-30, -10, -50, -20, -10, 90};
    BoundingBox bb1(refRange[0],refRange[1],refRange[2],refRange[3],refRange[4],refRange[5]);
    auto range=bb1.range();
    for(size_t i = 0; i < range.size(); ++i) {
        QVERIFY(utils::isSameDouble(range.at(i), refRange.at(i)));
    }
    std::vector<Plane> refPlanes{
        Plane("", Vec{1,0,0}, refRange[0]), Plane("", Vec{-1,0,0}, -refRange[1]),
        Plane("", Vec{0,1,0}, refRange[2]), Plane("", Vec{0,-1,0}, -refRange[3]),
        Plane("", Vec{0,0,1}, refRange[4]), Plane("", Vec{0,0,-1}, -refRange[5]),
    };

    for(size_t i = 0; i < refPlanes.size(); ++i) {
        QVERIFY(geom::Plane::isSamePlane(refPlanes[i], bb1.planeAt(i)));
    }
}

bool ptCompare(const Pt &pt1, const Pt &pt2) {return pt1.x() < pt2.x();}

void BoundingboxTest::testIntersectionPoints1()
{
    Plane pl1("", Vec{0,0,1}, 0, false);
    BoundingBox bb1(10, 20, -10, 10, -20, 20);
    std::vector<Pt> resPts1 = geom::bb::getIntersectionPoints(bb1, pl1);
    std::sort(resPts1.begin(), resPts1.end(), ptCompare);
//    mDebug() << "resPts1===" <<resPts1;
    std::vector<Pt> refPts1{Pt{10, -10, 0}, Pt{10,  10, 0}, Pt{20, -10, 0}, Pt{20,  10, 0}};
    std::sort(refPts1.begin(), refPts1.end(), ptCompare);
//    mDebug() << "refPts1===" << refPts1;
    QVERIFY(resPts1.size() == refPts1.size());
    for(size_t i = 0; i < resPts1.size(); ++i) {
        QVERIFY(math::isSamePoint(resPts1.at(i), refPts1.at(i), Pt::delta()));
    }

    Plane pl2("", Vec{1,0,1}, Pt{0,0,-10}, false);
//    mDebug() << "pl2===" << pl2.toString();
    BoundingBox bb2(-30, -10, -50, -20, -10, 90);
//    mDebug() << "bb2===" << bb2.toInputString();
    std::vector<Pt> resPts2 = geom::bb::getIntersectionPoints(bb2, pl2);
    std::sort(resPts2.begin(), resPts2.end(), ptCompare);
//    mDebug() << "resPts2===" <<resPts2;
    std::vector<Pt> refPts2{Pt{-10, -50, 0}, Pt{-10, -20, 0}, Pt{-30, -50, 20}, Pt{-30, -20, 20}};
    std::sort(refPts2.begin(), refPts2.end(), ptCompare);
//    mDebug() << "refPts2===" << refPts2;
    QVERIFY(resPts2.size() == refPts2.size());
    for(size_t i = 0; i < resPts2.size(); ++i) {
        QVERIFY(math::isSamePoint(resPts2.at(i), refPts2.at(i), 100*Pt::delta()));
    }
}





void BoundingboxTest::testFromPlanes1()
{
    // 三角柱（側面が１つ無限遠まで開放）
    std::vector<std::shared_ptr<const Plane>> pVec1 {
        std::make_shared<const Plane>("p0", Vec{-1,  -2,   0},  Pt{6,0,0}),
        std::make_shared<const Plane>("p1", Vec{ 1,  -1,   0},  5),
        std::make_shared<const Plane>("p2", Vec{-2,   1,   0}, -4),
        std::make_shared<const Plane>("p3", Vec{ 0,   0,   1},  0),
        std::make_shared<const Plane>("p4", Vec{ 0,   0,  -1},  -14)
    };
    auto bb1 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec1});
    mDebug() << "bb1===" << bb1.toInputString();
    auto result1 = bb1.range();
    auto expect1 = std::array<double, 6>{-BoundingBox::MAX_EXTENT, -1, -BoundingBox::MAX_EXTENT, -6, 0, 14};
    QVERIFY(bb1.isUniversal(false));
    for(size_t i =0; i < expect1.size(); ++i) {
        //mDebug() << "i===" << i << result1.at(i) << expect1.at(i);
        QVERIFY(utils::isSameDouble(expect1.at(i), result1.at(i)));
    }
}

void BoundingboxTest::testFromPlanes()
{
    // simple axis alined cube
    std::vector<std::shared_ptr<const Plane>> pVec1 {
        std::make_shared<const Plane>("", Vec{ 1,  0,   0},  -12),
        std::make_shared<const Plane>("", Vec{-1,  0,   0},  -10),
        std::make_shared<const Plane>("", Vec{ 0,  1,   0},  -14),
        std::make_shared<const Plane>("", Vec{ 0, -1,   0},  -10),
        std::make_shared<const Plane>("", Vec{ 0,  0,   1},  -14),
        std::make_shared<const Plane>("", Vec{ 0,  0,  -1},  -10),
    };

    auto bb1 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec1});
    auto result1 = bb1.range();
    QVERIFY(!bb1.isUniversal(false));
    std::array<double,6> expects1{-12, 10, -14, 10, -14,10};  //
    for(size_t i =0; i < expects1.size(); ++i) {
        QVERIFY(utils::isSameDouble(expects1.at(i), result1.at(i)));
    }

    // Non-axis-aligned case
    std::vector<std::shared_ptr<const Plane>> pVec2 {
                std::make_shared<const Plane>("", Vec{ 2,  -1,   0},  Pt{0,  2, 0}),
                std::make_shared<const Plane>("", Vec{-1,   1,   0},  Pt{2,  0, 0}),
                std::make_shared<const Plane>("", Vec{ 1,   1,   0},  Pt{0, -4, 0}),
                std::make_shared<const Plane>("", Vec{-1,  -1,   0},  Pt{2, 0, 0}),
                std::make_shared<const Plane>("", Vec{ 0,  0,   1},  -10),
                std::make_shared<const Plane>("", Vec{ 0,  0,  -1},  -10),
    };
    auto bb2 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec2});
//    mDebug() << "bb2===" << bb2.toInputString();
    auto result2 = bb2.range();
    QVERIFY(!bb2.isUniversal(false));
    std::array<double,6> expects2{-2, 2, -3, 2, -10,10};  //
    for(size_t i =0; i < expects2.size(); ++i) {
//        mDebug() << "expect,result===" << expects2.at(i) << result2.at(i);
        QVERIFY(utils::isSameDouble(expects2.at(i), result2.at(i)));
    }
}

void BoundingboxTest::testTorus()
{
    double XPOS = 10;
    Pt center{XPOS, 0, 0};
    Vec axis{1, 0, 0};
    double R = 10, a=1, b=2;
    Torus tor1("testTorus", center, axis, R, a, b);
    auto torR = tor1.createReverse();
    auto planeVectors = torR->boundingPlaneVectors();

    auto bb = geom::BoundingBox::fromPlanes(&timeoutFlag, planeVectors);
    auto result1 = bb.range();
    std::array<double, 6> expects{-a + XPOS, a + XPOS, -R-b, R+b, -R-b, R+b};
    for(size_t i =0; i < expects.size(); ++i) {
        //mDebug() << "i===" << i << result1.at(i) << expects.at(i);
        QVERIFY(utils::isSameDouble(expects.at(i), result1.at(i)));
    }
}





void BoundingboxTest::testCylinder()
{
    const double rad = std::sqrt(5);
    Cylinder cyl1("cyl1", Pt{2, 2, 0}, Vec{2, 1, 0}.normalized(), rad);
    auto cylr1 = cyl1.createReverse();
    const double X0 = -1, X1 = 5;
    Plane px0("px0", Vec{1, 0, 0}, X0);
    Plane px1("px1", Vec{-1, 0, 0}, -X1);
    auto planeVecs = cylr1->boundingPlaneVectors();
    planeVecs = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, planeVecs, px0.boundingPlaneVectors());
    planeVecs = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, planeVecs, px1.boundingPlaneVectors());
    auto bb = BoundingBox::fromPlanes(&timeoutFlag, planeVecs);
    auto result1 = bb.range();
    decltype(result1) expect1{X0, X1, -2, 6, -std::sqrt(5), std::sqrt(5)};
//    mDebug() << "result1=" << result1;
//    mDebug() << "expect1=" << expect1;
    for(size_t i = 0; i < result1.size(); ++i) {
//        mDebug() << "diff=" << result1.at(i) - expect1.at(i);
        QVERIFY(std::abs(result1.at(i) - expect1.at(i)) < 1e-6);
    }
}



void BoundingboxTest::testCone()
{
    double RAD = std::sqrt(3.0)/3.0;
    int POSITIVE=2, NEGATIVE=-5;
    // surface名、 頂点、 頂点から底面方向への方向ベクトル、頂点から単位長さ動いた位置での半径、 正負どちらのシートか
    const double CONEVERTEX_Y = 5, PLANE_Y1 = 20, PLANE_Y2 = -20;
    // 単一シートからのBB作成
    Cone cone1("cone1", Pt{0, CONEVERTEX_Y, 0}, Vec{0, 1, 0}, RAD, POSITIVE);
    auto cone1r = cone1.createReverse();
    auto conePlaneVectors = cone1r->boundingPlaneVectors();

    Plane plane1("p1", math::Vector<3>{0, -1, 0}, -PLANE_Y1);
//    mDebug() << "plane=" << plane1.toString();
    auto planePlaneVectors = plane1.boundingPlaneVectors();

    auto resultPlanes = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, conePlaneVectors, planePlaneVectors);
    auto bb = BoundingBox::fromPlanes(&timeoutFlag, resultPlanes);
    auto result1 = bb.range();
    const double val1 = RAD*(PLANE_Y1 - CONEVERTEX_Y);
    decltype(result1) expect1{-val1, val1, CONEVERTEX_Y, PLANE_Y1, -val1, val1};
//	mDebug() << "result1=" << result1;
//	mDebug() << "expect1=" << expect1;
    for(size_t i = 0; i < result1.size(); ++i) {
        //mDebug() << "diff=" << result1.at(i) - expect1.at(i);
        QVERIFY(std::abs(result1.at(i) - expect1.at(i)) < 1e-6);
    }

    Cone cone2("cone2", Pt{0, CONEVERTEX_Y, 0}, Vec{0, 1, 0}, RAD, NEGATIVE);
    auto cone2r = cone2.createReverse();
    Plane plane2("", math::Vector<3>{0, 1, 0}, PLANE_Y2);
    resultPlanes = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, cone2r->boundingPlaneVectors(), plane2.boundingPlaneVectors());
    bb = BoundingBox::fromPlanes(&timeoutFlag, resultPlanes);
    auto result2 = bb.range();
    const double val2 = RAD*(CONEVERTEX_Y - PLANE_Y2);
    decltype(result2) expect2{-val2, val2, PLANE_Y2, CONEVERTEX_Y, -val2, val2};
//	mDebug() << "result2=" << result2;
//	mDebug() << "expect2=" << expect2;
    for(size_t i = 0; i < result1.size(); ++i) {
        QVERIFY(std::abs(result2.at(i) - expect2.at(i)) < 1e-6);
    }


    Cone cone3("cone3", Pt{0, CONEVERTEX_Y, 0}, Vec{0, 1, 0}, RAD, 0);
    auto cone3r = cone3.createReverse();
    resultPlanes = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag,
                                                     BoundingBox::mergePlaneVectorsAnd(&timeoutFlag,
                                                                                       cone3r->boundingPlaneVectors(),
                                                                                       plane1.boundingPlaneVectors()), plane2.boundingPlaneVectors());
    bb = BoundingBox::fromPlanes(&timeoutFlag, resultPlanes);
    const double val3 = std::max(val1, val2);
    const double ymax = std::max(PLANE_Y1, PLANE_Y2), ymin = std::min(PLANE_Y1, PLANE_Y2);
    auto result3 = bb.range();
    decltype(result3) expect3{-val3, val3, ymin, ymax, -val3, val3};
//	mDebug() << "result3=" << result3;
//	mDebug() << "expect3=" << expect3;
    for(size_t i = 0; i < result1.size(); ++i) {
        QVERIFY(std::abs(result3.at(i) - expect3.at(i)) < 1e-6);
    }
}

void BoundingboxTest::testPlane()
{
    using namespace std;
    using Vec = math::Vector<3>;
    const double XPOS1 = 10, XPOS2=-10, YPOS1=20, YPOS2=-20, ZPOS1=30, ZPOS2=-30;
    auto p1 = std::make_shared<Plane>("p1", Vec{-1,  0,  0},  -XPOS1);
    auto p2 = std::make_shared<Plane>("p2", Vec{ 1,  0,  0},   XPOS2);
    auto p3 = std::make_shared<Plane>("p3", Vec{ 0, -1,  0},  -YPOS1);
    auto p4 = std::make_shared<Plane>("p4", Vec{ 0,  1,  0},   YPOS2);
    auto p5 = std::make_shared<Plane>("p5", Vec{ 0,  0, -1},  -ZPOS1);
    auto p6 = std::make_shared<Plane>("p6", Vec{ 0,  0,  1},   ZPOS2);

//    mDebug() << "p1, n=" << p1.normal() << "d=" << p1.distance();
//    mDebug() << "p2, n=" << p2.normal() << "d=" << p2.distance();
//    mDebug() << "p3, n=" << p3.normal() << "d=" << p3.distance();
//    mDebug() << "p4, n=" << p4.normal() << "d=" << p4.distance();
//    mDebug() << "p5, n=" << p5.normal() << "d=" << p5.distance();
//    mDebug() << "p6, n=" << p6.normal() << "d=" << p6.distance();
    vector<shared_ptr<const Plane>> pvec{p1, p2, p3, p4, p5, p6};
    auto bb = BoundingBox::fromPlanes(&timeoutFlag, vector<vector<std::shared_ptr<const Plane>>>{pvec});
//    mDebug() << "bb===" << bb.toInputString();
    auto result1 = bb.range();
    std::array<double, 6> expect1{XPOS2, XPOS1, YPOS2, YPOS1, ZPOS2, ZPOS1};
    QCOMPARE(result1.size(), expect1.size());
    for(std::size_t i = 0; i < result1.size(); ++i) {
//        mDebug() << "i=" << i << "diff=" << result1[i]-expect1[i];
        QVERIFY(std::abs(result1[i]-expect1[i]) < math::EPS);
    }

    // 斜め面によるBB
    math::Matrix<3> rotMat{0.5*std::sqrt(2), 0.5*std::sqrt(2), 0,   -0.5*std::sqrt(2), 0.5*std::sqrt(2), 0,    0, 0, 1};
    math::Matrix<4> matrix = math::Matrix<4>::IDENTITY();
    matrix.setRotationMatrix(rotMat);
    p1->transform(matrix);
    p2->transform(matrix);
    p3->transform(matrix);
    p4->transform(matrix);
//	mDebug() << "p1, n=" << p1.normal() << "d=" << p1.distance();
//	mDebug() << "p2, n=" << p2.normal() << "d=" << p2.distance();
//	mDebug() << "p3, n=" << p3.normal() << "d=" << p3.distance();
//	mDebug() << "p4, n=" << p4.normal() << "d=" << p4.distance();
    bb = BoundingBox::fromPlanes(&timeoutFlag, vector<vector<std::shared_ptr<const Plane>>>{{p1, p2, p3, p4, p5, p6}});
    //mDebug() << "bb=" << bb.toInputString();
    auto result2 = bb.range();
    double val = 15*std::sqrt(2);
    std::array<double, 6> expect2{-val, val, -val, val, ZPOS2, ZPOS1};
    for(size_t i = 0; i < result2.size(); ++i) {
        //mDebug() << "diff=" << result2[i] - expect2[i];
        QVERIFY(std::abs(result2[i] - expect2[i]) < math::EPS);
    }
}





//void BoundingboxTest::testFromPlanes2()
//{
//    // 2葉双曲面のBB
//    // + side
//    std::vector<std::shared_ptr<const Plane>> pVec1 {
//        std::make_shared<Plane>("", Vec{1,         0,         0},         0),
//        std::make_shared<Plane>("", Vec{0,         1,         0},       -10),
//        std::make_shared<Plane>("", Vec{0,        -1,         0},       -10),
//        std::make_shared<Plane>("", Vec{0,         0,         -1},      -10),
//        std::make_shared<Plane>("", Vec{0,         0,         1},       -10),
//        std::make_shared<Plane>("", Vec{0.301511, -0.953463,  0},         0),
//        std::make_shared<Plane>("", Vec{0.301511, +0.953463,  0},         0),
//        std::make_shared<Plane>("", Vec{0.301511,  0,        -0.953463},  0),
//        std::make_shared<Plane>("", Vec{0.301511,  0,        +0.953463},  0),
//    };
//    auto bb1 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec1});
//    mDebug() << "bb1===" << bb1.toInputString();
//    auto result1 = bb1.range();
//    std::array<double,6> expects1{0, BoundingBox::MAX_EXTENT, -10, 10, -10, 10};  // FIXME 33 は不正確だから真面目に計算し直すこと
//    for(size_t i =0; i < expects1.size(); ++i) {
//        QVERIFY(utils::isSameDouble(expects1.at(i), result1.at(i), 1e-4));
//    }


//    // -side
//    std::vector<std::shared_ptr<const Plane>> pVec2 {
//        std::make_shared<Plane>("", Vec{-1,        0,         0},         0),
//        std::make_shared<Plane>("", Vec{0,         1,         0},       -10),
//        std::make_shared<Plane>("", Vec{0,        -1,         0},       -10),
//        std::make_shared<Plane>("", Vec{0,         0,         -1},      -10),
//        std::make_shared<Plane>("", Vec{0,         0,         1},       -10),
//        std::make_shared<Plane>("", Vec{-0.301511, -0.953463,  0},         0),
//        std::make_shared<Plane>("", Vec{-0.301511, +0.953463,  0},         0),
//        std::make_shared<Plane>("", Vec{-0.301511,  0,        -0.953463},  0),
//        std::make_shared<Plane>("", Vec{-0.301511,  0,        +0.953463},  0),
//    };
//    auto bb2 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec2});
//    mDebug() << "bb2===" << bb2.toInputString();
//    auto result2 = bb2.range();
//    std::array<double,6> expects2{-BoundingBox::MAX_EXTENT, 0, -10, 10, -10, 10};  // FIXME 33 は不正確だから真面目に計算し直すこと
//    for(size_t i =0; i < expects2.size(); ++i) {
////        mDebug() << "i===" << i <<"result, expect ===" << result1.at(i) << expects.at(i);
//        QVERIFY(utils::isSameDouble(expects2.at(i), result2.at(i), 1e-4));
//    }


////    // with small numeric err (1e-17)
//    // 倍精度実数でも1e-15くらいの数値誤差は避けられない
//    // 行列演算すると1e-くらいの数値誤差は混入する。
//    double err = 6.12323e-14;
////    double err = 0;
//    std::vector<std::shared_ptr<const Plane>> pVec3 {
//        std::make_shared<Plane>("1", Vec{err,         1,         0},       -10),
//        std::make_shared<Plane>("2", Vec{err,        -1,         0},       -10),
//        std::make_shared<Plane>("3", Vec{err,         0,         -1},      -10),
//        std::make_shared<Plane>("4", Vec{err,         0,         1},       -10),
//        std::make_shared<Plane>("5", Vec{-0.301511, -0.953463,  0},         0),
//        std::make_shared<Plane>("6", Vec{-0.301511, +0.953463,  0},         0),
//        std::make_shared<Plane>("7", Vec{-0.301511,  0,        -0.953463},  0),
//        std::make_shared<Plane>("8", Vec{-0.301511,  0,        +0.953463},  0),
//        std::make_shared<Plane>("9", Vec{-1,        0,         0},         0),
//    };
//    auto bb3 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec3});
//    mDebug() << "bb3===" << bb3.toInputString();
//    auto result3 = bb3.range();
//    std::array<double,6> expects3{-BoundingBox::MAX_EXTENT, 0, -10, 10, -10, 10};  // FIXME 33 は不正確だから真面目に計算し直すこと
//    for(size_t i =0; i < expects3.size(); ++i) {
////        mDebug() << "i===" << i <<"result, expect ===" << result1.at(i) << expects.at(i);
//        QVERIFY(utils::isSameDouble(expects3.at(i), result3.at(i), 1e-4));
//    }
//}




//void BoundingboxTest::testPlaneAt()
//{
//    std::array<double, 6> refRange{-30, -10, -50, -20, -10, 90};
//    BoundingBox bb1(refRange[0],refRange[1],refRange[2],refRange[3],refRange[4],refRange[5]);
//    auto range=bb1.range();
//    for(size_t i = 0; i < range.size(); ++i) {
//        QVERIFY(utils::isSameDouble(range.at(i), refRange.at(i)));
//    }
//    std::vector<Plane> refPlanes{
//        Plane("", Vec{1,0,0}, refRange[0]), Plane("", Vec{-1,0,0}, -refRange[1]),
//        Plane("", Vec{0,1,0}, refRange[2]), Plane("", Vec{0,-1,0}, -refRange[3]),
//        Plane("", Vec{0,0,1}, refRange[4]), Plane("", Vec{0,0,-1}, -refRange[5]),
//    };

//    for(size_t i = 0; i < refPlanes.size(); ++i) {
//        QVERIFY(geom::Plane::isSamePlane(refPlanes[i], bb1.planeAt(i)));
//    }
//}

//bool ptCompare(const Pt &pt1, const Pt &pt2) {return pt1.x() < pt2.x();}

//void BoundingboxTest::testIntersectionPoints1()
//{
//    Plane pl1("", Vec{0,0,1}, 0, false);
//    BoundingBox bb1(10, 20, -10, 10, -20, 20);
//    std::vector<Pt> resPts1 = geom::bb::getIntersectionPoints(bb1, pl1);
//    std::sort(resPts1.begin(), resPts1.end(), ptCompare);
////    mDebug() << "resPts1===" <<resPts1;
//    std::vector<Pt> refPts1{Pt{10, -10, 0}, Pt{10,  10, 0}, Pt{20, -10, 0}, Pt{20,  10, 0}};
//    std::sort(refPts1.begin(), refPts1.end(), ptCompare);
////    mDebug() << "refPts1===" << refPts1;
//    QVERIFY(resPts1.size() == refPts1.size());
//    for(size_t i = 0; i < resPts1.size(); ++i) {
//        QVERIFY(math::isSamePoint(resPts1.at(i), refPts1.at(i), Pt::delta()));
//    }

//    Plane pl2("", Vec{1,0,1}, Pt{0,0,-10}, false);
////    mDebug() << "pl2===" << pl2.toString();
//    BoundingBox bb2(-30, -10, -50, -20, -10, 90);
////    mDebug() << "bb2===" << bb2.toInputString();
//    std::vector<Pt> resPts2 = geom::bb::getIntersectionPoints(bb2, pl2);
//    std::sort(resPts2.begin(), resPts2.end(), ptCompare);
////    mDebug() << "resPts2===" <<resPts2;
//    std::vector<Pt> refPts2{Pt{-10, -50, 0}, Pt{-10, -20, 0}, Pt{-30, -50, 20}, Pt{-30, -20, 20}};
//    std::sort(refPts2.begin(), refPts2.end(), ptCompare);
////    mDebug() << "refPts2===" << refPts2;
//    QVERIFY(resPts2.size() == refPts2.size());
//    for(size_t i = 0; i < resPts2.size(); ++i) {
//        QVERIFY(math::isSamePoint(resPts2.at(i), refPts2.at(i), 100*Pt::delta()));
//    }
//}





//void BoundingboxTest::testFromPlanes1()
//{
//    // 三角柱（側面が１つ無限遠まで開放）
//    std::vector<std::shared_ptr<const Plane>> pVec1 {
//        std::make_shared<const Plane>("p0", Vec{-1,  -2,   0},  Pt{6,0,0}),
//        std::make_shared<const Plane>("p1", Vec{ 1,  -1,   0},  5),
//        std::make_shared<const Plane>("p2", Vec{-2,   1,   0}, -4),
//        std::make_shared<const Plane>("p3", Vec{ 0,   0,   1},  0),
//        std::make_shared<const Plane>("p4", Vec{ 0,   0,  -1},  -14)
//    };
//    auto bb1 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec1});
//    mDebug() << "bb1===" << bb1.toInputString();
//    auto result1 = bb1.range();
//    auto expect1 = std::array<double, 6>{-BoundingBox::MAX_EXTENT, -1, -BoundingBox::MAX_EXTENT, -6, 0, 14};
//    QVERIFY(bb1.isUniversal(false));
//    for(size_t i =0; i < expect1.size(); ++i) {
//        //mDebug() << "i===" << i << result1.at(i) << expect1.at(i);
//        QVERIFY(utils::isSameDouble(expect1.at(i), result1.at(i)));
//    }
//}

//void BoundingboxTest::testFromPlanes()
//{
//    // simple axis alined cube
//    std::vector<std::shared_ptr<const Plane>> pVec1 {
//        std::make_shared<const Plane>("", Vec{ 1,  0,   0},  -12),
//        std::make_shared<const Plane>("", Vec{-1,  0,   0},  -10),
//        std::make_shared<const Plane>("", Vec{ 0,  1,   0},  -14),
//        std::make_shared<const Plane>("", Vec{ 0, -1,   0},  -10),
//        std::make_shared<const Plane>("", Vec{ 0,  0,   1},  -14),
//        std::make_shared<const Plane>("", Vec{ 0,  0,  -1},  -10),
//    };

//    auto bb1 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec1});
//    auto result1 = bb1.range();
//    QVERIFY(!bb1.isUniversal(false));
//    std::array<double,6> expects1{-12, 10, -14, 10, -14,10};  //
//    for(size_t i =0; i < expects1.size(); ++i) {
//        QVERIFY(utils::isSameDouble(expects1.at(i), result1.at(i)));
//    }

//    // Non-axis-aligned case
//    std::vector<std::shared_ptr<const Plane>> pVec2 {
//                std::make_shared<const Plane>("", Vec{ 2,  -1,   0},  Pt{0,  2, 0}),
//                std::make_shared<const Plane>("", Vec{-1,   1,   0},  Pt{2,  0, 0}),
//                std::make_shared<const Plane>("", Vec{ 1,   1,   0},  Pt{0, -4, 0}),
//                std::make_shared<const Plane>("", Vec{-1,  -1,   0},  Pt{2, 0, 0}),
//                std::make_shared<const Plane>("", Vec{ 0,  0,   1},  -10),
//                std::make_shared<const Plane>("", Vec{ 0,  0,  -1},  -10),
//    };
//    auto bb2 = BoundingBox::fromPlanes(nullptr, std::vector<std::vector<std::shared_ptr<const Plane>>>{pVec2});
////    mDebug() << "bb2===" << bb2.toInputString();
//    auto result2 = bb2.range();
//    QVERIFY(!bb2.isUniversal(false));
//    std::array<double,6> expects2{-2, 2, -3, 2, -10,10};  //
//    for(size_t i =0; i < expects2.size(); ++i) {
////        mDebug() << "expect,result===" << expects2.at(i) << result2.at(i);
//        QVERIFY(utils::isSameDouble(expects2.at(i), result2.at(i)));
//    }
//}

//void BoundingboxTest::testTorus()
//{
//    double XPOS = 10;
//    Pt center{XPOS, 0, 0};
//    Vec axis{1, 0, 0};
//    double R = 10, a=1, b=2;
//    Torus tor1("testTorus", center, axis, R, a, b);
//    auto torR = tor1.createReverse();
//    auto planeVectors = torR->boundingPlaneVectors();

//    auto bb = geom::BoundingBox::fromPlanes(&timeoutFlag, planeVectors);
//    auto result1 = bb.range();
//    std::array<double, 6> expects{-a + XPOS, a + XPOS, -R-b, R+b, -R-b, R+b};
//    for(size_t i =0; i < expects.size(); ++i) {
//        //mDebug() << "i===" << i << result1.at(i) << expects.at(i);
//        QVERIFY(utils::isSameDouble(expects.at(i), result1.at(i)));
//    }
//}





//void BoundingboxTest::testCylinder()
//{
//    const double rad = std::sqrt(5);
//    Cylinder cyl1("cyl1", Pt{2, 2, 0}, Vec{2, 1, 0}.normalized(), rad);
//    auto cylr1 = cyl1.createReverse();
//    const double X0 = -1, X1 = 5;
//    Plane px0("px0", Vec{1, 0, 0}, X0);
//    Plane px1("px1", Vec{-1, 0, 0}, -X1);
//    auto planeVecs = cylr1->boundingPlaneVectors();
//    planeVecs = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, planeVecs, px0.boundingPlaneVectors());
//    planeVecs = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, planeVecs, px1.boundingPlaneVectors());
//    auto bb = BoundingBox::fromPlanes(&timeoutFlag, planeVecs);
//    auto result1 = bb.range();
//    decltype(result1) expect1{X0, X1, -2, 6, -std::sqrt(5), std::sqrt(5)};
////    mDebug() << "result1=" << result1;
////    mDebug() << "expect1=" << expect1;
//    for(size_t i = 0; i < result1.size(); ++i) {
////        mDebug() << "diff=" << result1.at(i) - expect1.at(i);
//        QVERIFY(std::abs(result1.at(i) - expect1.at(i)) < 1e-6);
//    }
//}



//void BoundingboxTest::testCone()
//{
//    double RAD = std::sqrt(3.0)/3.0;
//    int POSITIVE=2, NEGATIVE=-5;
//    // surface名、 頂点、 頂点から底面方向への方向ベクトル、頂点から単位長さ動いた位置での半径、 正負どちらのシートか
//    const double CONEVERTEX_Y = 5, PLANE_Y1 = 20, PLANE_Y2 = -20;
//    // 単一シートからのBB作成
//    Cone cone1("cone1", Pt{0, CONEVERTEX_Y, 0}, Vec{0, 1, 0}, RAD, POSITIVE);
//    auto cone1r = cone1.createReverse();
//    auto conePlaneVectors = cone1r->boundingPlaneVectors();

//    Plane plane1("p1", math::Vector<3>{0, -1, 0}, -PLANE_Y1);
////    mDebug() << "plane=" << plane1.toString();
//    auto planePlaneVectors = plane1.boundingPlaneVectors();

//    auto resultPlanes = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, conePlaneVectors, planePlaneVectors);
//    auto bb = BoundingBox::fromPlanes(&timeoutFlag, resultPlanes);
//    auto result1 = bb.range();
//    const double val1 = RAD*(PLANE_Y1 - CONEVERTEX_Y);
//    decltype(result1) expect1{-val1, val1, CONEVERTEX_Y, PLANE_Y1, -val1, val1};
////	mDebug() << "result1=" << result1;
////	mDebug() << "expect1=" << expect1;
//    for(size_t i = 0; i < result1.size(); ++i) {
//        //mDebug() << "diff=" << result1.at(i) - expect1.at(i);
//        QVERIFY(std::abs(result1.at(i) - expect1.at(i)) < 1e-6);
//    }

//    Cone cone2("cone2", Pt{0, CONEVERTEX_Y, 0}, Vec{0, 1, 0}, RAD, NEGATIVE);
//    auto cone2r = cone2.createReverse();
//    Plane plane2("", math::Vector<3>{0, 1, 0}, PLANE_Y2);
//    resultPlanes = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag, cone2r->boundingPlaneVectors(), plane2.boundingPlaneVectors());
//    bb = BoundingBox::fromPlanes(&timeoutFlag, resultPlanes);
//    auto result2 = bb.range();
//    const double val2 = RAD*(CONEVERTEX_Y - PLANE_Y2);
//    decltype(result2) expect2{-val2, val2, PLANE_Y2, CONEVERTEX_Y, -val2, val2};
////	mDebug() << "result2=" << result2;
////	mDebug() << "expect2=" << expect2;
//    for(size_t i = 0; i < result1.size(); ++i) {
//        QVERIFY(std::abs(result2.at(i) - expect2.at(i)) < 1e-6);
//    }


//    Cone cone3("cone3", Pt{0, CONEVERTEX_Y, 0}, Vec{0, 1, 0}, RAD, 0);
//    auto cone3r = cone3.createReverse();
//    resultPlanes = BoundingBox::mergePlaneVectorsAnd(&timeoutFlag,
//                                                     BoundingBox::mergePlaneVectorsAnd(&timeoutFlag,
//                                                                                       cone3r->boundingPlaneVectors(),
//                                                                                       plane1.boundingPlaneVectors()), plane2.boundingPlaneVectors());
//    bb = BoundingBox::fromPlanes(&timeoutFlag, resultPlanes);
//    const double val3 = std::max(val1, val2);
//    const double ymax = std::max(PLANE_Y1, PLANE_Y2), ymin = std::min(PLANE_Y1, PLANE_Y2);
//    auto result3 = bb.range();
//    decltype(result3) expect3{-val3, val3, ymin, ymax, -val3, val3};
////	mDebug() << "result3=" << result3;
////	mDebug() << "expect3=" << expect3;
//    for(size_t i = 0; i < result1.size(); ++i) {
//        QVERIFY(std::abs(result3.at(i) - expect3.at(i)) < 1e-6);
//    }
//}

//void BoundingboxTest::testPlane()
//{
//    using namespace std;
//    using Vec = math::Vector<3>;
//    const double XPOS1 = 10, XPOS2=-10, YPOS1=20, YPOS2=-20, ZPOS1=30, ZPOS2=-30;
//    auto p1 = std::make_shared<Plane>("p1", Vec{-1,  0,  0},  -XPOS1);
//    auto p2 = std::make_shared<Plane>("p2", Vec{ 1,  0,  0},   XPOS2);
//    auto p3 = std::make_shared<Plane>("p3", Vec{ 0, -1,  0},  -YPOS1);
//    auto p4 = std::make_shared<Plane>("p4", Vec{ 0,  1,  0},   YPOS2);
//    auto p5 = std::make_shared<Plane>("p5", Vec{ 0,  0, -1},  -ZPOS1);
//    auto p6 = std::make_shared<Plane>("p6", Vec{ 0,  0,  1},   ZPOS2);

////    mDebug() << "p1, n=" << p1.normal() << "d=" << p1.distance();
////    mDebug() << "p2, n=" << p2.normal() << "d=" << p2.distance();
////    mDebug() << "p3, n=" << p3.normal() << "d=" << p3.distance();
////    mDebug() << "p4, n=" << p4.normal() << "d=" << p4.distance();
////    mDebug() << "p5, n=" << p5.normal() << "d=" << p5.distance();
////    mDebug() << "p6, n=" << p6.normal() << "d=" << p6.distance();
//    vector<shared_ptr<const Plane>> pvec{p1, p2, p3, p4, p5, p6};
//    auto bb = BoundingBox::fromPlanes(&timeoutFlag, vector<vector<std::shared_ptr<const Plane>>>{pvec});
////    mDebug() << "bb===" << bb.toInputString();
//    auto result1 = bb.range();
//    std::array<double, 6> expect1{XPOS2, XPOS1, YPOS2, YPOS1, ZPOS2, ZPOS1};
//    QCOMPARE(result1.size(), expect1.size());
//    for(std::size_t i = 0; i < result1.size(); ++i) {
////        mDebug() << "i=" << i << "diff=" << result1[i]-expect1[i];
//        QVERIFY(std::abs(result1[i]-expect1[i]) < math::EPS);
//    }

//    // 斜め面によるBB
//    math::Matrix<3> rotMat{0.5*std::sqrt(2), 0.5*std::sqrt(2), 0,   -0.5*std::sqrt(2), 0.5*std::sqrt(2), 0,    0, 0, 1};
//    math::Matrix<4> matrix = math::Matrix<4>::IDENTITY();
//    matrix.setRotationMatrix(rotMat);
//    p1->transform(matrix);
//    p2->transform(matrix);
//    p3->transform(matrix);
//    p4->transform(matrix);
////	mDebug() << "p1, n=" << p1.normal() << "d=" << p1.distance();
////	mDebug() << "p2, n=" << p2.normal() << "d=" << p2.distance();
////	mDebug() << "p3, n=" << p3.normal() << "d=" << p3.distance();
////	mDebug() << "p4, n=" << p4.normal() << "d=" << p4.distance();
//    bb = BoundingBox::fromPlanes(&timeoutFlag, vector<vector<std::shared_ptr<const Plane>>>{{p1, p2, p3, p4, p5, p6}});
//    //mDebug() << "bb=" << bb.toInputString();
//    auto result2 = bb.range();
//    double val = 15*std::sqrt(2);
//    std::array<double, 6> expect2{-val, val, -val, val, ZPOS2, ZPOS1};
//    for(size_t i = 0; i < result2.size(); ++i) {
//        //mDebug() << "diff=" << result2[i] - expect2[i];
//        QVERIFY(std::abs(result2[i] - expect2[i]) < math::EPS);
//    }
//}

QTEST_APPLESS_MAIN(BoundingboxTest)

#include "tst_boundingboxtest.moc"
