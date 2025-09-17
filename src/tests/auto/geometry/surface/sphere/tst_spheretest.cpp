/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QString>
#include <QtTest>



#include "core/geometry/surface/surface.hpp"
#include "core/geometry/surface/sphere.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/geometry/cell/track.hpp"
#include "core/utils/utils.hpp"
#include "core/utils/numeric_utils.hpp"

using namespace geom;
using namespace math;
using Pt = math::Point;
using Vec3 = math::Vector<3>;

class SphereTest : public QObject
{
	Q_OBJECT
public:
	SphereTest();

private Q_SLOTS:
    void testTrack();
    void testSphereForward();
    void testSphereIntersection();
};

SphereTest::SphereTest() {}

double getSign(double v) {
    return v < 0 ? -1 : +1;
}

void SphereTest::testTrack()
{
    using Seg = Track::Segment;
    double r = 10;
    auto s1 = std::make_unique<Sphere>("s1", Point{0, 0, 0}, r);
    int N = 1000;
    double ymax = 2*r, ymin = -2*r;
    double dy = (ymax - ymin)/100;
    double X = -2*r;

    for(int i = 0; i <= N; ++i) {
        double y = ymin +i*dy;
        auto pt = Pt{X,y,0}, dir=Vec3{1,0,0};
        auto result = s1->getTrack(pt, dir);
        auto expected = Track::createInfinity(pt, dir);
        if(std::abs(y) < r) {
            // 直線が球に交差する場合
            expected = Track(pt, dir, Track::segvec_type{
                                 Seg(-math::MAX_LENGTH, std::abs(X) - std::sqrt(r*r-y*y), s1->getID()),
                                 Seg(std::abs(X) + std::sqrt(r*r-y*y), math::MAX_LENGTH, Track::INVALID_ID)
                             });
        }
        if(!Track::isSameTrack(result, expected)) {
            mDebug() << "i===" << i << "pt, dir===" << pt << dir << ", isForward===" << s1->isForward(pt);
            mDebug() << "result===" << result;
            mDebug() << "expected=" << expected;
            QVERIFY(false);
        }
        // 裏面
        auto s1r = s1->createReverse();
        auto resultr = s1r->getTrack(pt, dir);
        auto expectedr = Track();
        if(std::abs(y) < r) {
            // 直線が球に交差する場合
            expectedr = Track(pt, dir, Track::segvec_type{
                                 Seg(std::abs(X) - std::sqrt(r*r-y*y), std::abs(X) + std::sqrt(r*r-y*y), s1r->getID())});
        }
        if(!Track::isSameTrack(resultr, expectedr)) {
            mDebug() << "i===" << i << "pt, dir===" << pt << dir << ", isForward===" << s1r->isForward(pt);
            mDebug() << "result===" << resultr;
            mDebug() << "expected=" << expectedr;
            QVERIFY(false);
        }
    }

}



void SphereTest::testSphereForward()
{
    //mDebug() << "eps=" << math::Vector<3>::EPS;
    Sphere s1("s1", Point{10, 0, 0}, 20);
    QVERIFY(s1.isForward(Point{3, 1, 0}) == false);
    QVERIFY(s1.isForward(Point{-100, -200, 1.5}) == true);
    QVERIFY(s1.isForward(Point{-10, 0, 0}) == true);  // 球面のジャスト直上は表扱い
    // 裏面
    Sphere s1r("-s1", Point{10, 0, 0}, 20);
    QVERIFY(s1r.isForward(Point{2, 3, 0}) == true);
    QVERIFY(s1r.isForward(Point{-100, -200, 1.5}) == false);
    QVERIFY(s1r.isForward(Point{-10, 0, 0}) == false);  // 裏球面のジャスト直上は内側扱い

}

void SphereTest::testSphereIntersection()
{
    Sphere s1("s1", Point{0, 0, 0}, 1);
    auto sect1 = s1.getIntersection(Point{-20, 20, 0}, (Vector<3>{1, -1, 0}).normalized());
    Point ex1{-0.5*std::sqrt(2), 0.5*std::sqrt(2), 0};
    for(size_t i = 0; i < ex1.size(); ++i) {
        QCOMPARE(sect1.at(i), ex1.at(i));
    }
    // 原点に直径10cmの球
    Sphere s2("s2", Point{0, 0, 0}, 10);
    Point ex2{-5*std::sqrt(2), 5*std::sqrt(2), 0};
    Point ex23{-5*std::sqrt(3), 5, 0};
    auto sect21 = s2.getIntersection(math::Point{-40, 40, 0}, (math::Vector<3>{1, -1, 0}));
    auto sect22 = s2.getIntersection(math::Point{-400, 400, 0}, (math::Vector<3>{1, -1, 0}));
    auto sect23 = s2.getIntersection(math::Point{-40, 5, 0}, (math::Vector<3>{1, 0, 0}));
    for(size_t i = 0; i < ex2.size(); ++i) {
        QCOMPARE(sect21.at(i), ex2.at(i));
        QCOMPARE(sect22.at(i), ex2.at(i));
        QCOMPARE(sect23.at(i), ex23.at(i));
    }

    // Track
    //表面
    auto org = math::Point{-40, 40, 0};
    auto dir = Vec3{1, -1, 0};
    // 交差あり
    Track track11 = s2.getTrack(org, dir );
    Track expected11(org, dir, Track::segvec_type{
                        Track::Segment(-math::MAX_LENGTH, 40*std::sqrt(2)-10, s2.getID()),
                        Track::Segment(40*std::sqrt(2)+10, +math::MAX_LENGTH, Track::INVALID_ID)});
//    mDebug() << "result===" << track11;
//    mDebug() << "expected=" << expected11;
    QVERIFY(track11.isValid());
    QVERIFY(Track::isSameTrack(track11, expected11));
    // 交差なし
    Track track12 = s2.getTrack(org, Vec3{1, 0, 0});
    Track expected12 = Track::createInfinity(org, Vec3{1, 0, 0});
    QVERIFY(Track::isSameTrack(track12, expected12));
    // 球内
    auto org2 = math::Point{-5, 5, 0};
    Track track3 = s2.getTrack(org2, dir);
    Track expected13(org2, dir, Track::segvec_type{
                        Track::Segment(-math::MAX_LENGTH, -(10-5*std::sqrt(2)), s2.getID()),
                        Track::Segment(10+5*std::sqrt(2), +math::MAX_LENGTH, Track::INVALID_ID)});
    QVERIFY(Track::isSameTrack(track3, expected13));

    // 裏面
    // 交差あり
    auto s3 = s2.createReverse();
    Track track21 = s3->getTrack(org, dir );
    Track expected21(org, dir, Track::segvec_type{
                        Track::Segment(40*std::sqrt(2)-10, 40*std::sqrt(2)+10, s3->getID())});
//    mDebug() << track21;
    QVERIFY(track21.isValid());
    QVERIFY(Track::isSameTrack(track21, expected21));
    // 交差なし
    Track track22 = s3->getTrack(org, Vec3{1, 0, 0});
    Track expected22 = Track();
    QVERIFY(Track::isSameTrack(track22, expected22));
    // 球内
    Track track23 = s3->getTrack(org2, dir);
    Track expected23(org2, dir, Track::segvec_type{
                        Track::Segment(-(10-5*std::sqrt(2)),10+5*std::sqrt(2), s3->getID())});
    QVERIFY(Track::isSameTrack(track23, expected23));
}



QTEST_APPLESS_MAIN(SphereTest)

#include "tst_spheretest.moc"
