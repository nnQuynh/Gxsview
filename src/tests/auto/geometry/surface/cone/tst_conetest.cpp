/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QString>
#include <QtTest>

#include "../../../../../core/geometry/surface/plane.hpp"
#include "../../../../../core/geometry/surface/cone.hpp"
#include "../../../../../core/geometry/cell/track.hpp"
#include "../../../../../core/utils/utils.hpp"

using namespace geom;
using namespace math;
typedef math::Vector<3> Vec;

class ConeTest : public QObject
{
	Q_OBJECT

public:
	ConeTest();

private Q_SLOTS:
    void testTrack();
    void testCase1();
    void testIntersection1();
    void testCase0();
    void testBoundingSurfaces();
    void test2SheetsForward();
    void testPlusSheetForward();
    void testMinusSheetForward();
    void testIntersection2();

private:
	std::vector<std::unique_ptr<const Cone> > twoSheetCones_;
	std::vector<std::unique_ptr<const Cone> > plusSheetCones_;
	std::vector<std::unique_ptr<const Cone> > minusSheetCones_;
};

ConeTest::ConeTest()
{
    auto KxToKy  = std::make_shared<math::Matrix<4>>(math::Matrix<4>{ 0, 1, 0, 0,  -1, 0, 0, 0,  0, 0, 1, 0, 0, 0, 0, 1});
    /*
     * twosheetconesは頂点(0,2,0)でy方向を軸とし、xz平面ではy=2x + 2, y=-2x+2が境界面となる
     */
    twoSheetCones_.emplace_back(new Cone ("cone1", Point{0, 2, 0}, Vector<3>{0, 1, 0}, 0.5, 0));
    twoSheetCones_.emplace_back(Cone::createCone("cone2", std::vector<double>{0, 2, 0, 0.5*0.5, 0}, nullptr, Cone::TYPE::KY, false));
    twoSheetCones_.emplace_back(Cone::createCone("cone3", std::vector<double>{2, 0.5*0.5, 0}, nullptr, Cone::TYPE::KYO, false));
    twoSheetCones_.emplace_back(Cone::createCone("cone4", std::vector<double>{2, 0, 0, 0.5*0.5, 0}, KxToKy, Cone::TYPE::KX, false));
    twoSheetCones_.emplace_back(Cone::createCone("cone5", std::vector<double>{2, 0.5*0.5, 0}, KxToKy, Cone::TYPE::KXO, false));


    plusSheetCones_.emplace_back(new Cone ("coneP1", Point{0, 2, 0}, Vector<3>{0, 1, 0}, 0.5, 1));
    plusSheetCones_.emplace_back(Cone::createCone("coneP2", std::vector<double>{0, 2, 0, 0.5*0.5, +10}, nullptr, Cone::TYPE::KY, false));
    plusSheetCones_.emplace_back(Cone::createCone("coneP3", std::vector<double>{2, 0.5*0.5, +10}, nullptr, Cone::TYPE::KYO, false));
    plusSheetCones_.emplace_back(Cone::createCone("cone4", std::vector<double>{2, 0, 0, 0.5*0.5, 1}, KxToKy, Cone::TYPE::KX, false));
    plusSheetCones_.emplace_back(Cone::createCone("cone5", std::vector<double>{2, 0.5*0.5, 1}, KxToKy, Cone::TYPE::KXO, false));

    minusSheetCones_.emplace_back(new Cone ("coneM2", Point{0, 2, 0}, Vector<3>{0, 1, 0}, 0.5, -1));
    minusSheetCones_.emplace_back(Cone::createCone("coneM2", std::vector<double>{0, 2, 0, 0.5*0.5, -1}, nullptr, Cone::TYPE::KY, false));
    minusSheetCones_.emplace_back(Cone::createCone("coneM3", std::vector<double>{2, 0.5*0.5, -1}, nullptr, Cone::TYPE::KYO, false));
    minusSheetCones_.emplace_back(Cone::createCone("cone4", std::vector<double>{2, 0, 0, 0.5*0.5, -1}, KxToKy, Cone::TYPE::KX, false));
    minusSheetCones_.emplace_back(Cone::createCone("cone5", std::vector<double>{2, 0.5*0.5, -1}, KxToKy, Cone::TYPE::KXO, false));

}

