/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QString>
#include <QtTest>

#include <vector>

#include "core/math/nvector.hpp"
#include "core/math/nmatrix.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/cell/track.hpp"
#include "core/utils/message.hpp"
#include "core/utils/numeric_utils.hpp"


using namespace geom;
using namespace math;

class PlaneTest : public QObject
{
	Q_OBJECT

public:
	PlaneTest();

private Q_SLOTS:
//    void testEquivalent();
    void testTrack();
    void testExtra();
    void testIntersectionLine();

    void testForward();
    void testTransform();
    void testIntersectionDistance();
    void testIntersectionFrontBack();
    void testCase1();
    void testBB1();

};

using Vec = Vector<3>;
using Pt = math::Point;
using BB = geom::BoundingBox;

PlaneTest::PlaneTest() {;}

void PlaneTest::testTrack()
{
    Plane p1("test1", Vec{1, 0, 0}, 11);  // x=11平面
    // 面の外側
    Track track1 = p1.getTrack(Pt{-10, 22, 33}, Vec{1,0,0});
    Track expected1(Pt{-10, 22, 33}, Vec{1,0,0}, Track::segvec_type{Track::Segment(21, math::MAX_LENGTH,  Track::INVALID_ID)});
    QVERIFY(Track::isSameTrack(track1, expected1));
    // 面の内側
    auto track2 = p1.getTrack(Pt{20, 22, 33}, Vec{1,0,0});
    Track expected2(Pt{20, 22, 33}, Vec{1,0,0}, Track::segvec_type{Track::Segment(-9, math::MAX_LENGTH,  Track::INVALID_ID)});
    QVERIFY(Track::isSameTrack(track2, expected2));
    // 斜め
    auto track3 = p1.getTrack(Pt{0, 22, 33}, (Vec{1,1,0}).normalized());
    Track expected3(Pt{0, 22, 33}, (Vec{1,1,0}).normalized(), Track::segvec_type{Track::Segment(11*std::sqrt(2), math::MAX_LENGTH,  Track::INVALID_ID)});
    QVERIFY(Track::isSameTrack(track3, expected3));
    // 平行
    QVERIFY(Track::isSameTrack(p1.getTrack(Pt{-10, 22, 33}, Vec{0,0,1}), Track()));
    auto track4 = p1.getTrack(Pt{20, 22, 33}, Vec{0,0,1});
    Track expected4(Pt{20, 22, 33}, Vec{0,0,1}, Track::segvec_type{Track::Segment(-math::MAX_LENGTH, math::MAX_LENGTH,  Track::INVALID_ID)});
    QVERIFY(Track::isSameTrack(track4, expected4));

    auto normal = Vec{1,2,0};
    double d = -10;
    Plane p2("test2", normal, d);
    Track track5 = p2.getTrack(Pt{-55, 0, 0}, Vec{1,0,0});
    QVERIFY(Track::isSameTrack(track5, Track(Pt{-55, 0, 0}, Vec{1,0,0}, Track::segvec_type{Track::Segment(-(-55-d), +math::MAX_LENGTH, Track::INVALID_ID)})));
}

void PlaneTest::testExtra()
{
    Line line(Pt{-1, -1, 0}, Vec{0,0,1});
    Plane pl("", Vec{0,0,1}, -1);
    auto pt = Plane::intersection(pl, line);
    auto expect = Pt{-1, -1, -1};
    QVERIFY(math::isSamePoint(pt, expect));
}

//void PlaneTest::testEquivalent()
//{
//    // PEND この挙動は保留。今の実装ではコンストラクタ第一引数は法線ベクトルではなく
//    // 第一引数＊第２引数が面上の点となるようにしている。これは大変更になる可能性がある。
//    auto pl1 = std::make_shared<const Plane>("p2", Vec{-0.5,   1,   0}, -10);
//    auto pl2 = std::make_shared<const Plane>("p2", Vec{-1,   2,   0}, -10);
//    mDebug() << "distanc1, distance2===" << pl1->distance() << pl2->distance();
//    QVERIFY(math::isSamePoint(pl1->normal(), pl2->normal()));
//    QVERIFY(utils::isSameDouble(pl1->distance(), pl2->distance()));
//    QVERIFY(geom::Plane::isSamePlane(pl1, pl2));
//}

