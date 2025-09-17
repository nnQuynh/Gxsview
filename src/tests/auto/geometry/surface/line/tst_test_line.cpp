/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QtTest>

// add necessary includes here

#include "../../../../../core/geometry/surface/line.hpp"

class test_line : public QObject
{
    Q_OBJECT

public:
    test_line();
    ~test_line();

private slots:
    void test_case1();

};

using namespace geom;
using Pt = math::Point;
using Vec3 = math::Vector<3>;

test_line::test_line() {}

test_line::~test_line() {}

void test_line::test_case1()
{
    auto refPt1 = Pt{100,200,-300}, refPt2 = Pt{-111,-222,-111};
    auto xdir = Vec3{1,0,0}, ydir=Vec3{0,1,0}, zdir=Vec3{0,0,1}, refDir = Vec3{-1,-5,0.2};

    // 同一直線は当然同じになるはず
    QVERIFY(Line::isSame(Line(Pt::ORIGIN(), xdir), Line(Pt::ORIGIN(), xdir)));
    QVERIFY(Line::isSame(Line(Pt::ORIGIN(), xdir), Line(Pt{111,0,0}, xdir)));
    QVERIFY(Line::isSame(Line(Pt::ORIGIN(), xdir), Line(Pt{-1111,0,0}, xdir)));
    QVERIFY(Line::isSame(Line(Pt::ORIGIN(), refDir), Line(refDir, refDir)));
    QVERIFY(Line::isSame(Line(Pt::ORIGIN(), refDir), Line(refDir, 0.5*refDir)));
    QVERIFY(Line::isSame(Line(refPt1, refDir), Line(refPt1 + 5.5*refDir, refDir)));
    QVERIFY(Line::isSame(Line(refPt1, refDir), Line(refPt1 - 1000*refDir, refDir)));

    // 方向が違えば当然別の直線
    QVERIFY(!Line::isSame(Line(Pt::ORIGIN(), xdir), Line(Pt::ORIGIN(), ydir)));
    QVERIFY(!Line::isSame(Line(Pt::ORIGIN(), xdir), Line(Pt::ORIGIN(), zdir)));
    QVERIFY(!Line::isSame(Line(Pt::ORIGIN(), zdir), Line(Pt::ORIGIN(), ydir)));
    QVERIFY(!Line::isSame(Line(refPt1, zdir), Line(refPt1, ydir)));

    // 方向が同じでも基準点が違えば別直線
    QVERIFY(!Line::isSame(Line(refPt1, xdir), Line(refPt2, ydir)));
    QVERIFY(!Line::isSame(Line(refPt1, refDir), Line(refPt2, refDir)));

}

QTEST_APPLESS_MAIN(test_line)

#include "tst_test_line.moc"