void ConeTest::testTrack()
{
    using Pt = math::Point;
    using Vec = math::Vector<3>;
//    // 頂点(0,0,2),軸ベクトル(0,0,1)の二葉円錐
//    // z=0平面では半径１の円
    Cone cone1 = Cone("cone1", Point{0, 0, 2}, Vector<3>{0, 0, 1}, 0.5, 0);
    auto cone1r = cone1.createReverse();

    double POS = 100, SQ2 = std::sqrt(2);
    auto org = Pt{-POS, -POS, 0}, vec = (Vec{1,1,0}).normalized();
    auto track1 = cone1.getTrack(org, vec);
    auto track1ex = Track(org,vec, Track::segvec_type{
                              Track::Segment(-math::MAX_LENGTH, POS*SQ2-1, cone1.getID()),
                              Track::Segment( POS*SQ2+1, math::MAX_LENGTH, Track::INVALID_ID)
                          });
//        mDebug() << "result ===" << track1;
//        mDebug() << "expected==" << track1ex;
    QVERIFY(Track::isSameTrack(track1, track1ex));
    auto track1r = cone1r->getTrack(org, vec);
    auto track1rex = Track(org, vec, Track::Segment(POS*SQ2-1, POS*SQ2+1, cone1r->getID()));
    QVERIFY(Track::isSameTrack(track1r, track1rex));

    // シートを跨いだ交線のテスト
    auto org2 = Pt{-4, 0, -8}, v2 = Vec{0, 0, 1};
    auto track2 = cone1.getTrack(org2, v2);
    auto track2ex = Track(org2,v2, Track::Segment(2, 18, cone1.getID()));
    //    mDebug() << "result ===" << track2;
    //    mDebug() << "expect ===" << track2ex;
    QVERIFY(Track::isSameTrack(track2, track2ex));
    auto track2r = cone1r->getTrack(org2, v2);
    auto track2exr = Track(org2,v2, Track::segvec_type{Track::Segment(-math::MAX_LENGTH, 2, cone1r->getID()),
                                                       Track::Segment(18, math::MAX_LENGTH, Track::INVALID_ID)});
    //    mDebug() << "result ===" << track2r;
    //    mDebug() << "expect ===" << track2exr;
    QVERIFY(Track::isSameTrack(track2r, track2exr));

    // 頂点を通るケース
    // 2シート
    auto pt1 = Pt{0, 0, 0}, dir1 = Vec{0,0,1};
    auto pt2 = Pt{0, 0.5, 0}, dir2 = (Vec{0,-0.5,2}).normalized();  // -sheet内から頂点を通る
    auto pt3 = Pt{-0.5, 0, 4}, dir3 = (Vec{0.5, 0, -2}).normalized(); // + sheet内から頂点を通る
    auto pt4 = Pt{-1, 0, 2.5}, dir4 = (Vec{1,0,-0.5}).normalized();  // 円錐外部から頂点を通る
    QVERIFY(Track::isSameTrack(cone1.getTrack(pt1, dir1), Track()));
    QVERIFY(Track::isSameTrack(cone1.getTrack(pt2, dir2), Track()));
    QVERIFY(Track::isSameTrack(cone1.getTrack(pt3, dir3), Track()));

    // 1点交差
    auto ex30 = Track(pt3, (Vec{1, 0, -2}).normalized(),
                    Track::Segment(0.5*1.5*std::sqrt(5), math::MAX_LENGTH, Track::INVALID_ID));
    QVERIFY(Track::isSameTrack(cone1.getTrack(pt3, (Vec{1, 0, -2}).normalized()), ex30)); // 1点交差

    // +シート オモテ面
    auto  cone32 = std::make_unique<Cone>(std::string("cone32"), Point{0, 0, 2}, Vector<3>{0, 0, 1}, 0.5, 1);
    // cone内部円錐内の点から頂点を通るケース
    auto res31 = cone32->getTrack(pt2, dir2);
    auto ex31 = Track(pt2,dir2, Track::Segment(-math::MAX_LENGTH, std::sqrt(0.5*0.5+2*2),  cone32->getID()));
    QVERIFY(Track::isSameTrack(res31, ex31));
    // cone外部円錐内の点から頂点を通るケース
    auto ex32 = Track(pt3,dir3, Track::Segment(std::sqrt(0.5*0.5+2*2), math::MAX_LENGTH, Track::INVALID_ID));
    auto res32 = cone32->getTrack(pt3, dir3);
    QVERIFY(Track::isSameTrack(res32, ex32));
    // cone外部から頂点を通るケース
    QVERIFY(Track::isSameTrack(cone32->getTrack(pt4, dir4), Track::createInfinity(pt4, dir4, Track::INVALID_ID)));

    // +シート ウラ面
    auto cone32r = cone32->createReverse();
    // cone外部円錐内の点から頂点を通るケース
    auto res31r = cone32r->getTrack(pt2, dir2);
    auto ex31r = Track(pt2,dir2, Track::Segment(std::sqrt(0.5*0.5+2*2), math::MAX_LENGTH, Track::INVALID_ID));
    QVERIFY(Track::isSameTrack(res31r, ex31r));
    // cone内部円錐内の点から頂点を通るケース
    auto res32r = cone32r->getTrack(pt3, dir3);
    auto ex32r = Track(pt3,dir3, Track::Segment(-math::MAX_LENGTH, std::sqrt(0.5*0.5+2*2),  cone32r->getID()));
    QVERIFY(Track::isSameTrack(res32r, ex32r));
    // cone外部から頂点を通るケース
    QVERIFY(Track::isSameTrack(cone32r->getTrack(pt4, dir4), Track()));


    // -シート オモテ面
    auto  cone42 = std::make_unique<Cone>(std::string("cone42"), Point{0, 0, 2}, Vector<3>{0, 0, 1}, 0.5, -1);
    // cone外部円錐内の点から頂点を通るケース
    auto res41 = cone42->getTrack(pt2, dir2);
    auto ex41 = Track(pt2,dir2, Track::Segment(std::sqrt(0.5*0.5+2*2), math::MAX_LENGTH, Track::INVALID_ID));
    QVERIFY(Track::isSameTrack(res41, ex41));
    // cone外部円錐内の点から頂点を通るケース
    auto ex42 = Track(pt3,dir3, Track::Segment(-math::MAX_LENGTH, std::sqrt(0.5*0.5+2*2), cone42->getID()));
    auto res42 = cone42->getTrack(pt3, dir3);
    QVERIFY(Track::isSameTrack(res42, ex42));
    // cone外部から頂点を通るケース
    QVERIFY(Track::isSameTrack(cone42->getTrack(pt4, dir4), Track::createInfinity(pt4, dir4, Track::INVALID_ID)));

    // -シート ウラ面
    auto cone42r = cone42->createReverse();
    // cone外部円錐内の点から頂点を通るケース
    auto res41r = cone42r->getTrack(pt2, dir2);
    auto ex41r = Track(pt2,dir2, Track::Segment(-math::MAX_LENGTH, std::sqrt(0.5*0.5+2*2),  cone42r->getID()));
    QVERIFY(Track::isSameTrack(res41r, ex41r));
    // cone内部円錐内の点から頂点を通るケース
    auto res42r = cone42r->getTrack(pt3, dir3);
    auto ex42r = Track(pt3,dir3, Track::Segment(std::sqrt(0.5*0.5+2*2), math::MAX_LENGTH,  Track::INVALID_ID));
    QVERIFY(Track::isSameTrack(res42r, ex42r));
    // cone外部から頂点を通るケース
    QVERIFY(Track::isSameTrack(cone42r->getTrack(pt4, dir4), Track()));

}