void PlaneTest::testIntersectionLine()
{
    Plane p1("test1", Vec{1, 0, 0}, 0);  // 原点x平面
    Plane p2("test2", Vec{0, 1, 0}, 0);  // 原点y平面
    // 交線がz方向のケース
    auto line1 = Plane::intersection(p1, p2);
//    mDebug() << "line1===" << line1;
    QVERIFY(geom::Line::isSame(line1, geom::Line(Pt::ORIGIN(), Vec{0,0,1})));
    Plane p3("pl3", Vec{1,0,0}, 20);  // x＝20位置のx平面
    auto line2 = Plane::intersection(p3, p2);
    QVERIFY(geom::Line::isSame(line2, geom::Line(Pt{20,0,0}, Vec{0,0,1})));
    Plane p4("pl4", Vec{1,0,0}, -20);  // x＝-20位置のx平面
    auto line3 = Plane::intersection(p4, p2);
    QVERIFY(geom::Line::isSame(line3, geom::Line(Pt{-20,0,0}, Vec{0,0,1})));
    Plane p5("pl5", Vec{-1,0,0}, -20);  // x＝+20位置のx平面
    auto line4 = Plane::intersection(p5, p2);
    QVERIFY(geom::Line::isSame(line4, geom::Line(Pt{20,0,0}, Vec{0,0,1})));
    Plane p6("pl6", Vec{0,1,0}, -20);  // y＝-20位置のx平面
    auto line5 = Plane::intersection(p5, p6);
    QVERIFY(geom::Line::isSame(line5, geom::Line(Pt{20,-20,0}, Vec{0,0,1})));
    auto line6 = Plane::intersection(Plane("", (Vec{1,1,0}).normalized(), 10), Plane("", Vec{1, 0, 0}, 20));
    QVERIFY(Line::isSame(line6, Line(Pt{20, -20+10*std::sqrt(2.0), 0}, Vec{0,0,1})));

    // 交線がy方向のケース
    auto line7 = Plane::intersection(Plane("", (Vec{1,0,1}).normalized(), 10), Plane("", Vec{1, 0, 0}, 20));
    QVERIFY(Line::isSame(line7, Line(Pt{20, 0, -20+10*std::sqrt(2.0)}, Vec{0,1,0})));

    // 交線がx方向のケース
    auto line8 = Plane::intersection(Plane("", (Vec{0,1,1}).normalized(), 10), Plane("", Vec{0, 1, 0}, 20));
    QVERIFY(Line::isSame(line8, Line(Pt{0, 20, -20+10*std::sqrt(2.0)}, Vec{1, 0,0})));



    // 交線が任意の方向
    auto plane1 = Plane("", Vec{1, -2, -1}, 8);
    auto plane2 = Plane("", Vec{4, 1, -2}, 5);
    auto resultLine1 = Plane::intersection(plane1, plane2);
    auto expectedLine1 = Line(Pt{2, -3, 0}, Vec{5,-2,9}.normalized());
//    mDebug() << "result   ===" << resultLine1;
//    mDebug() << "expected ===" << expectedLine1;
    QVERIFY(Line::isSame(resultLine1, expectedLine1));

    auto plane3 = Plane("", Vec{1, -2, 1}, 3);
    auto plane4 = Plane("", Vec{3, -2, 1}, 7);
    auto resultLine2 = Plane::intersection(plane3, plane4);
    auto expectedLine2 = Line(Pt{2, -0.5, 0}, Vec{0,2,4}.normalized());
//    mDebug() << "result   ===" << resultLine2;
//    mDebug() << "expected ===" << expectedLine2;
    QVERIFY(Line::isSame(resultLine2, expectedLine2));

    auto plane5 = Plane("", Vec{1, -1, -1}, 2);
    auto plane6 = Plane("", Vec{2, 1, -1}, 5);
    auto resultLine3 = Plane::intersection(plane5, plane6);
    auto expectedLine3 = Line(Pt{0, 1.5, -3.5}, Vec{2,-1,3}.normalized());
//    mDebug() << "result   ===" << resultLine3;
//    mDebug() << "expected ===" << expectedLine3;
    QVERIFY(Line::isSame(resultLine3, expectedLine3));

    // 適当に回転させた平面の交線
    auto v1 = Vec{1,1,1}.normalized(), v2 = Vec{-1, 1, -1}.normalized();
    auto rot = math::Matrix<3>::fromRowVectors({v1, v2, math::crossProd(v1, v2).normalized()});
    auto trans = Vec{10, 20, -5};
    auto mat = math::createAffineMatrix(rot, trans);
    auto p11 = p1;
    auto p12 = p2;
    p11.transform(mat);
    p12.transform(mat);
    auto line11 = Plane::intersection(p11, p12);
    line11.transform(mat.inverse());
    QVERIFY(Line::isSame(line11, line1));
}



void PlaneTest::testForward()
{
    // 表面から。
    Plane p1("test1", Vec{1, 0, 0}, 20);
    QVERIFY(p1.isForward(Point{25, 0, 0}));
    QVERIFY(p1.isForward(Point{25, 25, 0}));
    QVERIFY(!p1.isForward(-1*Point{25, 25, 0}));

    auto p1r = p1.createReverse();
    QVERIFY(!p1r->isForward(Point{25, 0, 0}));
    QVERIFY(!p1r->isForward(Point{25, 25, 0}));
    QVERIFY(p1r->isForward(-1*Point{25, 25, 0}));

}

