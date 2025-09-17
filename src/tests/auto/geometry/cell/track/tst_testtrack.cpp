/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QtTest>

// add necessary includes here

#include "../../../../../core/geometry/cell/track.hpp"
#include "../../../../../core/utils/message.hpp"

using namespace geom;
using Vec = math::Vector<3>;
using Pt = math::Point;
using Seg = Track::Segment;
using Segvec = Track::segvec_type;

class testTrack : public QObject
{
    Q_OBJECT

public:
    testTrack();
    ~testTrack();

private slots:
    void testComplexOps();
//    void testOperations();
//    void testComplex();
//    void testSimple();

};

testTrack::testTrack() {}
testTrack::~testTrack() {}

void testTrack::testComplexOps()
{
    auto p = Pt{152, -160, 0}, d = Vec{0,1,0};
    const double ML = math::MAX_LENGTH;
    auto t4 = Track(p,d, Track::segvec_type{Seg(-ML, 110.04, 11), Seg(209.96, +ML)});
    auto t6m = Track();
    auto t12m = Track();
    auto t14m = Track();
    auto t16 = Track::createInfinity(p,d);
    auto t36 = Track(p,d, Segvec{Seg(-ML, -288.229, 15), Seg(16.4075, 303.593, 15), Seg(608.229, +ML)});
    auto t110m = Track::createInfinity(p, d);
    auto t113 = Track::createInfinity(p,d);
    auto t114m = Track(p,d, Seg(120.804, +ML));
    auto t117 = Track(p,d, Seg(-ML, 196.441, 20));

    auto term1 = Track::OR(t4, Track::OR(t6m, t12m));
    auto term2 = Track::OR(t14m, t16);
    auto term3 = Track::AND(t36, Track::AND(t110m, Track::AND(t113, Track::AND(t114m, t117))));
    mDebug() << "term1 ===" << term1;
    mDebug() << "term2 ===" << term2;
    mDebug() << "term3 ===" << term3;
    auto res = Track::AND(term1, Track::OR(term2, term3));
    mDebug() << "result ===" << res;
    QVERIFY(Track::isSameTrack(res, Track(p, d, Segvec{Seg(-ML, 110.04, 11), Seg(209.96, +ML)})));
}

//void testTrack::testOperations()
//{

//    const Pt pt1{0, 10, -20};
//    const Vec dir1{0,0,1};
//    Track t1(pt1, dir1, Track::segvec_type{Seg(-math::MAX_LENGTH, 8.81967, 23), Seg(31.1803, math::MAX_LENGTH, Track::INVALID_ID)});
//    Track t91, tm93;
//    Track tm91(pt1, dir1, Seg(-math::MAX_LENGTH, math::MAX_LENGTH, Track::INVALID_ID));
//    Track t93 = tm91;
//    Track tm9999(pt1, dir1, Seg(-979.95, 1019.95, -29));

//    Track res1 = Track::OR(Track::OR(t1, t91), t93);  //  (1:91:93) = 1:93 = 93 = (-∞, ∞)
//    auto ex1 = Track::createInfinity(pt1, dir1);
//    QVERIFY(Track::isSameTrack(res1, ex1));

//    Track res2 = Track::OR(Track::AND(tm91, tm93), t1);
//    Track ex2(pt1, dir1, Track::segvec_type{
//                  Seg(-math::MAX_LENGTH, 8.81967, 23),
//                  Seg(31.1803, math::MAX_LENGTH, Track::INVALID_ID)});
//    QVERIFY(Track::isSameTrack(res2, ex2));

//    auto res3 = Track::AND(Track::AND(tm9999, res1), res2);
//    auto ex3 = Track(pt1, dir1, Track::segvec_type{Seg(-979.95, 8.81967, 23), Seg(31.1803, 1019.95, -29)});
//    QVERIFY(Track::isSameTrack(res3, ex3));

//    auto res4 = Track::AND(Track::AND(Track::OR(Track::OR(t1, t91), t93), Track::OR(Track::AND(tm91, tm93), t1)), tm9999);
////    mDebug() << "res4 === " << res4;
//    QVERIFY(Track::isSameTrack(res4, ex3));
//}

//void testTrack::testComplex()
//{
//    using SegVec = std::vector<Track::Segment>;
//    using Seg = geom::Track::Segment;
//    using Pt = math::Vector<3>;


//    Track t2(Pt{-50, 0, 0}, Vec{1,0,0}, SegVec{Seg(0, 50)});
//    Track t3(Pt{-50, 0, 0}, Vec{1,0,0}, SegVec{Seg(0, 60)});
//}


//void testTrack::testSimple()
//{
//    using SegVec = std::vector<Track::Segment>;
//    using Seg = geom::Track::Segment;

//    Track t1(Pt::ORIGIN(), Vec{1,0,0}, SegVec{Seg(-1,2, 111), Seg(3,5, 111)});
//    Track t2(Pt::ORIGIN(), Vec{1,0,0}, SegVec{Seg(1,10, 222)});

//    auto track1 = Track::OR(t1, t2);
//    Track expect1(Pt::ORIGIN(), Vec{1,0,0}, SegVec{Seg(-1,10, 222)});
////    mDebug() << "track1 ===" << track1;
////    mDebug() << "expect1 ===" << expect1;
//    QVERIFY(Track::isSameTrack(track1, expect1));

//    auto track2 = Track::AND(t1, t2);
//    Track expect2(Pt::ORIGIN(), Vec{1,0,0}, SegVec{Seg(1,2, 111), Seg(3,5, 111)});
////    mDebug() << "track2 ===" << track2;
////    mDebug() << "expect2 ===" << expect2;
//    QVERIFY(Track::isSameTrack(track2, expect2));
//}

QTEST_APPLESS_MAIN(testTrack)

#include "tst_testtrack.moc"