void ConeTest::testCase1()
{
    /*
     * z=0平面でy=xより下かつy=-xより上かつx>0の領域が内側となる円錐
     */
    auto cone1 = Cone::createCone("c1", std::vector<double>{0, 1, 1}, nullptr, Cone::TYPE::KXO, false);
    QVERIFY(cone1->isForward(Point{-10, 1, 0}));

    Point p1 = cone1->getIntersection(Point{-10, 0.5, 0}, Vec{1, 0, 0});
    auto ex1 = math::Point{0.5, 0.5, 0};
//    mDebug() << "result===" << p1;
//    mDebug() << "expect===" << ex1;
    QVERIFY(math::isSamePoint(p1, ex1));
}

void ConeTest::testIntersection1()
{
    // 2シートコーン
    //geom::Cone *cone = new geom::Cone("cone4", Point{0, 2, 0}, Vec{0, 1, 0}, 0.5, 0);
    for(auto &cone: twoSheetCones_) {
        // 円錐外の場合
        Point p1 = cone->getIntersection(Point{-100, 0, 0}, Vec{1, 0, 0});
        auto p1_ex = Point{-1, 0, 0};
//		mDebug() << "cone=" << cone->name() << cone->toString();
//        mDebug() << "result=" << p1;
//        mDebug() << "expect=" << p1_ex;
        QVERIFY(math::isSamePoint(p1, p1_ex));
        QVERIFY(math::isSamePoint(cone->normal(p1), (math::Vector<3>{-2, 1, 0}).normalized()));

        // 円錐内の場合
        Point p2 = cone->getIntersection(Point{-0.5, 0, 0}, Vec{1, 0, 0});
        auto p2_ex = Point{1, 0, 0};
        QVERIFY(math::isSamePoint(p2, p2_ex));
        QVERIFY(math::isSamePoint(cone->normal(p2), (math::Vector<3>{2, 1, 0}).normalized()));

        Point p3 = cone->getIntersection(Point{0.6, 0, 0}, Vec{1, 0, 0});
        auto p3_ex = Point{1, 0, 0};
        QVERIFY(math::isSamePoint(p3, p3_ex));
        // 交点なし
        Point p4 = cone->getIntersection(Point{20, 5, 0}, (Vec{10, 1, 0}).normalized());
        QVERIFY(math::isSamePoint(p4, Point::INVALID_VECTOR()));

        // 頂点は面の直上なのでsurfaceの表面前側として扱われる。
        // よって頂点から外側へ交点を探すと交点なし、内側へ探すと頂点が返る。
        // のだが2シートコーンの場合は

        // 頂点から外側向きの場合は交点なし
        Point p5 = cone->getIntersection(Point{0, 2, 0}, (Vec{10, 1, 0}).normalized());
        QVERIFY(math::isSamePoint(p5, Point::INVALID_VECTOR()));
        QVERIFY(math::isSamePoint(cone->normal(Point{0, 2, 0}), math::Point::ZERO()));

        // 頂点から軸方向の交点は頂点
        Point p6 = cone->getIntersection(Point{0, 2, 0}, Vec{0, 1, 0});
        auto p6_ex = Point{0, 2, 0};
//        mDebug() << "result ===" << p6;
//        mDebug() << "expected ===" << p6_ex;
        QVERIFY(math::isSamePoint(p6, p6_ex));
    }
}


