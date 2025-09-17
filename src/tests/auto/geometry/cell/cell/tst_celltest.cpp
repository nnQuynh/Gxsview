/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */

#include <memory>

#include <QString>
#include <QtTest>

#define DEFINE_GLOBAL_
#include "core/globals.hpp"
#include "core/formula/logical/lpolynomial.hpp"
#include "core/geometry/cell/cell.hpp"
#include "core/geometry/surf_utils.hpp"
#include "core/geometry/surface/sphere.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/geometry/surface/quadric.hpp"
#include "core/geometry/surface/quadricbs/bs_ellipsoid.hpp"
#include "core/utils/message.hpp"
#include "core/geometry/cell/track.hpp"

using namespace geom;
using namespace math;

using Pt = math::Point;
using Vec3 = math::Vector<3>;

class Cell_testTest : public QObject
{
	Q_OBJECT

public:
	Cell_testTest();
private:
    std::shared_ptr<Surface::map_type> smap;  // globalなsurfacemapを作成

private Q_SLOTS:
    void testComplexTracks();
//    void testTracks();
//    void testCase1();
//    void testCase2();
};

Cell_testTest::Cell_testTest()
{
    global::mainThreadID = std::this_thread::get_id();
    // surfaceの作成
    std::shared_ptr<Surface> s1 = std::make_shared<Sphere>("s1", Point{0, 0, 0}, 20);          // id=1
    std::shared_ptr<Surface> s2 = std::make_shared<Sphere>("s2", Point{10, 0, 0}, 20);         // id = 2
    std::shared_ptr<Surface> s3 = std::make_shared<Sphere>("s3", Point{-10, 0, 0}, 20);        // id = 3
    std::shared_ptr<Surface> pzm10 = std::make_shared<Plane>("pzm10", Vector<3>{0, 0, 1}, -5); // id = 4

    std::shared_ptr<Surface> sp1 = std::make_shared<Sphere>("1", Point{0, 0, 0}, 15);        // id = 3
    std::shared_ptr<Surface> p91 = std::make_shared<Plane>("91", Vec3{1, 0, 0}, 10);        // id =
    std::shared_ptr<Surface> p93 = std::make_shared<Plane>("93", Vec3{0, 1, 0}, 0);        // id =
    std::shared_ptr<Surface> s999 = std::make_shared<Sphere>("9999", Point{0, 0, 0}, 1000);        // id = 3


    const double X=1, radius = 4;
    const std::vector<double> params{1, 1, 1, 0, 0, 0, -radius*radius, X, 0, 0};
    std::shared_ptr<Surface> sq1 = Quadric::createQuadric("sq1", params, nullptr, Quadric::MNEMONIC_TYPE::SQ, false);

    smap = std::make_shared<Surface::map_type>();
    mDebug() << s1->getID() << s2->getID() << s3->getID() << pzm10->getID();
    // map_type は std::unordered_map<name_type, std::shared_ptr<Surface>>
    smap->registerSurface(s1->getID(), s1);
    smap->registerSurface(s2->getID(), s2);
    smap->registerSurface(s3->getID(), s3);
    smap->registerSurface(pzm10->getID(), pzm10);
    smap->registerSurface(sq1->getID(), sq1);
    smap->registerSurface(sp1->getID(), sp1);
    smap->registerSurface(p91->getID(), p91);
    smap->registerSurface(p93->getID(), p93);
    smap->registerSurface(s999->getID(), s999);

    /*
     * -sを+sと表裏逆の別surfaceとして扱う場合、
     * cell定義に-sが使われていた場合隣接surfaceには
     * "-s"だけでなく"s"も自動的に生成してsurfaceマップに加える必要がある。
     * メモリ使用量は増えるが仕方ない。
     */
    utils::addReverseSurfaces(smap.get());
}

void Cell_testTest::testComplexTracks()
{
    using Seg = geom::Track::Segment;
    using Lge = lg::LogicalExpression<int>;
    const auto pt = Pt{0, 10, -20}, dir= Vec3{0,0,1};
    auto t1 = (Cell("", smap, Lge::fromString("-9999", smap->nameIndexMap()), 1.0)).getTrack(pt, dir);
    auto t2 = (Cell("", smap, Lge::fromString("(1:91:93)", smap->nameIndexMap()), 1.0)).getTrack(pt, dir);
    auto t3 = (Cell("", smap, Lge::fromString("(1:(-91 -93))", smap->nameIndexMap()), 1.0)).getTrack(pt, dir);
    auto t12  = Track::AND(t1, t2);
    auto t123 = Track::AND(t12, t3);

    auto result12 = (Cell("", smap, Lge::fromString("-9999  (1:91:93)", smap->nameIndexMap()), 1.0)).getTrack(pt, dir);
    auto result23 = (Cell("", smap, Lge::fromString("(1:91:93)  (1:(-91 -93))", smap->nameIndexMap()), 1.0)).getTrack(pt, dir);
    auto result123 = (Cell("", smap, Lge::fromString("-9999  (1:91:93)  (1:(-91 -93))", smap->nameIndexMap()), 1.0)).getTrack(pt, dir);
//    mDebug() << "第1項track" << t1;
//    mDebug() << "第2項track" << t2;
//    mDebug() << "第3項track" << t3;
//    mDebug() << "積123===" << t123;
//    mDebug() << "結果12 === "<< result12;
//    mDebug() << "結果123 ===" << result123;
    QVERIFY(Track::isSameTrack(result123, t123));

}

