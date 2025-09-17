/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QtTest>

// add necessary includes here

#include <QtGlobal>
#include "core/utils/message.hpp"
#include "core/image/color.hpp"


using namespace img;

class TestColor : public QObject
{
	Q_OBJECT

public:
	TestColor();
	~TestColor();

private slots:
    void testColorFromString();
    void testPalette1();
    void testColorConv();
    void testConvHsv();
};

TestColor::TestColor() {}
TestColor::~TestColor() {}

void TestColor::testColorFromString()
{
    QCOMPARE(std::string("#ffffffff"), Color::fromPhitsString("white").toRgbString());
    QCOMPARE(std::string("#000000ff"), Color::fromPhitsString("black").toRgbString());
    QCOMPARE(std::string("#ff0000ff"), Color::fromPhitsString("red").toRgbString());
    QCOMPARE(std::string("#0000ffff"), Color::fromPhitsString("blue").toRgbString());
    QCOMPARE(std::string("#00ffffff"), Color::fromPhitsString("cyan").toRgbString());
    QCOMPARE(std::string("#ffff00ff"), Color::fromPhitsString("yellow").toRgbString());
}

void TestColor::testPalette1()
{
    std::vector<std::string> strings1 {
        "mat      name      size   color",
        "0         void      1     lightgray",
        "1         air       0.5   yellowgreen",
        "2         {mat 2}   2     orangeyellow",
        "3         {mat 3}   1     {0.067 0.067 1.0}",
        "{4 - 7}   Fe        3     mossgreen"
    };

}

void TestColor::testColorConv()
{
    std::array<double,3> hsvArray, rgbArray;
    img::Color resColor(0,0,0,1);

    auto color1 =  Color::fromRgbFArray({1.0, 0, 0});
    hsvArray = img::Color::rgbFTohsvF(color1.rf(), color1.gf(), color1.bf());
    rgbArray = img::Color::hsvFToRgbF(hsvArray[0], hsvArray[1], hsvArray[2]);
    resColor = img::Color::fromRgbFArray(rgbArray);
    QCOMPARE(color1.toRgbString(), resColor.toRgbString());

    auto color2 =  Color(255, 255, 0, 255);
    hsvArray = img::Color::rgbFTohsvF(color2.rf(), color2.gf(), color2.bf());
    rgbArray = img::Color::hsvFToRgbF(hsvArray[0], hsvArray[1], hsvArray[2]);
    resColor = img::Color::fromRgbFArray(rgbArray);
    QCOMPARE(color2.toRgbString(), resColor.toRgbString());

    auto color3 =  Color(254, 0, 0, 255);
    hsvArray = img::Color::rgbFTohsvF(color3.rf(), color3.gf(), color3.bf());
    rgbArray = img::Color::hsvFToRgbF(hsvArray[0], hsvArray[1], hsvArray[2]);
    resColor = img::Color::fromRgbFArray(rgbArray);
    QCOMPARE(color3.toRgbString(), resColor.toRgbString());

    auto color4 =  Color(22, 125, 80, 255);
    hsvArray = img::Color::rgbFTohsvF(color4.rf(), color4.gf(), color4.bf());
    rgbArray = img::Color::hsvFToRgbF(hsvArray[0], hsvArray[1], hsvArray[2]);
    resColor = img::Color::fromRgbFArray(rgbArray);
    QCOMPARE(color4.toRgbString(), resColor.toRgbString());

}

void TestColor::testConvHsv()
{
    auto color3 =  Color(254, 0, 0, 1);
    auto hsvArray = img::Color::rgbFTohsvF(color3.rf(), color3.gf(), color3.bf());
    double expectH = 0;
//    mDebug() << "excpected hue ===" << expectH;
//    mDebug() << "result    hue ===" << hsvArray[0];
    QVERIFY(std::abs(hsvArray[0] - expectH) < 1e-3);
}

QTEST_APPLESS_MAIN(TestColor)

#include "tst_color.moc"