void ConeTest::testCase0()
{
    // 軸平行coneに軸平行粒子が頂点へ入射した場合
    auto cone1 = Cone::createCone("cone1", std::vector<double>{0, 0.25, 1}, nullptr, Cone::TYPE::KXO, false);
    QVERIFY(cone1->isForward(Point{-10, 1, 0}));

    Point p1 = cone1->getIntersection(Point{-10, 0, 0}, Vec{1, 0, 0});
    auto ex1 = math::Point{0, 0, 0};
//    mDebug() << "KXO inter section, result=" << p1 << "expected=" << ex1;
    QVERIFY(math::isSamePoint(p1, ex1));

    Point p2 = cone1->getIntersection(Point{10, 0, 0}, Vec{1, 0, 0});
    auto ex2 = math::Point::INVALID_VECTOR();
//    mDebug() << "KXO inter section, result=" << p2 << "expected=" << ex2;
    QVERIFY(math::isSamePoint(p2, ex2));

}


void ConeTest::testBoundingSurfaces()
{
//	std::unique_ptr<Cone> cone1 = Cone::createCone("cone1",
//								  std::vector<double>{-64.25000, 3.48444, 1},
//								  math::Matrix<4>::IDENTITY(),
//								  Cone::TYPE::KZO, false);
    std::unique_ptr<Cone> cone1 = Cone::createCone("cone1",
                                  std::vector<double>{1, 4, 0},
                                  nullptr,
                                  Cone::TYPE::KZO, false);
    auto cone1r = cone1->createReverse();
    auto planeVecs = cone1->boundingPlaneVectors();
//    for(const auto& pvec: planeVecs) {
//        mDebug() << "elements ===";
//        for(const auto &pl: pvec) {
//            mDebug() << "plane===" << pl->toString();
//        }
//    }

//	QCOMPARE(planeVecs.size(), 4);  // 1シートconeの外接面要素は(側面+頂点ペアが)4個。
}