//void Cell_testTest::testTracks()
//{
//    using Seg = geom::Track::Segment;
//    auto poly = lg::LogicalExpression<int>::fromString("-s2 -s3 pzm10", smap->nameIndexMap());
//    // (10, 0, 0)の半径20cmの球(s2)内側かつ、(-10, 0, 0)の半径20cmの球(s3)内部かつ、 z=-5より上の部分
//    Cell cell("testcell", smap, poly, 1.0);
//    Track result = cell.getTrack(Pt{0,0,0}, Vec3{1,0,0});
//    const Track expected(Pt{0,0,0}, Vec3{1,0,0}, std::vector<Seg>{Seg(0, 10, smap->at("-s3")->getID())});
////    mDebug() << "result ===" << result;
////    mDebug() << "expected==" << expected;
//    QVERIFY(Track::isSameTrack(expected, result));

//    auto poly2 = lg::LogicalExpression<int>::fromString("(-s2:-s3) pzm10", smap->nameIndexMap());
//    Cell cell2("testcell", smap, poly2, 1.0);
//    Track result2 = cell2.getTrack(Pt{0,0,0}, Vec3{1,0,0});
//    const Track expected2(Pt{0,0,0}, Vec3{1,0,0}, std::vector<Seg>{Seg(0, 30, smap->at("-s2")->getID())});
////    mDebug() << "result ===" << result2;
////    mDebug() << "expected==" << expected2;
//    QVERIFY(Track::isSameTrack(expected2, result2));

//    Track result3 = cell2.getTrack(Pt{-50,0,0}, Vec3{1,0,0});
////    mDebug() << "result ===" << result3;
//    QVERIFY(result3.isValid() == false);
//}

//void Cell_testTest::testCase1()
//{
//    using namespace std;
//    // 論理式の作成
//    auto poly = lg::LogicalExpression<int>::fromString("-s2 -s3 pzm10", smap->nameIndexMap());
//    // (10, 0, 0)の半径20cmの球(s2)内側かつ、(-10, 0, 0)の半径20cmの球(s3)内部かつ、 z=-5より上の部分
//    Cell cell("testcell", smap, poly, 1.0);
//    //mDebug() << "SMAP=\n" << smap;
//    QVERIFY(cell.isInside(Point{0, 0, 0})  == true);  // 原点は当然内側。
//    QVERIFY(cell.isInside(Point{11, 0, 0})  == false); // x=11は球の外に出るのでfalse
//    QVERIFY(cell.isInside(Point{0, 0, -11}) == false); // z=-11は外

//    /*
//     * cellは -s2で定義されているので -s2のforwardならセル内側、-s2のbackwardならセル外になる。
//     * (-10, 0, 0)は-s2の境界上なので「裏面境界上はbackward」ルールでbackward扱いになり、
//     * 結果はセル外となる。
//     * しかし境界直上の扱いは演算が入ると誤差でほぼ不定になることに注意。
//     * 要は一貫した解釈によって未定義空間が生じないことが重要。
//     */
//    //QVERIFY(cell.isInside(math::Point{-10, 0, 0})== false);
//}

//void Cell_testTest::testCase2()
//{
//    auto poly = lg::LogicalExpression<int>::fromString("-sq1", smap->nameIndexMap());
//    // SQで定義した中心(1, 0, 0), 半径4の球
//    Cell cell("testcell", smap, poly, 1.0);
////	QVERIFY( cell.isInside(Point{0, 0, 0}));
////	QVERIFY(!cell.isInside(Point{-10, 0, 0}));
//    QVERIFY(!cell.isInside(Point{-3.5, 0, 0}));
//    QVERIFY(cell.isInside(Point{4.9, 0, 0}));
//}

QTEST_APPLESS_MAIN(Cell_testTest)

#include "tst_celltest.moc"