void PlaneTest::testBB1()
{
    Plane p1("test1", Vec{1, 0, 0}, 5);
    BB bb1 = p1.generateBoundingBox();
    BB expect1(5, BB::MAX_EXTENT, -BB::MAX_EXTENT, BB::MAX_EXTENT, -BB::MAX_EXTENT, BB::MAX_EXTENT );
//    mDebug() << "bb1===" << bb1.toInputString();
    QVERIFY(isSameBB(bb1, expect1));
    auto p1r = p1.createReverse();
    BB bb1r = p1r->generateBoundingBox();
    BB expect1r(-BB::MAX_EXTENT, 5, -BB::MAX_EXTENT, BB::MAX_EXTENT, -BB::MAX_EXTENT, BB::MAX_EXTENT );
//    mDebug() << "bb1r===" << bb1r.toInputString();

    QVERIFY(isSameBB(bb1r, expect1r));

//    mDebug() << "p1 ===" << p1.toString();
//    mDebug() << "p1r===" << p1r->toString();

}

void PlaneTest::testTransform()
{
    Plane p1("test1", Vec{0, 0, 1}, 15);
    Matrix<3> rot{1, 0, 1,   0, 1, 0,   -1, 0, 1};
    Matrix<3>::orthonormalize(&rot);
    Vector<3> vec{15, 0, 0};
    Matrix<4> matrix = Matrix<4>::IDENTITY();
    matrix.setRotationMatrix(rot);
    matrix.setTranslationVector(vec);
//    mDebug() << "matrix=" << matrix;
//    mDebug() << "before plane1 =" << p1.toString();
    p1.transform(matrix);
//    mDebug() << "after plane1 =" << p1.toString();

    math::Vector<3> normal2 = Vec{1,0,0};
    const double DIST2 = 400;
    Plane pl2("test2", normal2, 0);
    auto mat2 = math::Matrix<4>::IDENTITY();
    mat2.setTranslationVector(math::Vector<3>{DIST2, 0, 0});
    pl2.transform(mat2);
    QVERIFY(isSamePoint(pl2.normal(), normal2));
    QVERIFY(utils::isSameDouble(pl2.distance(), DIST2));
}

void PlaneTest::testIntersectionDistance()
{
    using Vec = math::Vector<3>;

    Plane p1("test1", Vec{ 1, 0, 0},  10);  // 法線 1 0 0 d=10
    Plane p2("test2", Vec{-1, 0, 0},  10);  // 法線-1 0 0 d=10
    Plane p3("test3", Vec{ 1, 0, 0}, -10);  // 法線 1 0 0 d=-10
    Plane p4("test4", Vec{-1, 0, 0}, -10);  // 法線-1 0 0 d=-10
//	mDebug() << "test1 normal=" << p1.normal() << "d=" << p1.distance();
//	mDebug() << "test2 normal=" << p2.normal() << "d=" << p2.distance();
//	mDebug() << "test3 normal=" << p3.normal() << "d=" << p3.distance();
//	mDebug() << "test4 normal=" << p4.normal() << "d=" << p4.distance();
    auto result1 = p1.getIntersection(math::Point{-999, 0, 0}, Vec{1, 0, 0});
    auto result2 = p2.getIntersection(math::Point{-999, 0, 0}, Vec{1, 0, 0});
    auto result3 = p3.getIntersection(math::Point{-999, 0, 0}, Vec{1, 0, 0});
    auto result4 = p4.getIntersection(math::Point{-999, 0, 0}, Vec{1, 0, 0});
    /*
     * normalとdistanceについて。
     * 面の位置はnormal*distanceに存在すると扱う。
     * 即ち
     * Plane(Vec{1, 0, 0}, Point{10, 0, 0})と
     * Plane(Vec{-1, 0, 0}, Point{-10, 0, 0})は
     * 同じ位置に存在し、法線が逆向きとなる。
     *
     */
    QVERIFY(math::isSamePoint(result1, math::Point{10, 0, 0}));
    QVERIFY(math::isSamePoint(result2, math::Point{-10, 0, 0}));
    QVERIFY(math::isSamePoint(result3, math::Point{-10, 0, 0}));
    QVERIFY(math::isSamePoint(result4, math::Point{10, 0, 0}));

}