void ConeTest::test2SheetsForward()
{
    for(auto &cone: twoSheetCones_) {
//		mDebug() << cone->toInputString();
        //mDebug() << "Test 2Sheets forward" << cone->toString();
        // -側シート部分
        QVERIFY(!cone->isForward(Point{0, 0, 0}));     // 原点は-側シートbackWard
        QVERIFY(cone->isForward(Point{10, 0, 0}));     // y = 0 の外の方は-側シートのforWard
        QVERIFY(!cone->isForward(Point{0, -10, 0}));   // y軸上-yは常にbackWard(頂点は面上なのでforward扱い)
// TR生成した場合数値誤差で面直上に来ることは期待できないのでテストから面上チェックは外す
//		QVERIFY(cone->isForward(Point{-1, 0, 0}));     // sheet面上はおもて面なのでforward扱い
        // +側シート部分
        QVERIFY(!cone->isForward(Point{10, 100, 0}));  // yの上の方は+側シートbackWard
        QVERIFY(cone->isForward(Point{-1e+4, 10, 0})); // y = 0 の外の方は+側シートのforWard
        QVERIFY(!cone->isForward(Point{0, +10, 0}));   // y軸上+yは常にbackWard(頂点は面上なのでforward扱い)
// TR生成した場合数値誤差で面直上に来ることは期待できないのでテストから面上チェックは外す
//		QVERIFY(cone->isForward(Point{1, 4, 0}));     // sheet面上はおもて面なのでforward扱い

        math::Matrix<4> matrix{
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            2, 2, 0, 1
        };
        std::unique_ptr<Cone> trcone(new Cone(*cone));
        trcone->transform(matrix);
        //mDebug() << cone1.toString();
        // -側シート部分
        QVERIFY(!trcone->isForward(Point{2, 2, 0}));     // 原点は-側シートbackWard
        QVERIFY(trcone->isForward(Point{12, 2, 0}));     // y = 0 の外の方は-側シートのforWard
        QVERIFY(!trcone->isForward(Point{2, -8, 0}));   // y軸上-yは常にbackWard(頂点は面上なのでforward扱い)
// TR生成した場合数値誤差で面直上に来ることは期待できないのでテストから面上チェックは外す
//		QVERIFY(trcone->isForward(Point{1, 2, 0}));     // -sheet面上はおもて面なのでforward扱い
        // +側シート部分
        QVERIFY(!trcone->isForward(Point{12, 102, 0}));  // yの上の方は+側シートbackWard
        QVERIFY(trcone->isForward(Point{-1e+4, 12, 0})); // y = 0 の外の方は+側シートのforWard
        QVERIFY(!trcone->isForward(Point{2, +12, 0}));   // y軸上+yは常にbackWard(頂点は面上なのでforward扱い)
// TR生成した場合数値誤差で面直上に来ることは期待できないのでテストから面上チェックは外す
//		QVERIFY(trcone->isForward(Point{3, 6, 0}));     // -sheet面上はおもて面なのでforward扱い
    }
}

void ConeTest::testPlusSheetForward()
{
    for(auto &cone: plusSheetCones_) {
        // -側シート部分は常にforward
        QVERIFY(cone->isForward(Point{0, 0, 0}));      // 原点は-側シートbackWardなので+シートではforward
        QVERIFY(cone->isForward(Point{10, 0, 0}));     // y = 0 の外の方は-側シートのforWard
        QVERIFY(cone->isForward(Point{0, -10, 0}));   // y軸上-yは常にbackWard(頂点は面上なのでforward扱い)
        //QVERIFY(cone->isForward(Point{-1, 0, 0}));     // -sheet面上はおもて面なのでforward扱い
        // +側シート部分は2シートと同じ結果
        QVERIFY(!cone->isForward(Point{10, 100, 0}));  // yの上の方は+側シートbackWard
        QVERIFY( cone->isForward(Point{-1e+4, 10, 0})); // y = 0 の外の方は+側シートのforWard
        QVERIFY(!cone->isForward(Point{0, +10, 0}));   // y軸上+yは常にbackWard(頂点は面上なのでforward扱い)
        //QVERIFY( cone->isForward(Point{1, 4, 0}));     // -sheet面上はおもて面なのでforward扱い
    }
}