void PlaneTest::testIntersectionFrontBack()
{
    using dvec = std::vector<double>;
    const double XPOS1 = 10, XPOS2 = -20;
    std::shared_ptr<Plane> p1  = Plane::createPlane("p1",  dvec{XPOS1},  nullptr, Plane::TYPE::PX, false);
    std::shared_ptr<Plane> p1r = Plane::createPlane("-p1", dvec{XPOS1},  nullptr, Plane::TYPE::PX, false);
    std::shared_ptr<Plane> p2  = Plane::createPlane("p2",  dvec{XPOS2}, nullptr, Plane::TYPE::PX, false);
    std::shared_ptr<Plane> p2r = Plane::createPlane("-p2", dvec{XPOS2}, nullptr, Plane::TYPE::PX, false);
    math::Point result1 = p1->getIntersection(math::Point{-100, 0, 0}, math::Vector<3>{ 1, 0, 0});
    math::Point result2 = p1->getIntersection(math::Point{ 100, 0, 0}, math::Vector<3>{-1, 0, 0});
    math::Point result3 = p1r->getIntersection(math::Point{-100, 0, 0}, math::Vector<3>{ 1, 0, 0});
    math::Point result4 = p1r->getIntersection(math::Point{ 100, 0, 0}, math::Vector<3>{-1, 0, 0});
    math::Point result5 = p2->getIntersection(math::Point{-100, 0, 0}, math::Vector<3>{ 1, 0, 0});
    math::Point result6 = p2->getIntersection(math::Point{ 100, 0, 0}, math::Vector<3>{-1, 0, 0});
    math::Point result7 = p2r->getIntersection(math::Point{-100, 0, 0}, math::Vector<3>{ 1, 0, 0});
    math::Point result8 = p2r->getIntersection(math::Point{ 100, 0, 0}, math::Vector<3>{-1, 0, 0});

    math::Point expect1{XPOS1, 0, 0}, expect2{XPOS2, 0, 0};
    QVERIFY(math::isSamePoint(result1, expect1));
    QVERIFY(math::isSamePoint(result2, expect1));
    QVERIFY(math::isSamePoint(result3, expect1));
    QVERIFY(math::isSamePoint(result4, expect1));
    QVERIFY(math::isSamePoint(result5, expect2));
    QVERIFY(math::isSamePoint(result6, expect2));
    QVERIFY(math::isSamePoint(result7, expect2));
    QVERIFY(math::isSamePoint(result8, expect2));
}

void PlaneTest::testCase1()
{
    using namespace std;
    using Vec = math::Vector<3>;
    Plane p1("p1", Vec{-1,  0,  0}, -10);
    Plane p2("p2", Vec{ 1,  0,  0}, -10);
    Plane p3("p3", Vec{ 0, -1,  0}, -10);
    Plane p4("p4", Vec{ 0,  1,  0}, -10);
    Plane p5("p5", Vec{ 0,  0, -1}, -10);
    Plane p6("p6", Vec{ 0,  0,  1}, -10);
    Plane px0("px0", Vec{ 1,  0, 0}, 0);
    Plane py0("py0", Vec{ 0,  1, 0}, 0);
    Plane pz0("pz0", Vec{ 0,  0, 1}, 0);

//	mDebug() << p1.toString();
//	mDebug() << p2.toString();
//	mDebug() << p3.toString();
//	mDebug() << p4.toString();
//	mDebug() << p5.toString();
//	mDebug() << p6.toString();
//	mDebug() << px0.toString();
//	mDebug() << py0.toString();
//	mDebug() << pz0.toString();

//	auto result1 = Plane::intersection(p1, py0, pz0);
//	math::Point expect1{10, 0, 0};
////	mDebug() << "result1=" << result1;
////	mDebug() << "expect1=" << expect1;
//	QVERIFY(math::isSamePoint(result1, expect1));

//	auto result2 = Plane::intersection(p2, py0, pz0);
//	math::Point expect2{-10, 0, 0};
////	mDebug() << "result2=" << result2;
////	mDebug() << "expect2=" << expect2;
//	QVERIFY(math::isSamePoint(result2, expect2));


    math::Matrix<3> rotMat{0.5*std::sqrt(2), 0.5*std::sqrt(2), 0,
                          -0.5*std::sqrt(2), 0.5*std::sqrt(2), 0,
                          0,                 0,                1};
    math::Matrix<4> matrix = math::Matrix<4>::IDENTITY();
    matrix.setRotationMatrix(rotMat);
    p1.transform(matrix);
    p2.transform(matrix);
//    mDebug() << p1.toString();
//    mDebug() << p2.toString();
//    mDebug() << py0.toString();

    auto result3 = Plane::intersection(p1, py0, pz0);
    math::Point expect3{10*std::sqrt(2.0), 0, 0};
//    mDebug() << "result3=" << result3;
//    mDebug() << "expect3=" << expect3;
    QVERIFY(math::isSamePoint(result3, expect3));

    auto result4 = Plane::intersection(p2, py0, pz0);
    math::Point expect4{-10*std::sqrt(2.0), 0, 0};
//    mDebug() << "result4=" << result4;
    QVERIFY(math::isSamePoint(result4, expect4));


}



QTEST_APPLESS_MAIN(PlaneTest)

#include "tst_planetest.moc"