void ConeTest::testMinusSheetForward()
{
    for(auto &cone: minusSheetCones_) {
        // -側シート部分は2シートと同じ。
        QVERIFY(!cone->isForward(Point{0, 0, 0}));     // 原点は-側シートbackWard
        QVERIFY(cone->isForward(Point{10, 0, 0}));     // y = 0 の外の方は-側シートのforWard
        QVERIFY(!cone->isForward(Point{0, -10, 0}));   // y軸上-yは常にbackWard(頂点は面上なのでforward扱い)
//		QVERIFY(cone->isForward(Point{-1, 0, 0}));     // -sheet面上はおもて面なのでforward扱い
        // +側シート部分は常にforward
        QVERIFY(cone->isForward(Point{10, 100, 0}));  // yの上の方は+側シートbackWard
        QVERIFY(cone->isForward(Point{-1e+4, 10, 0})); // y = 0 の外の方は+側シートのforWard
        QVERIFY(cone->isForward(Point{0, +10, 0}));   // y軸上+yは常にbackWard(頂点は面上なのでforward扱い)
//		QVERIFY(cone->isForward(Point{1, 4, 0}));     // -sheet面上はおもて面なのでforward扱い
    }
}



void ConeTest::testIntersection2()
{
    for(auto &cone: plusSheetCones_) {
        // +側1シートコーン。軸ベクトル側を＋に定義する。
        // 横方向楕円断面入射   -側へ入射した場合は交点なしとなる。
        auto p1 = cone->getIntersection(Point{-100, 0, 0}, (Vec{1, 0, 0}).normalized());
        //mDebug() << "p1=" << p1;
        QVERIFY(math::isSamePoint(p1, Point::INVALID_VECTOR()));
        // 縦方向放物断面入射 -側への入射は交点なし
        auto p2 = cone->getIntersection(Point{-3, 3, 0}, (Vec{1, 3, 0}).normalized());
        auto p2_ex = Point{-2, 6, 0};
        QVERIFY(math::isSamePoint(p2, p2_ex));
        p2 = cone->getIntersection(Point{-3, 3, 0}, (Vec{1, -10, 0}).normalized());
        QVERIFY(math::isSamePoint(p2, Point::INVALID_VECTOR()));
        // 縦方向双極断面入射、-側への入射は交点なし
        auto p3 = cone->getIntersection(Point{-2, 2, 0}, (Vec{0, 1, 0}).normalized());
        auto p3_ex = Point{-2, 6, 0};
        QVERIFY(math::isSamePoint(p3, p3_ex));
        p3 = cone->getIntersection(Point{-2, 2, 0}, (Vec{0, -1, 0}).normalized());
        QVERIFY(math::isSamePoint(p3, Point::INVALID_VECTOR()));
    }

    for(auto &cone: minusSheetCones_) {
        // -側1シートコーン。定義ではrefPoint_を含む方をマイナス側と定義する。
        // 横方向楕円断面入射   +側へ入射した場合は交点なしとなる。
        auto p4 = cone->getIntersection(Point{100, 2, 0}, (Vec{-1, 0, 0}).normalized());
        QVERIFY(math::isSamePoint(p4, Point::INVALID_VECTOR()));
        // 縦方向放物断面入射 +側への入射は交点なし
        auto p5 = cone->getIntersection(Point{3, 3, 0}, (Vec{-1, -5, 0}).normalized());
        auto p5_ex = Point{2, -2, 0};
        QVERIFY(math::isSamePoint(p5, p5_ex));
        p5 = cone->getIntersection(Point{3, 3, 0}, (Vec{-1, 3, 0}).normalized());
        QVERIFY(math::isSamePoint(p5, Point::INVALID_VECTOR()));
        // 縦方向双極断面入射、+側への入射は交点なし
        auto p6 = cone->getIntersection(Point{2, 2, 0}, (Vec{0, -1, 0}).normalized());
        auto p6_ex = Point{2, -2, 0};
        QVERIFY(math::isSamePoint(p6, p6_ex));
        p6 = cone->getIntersection(Point{-2, 2, 0}, (Vec{0, 1, 0}).normalized());
        QVERIFY(math::isSamePoint(p6, Point::INVALID_VECTOR()));
    }
}

QTEST_APPLESS_MAIN(ConeTest)

#include "tst_conetest.moc"
