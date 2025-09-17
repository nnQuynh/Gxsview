/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QString>
#include <QtTest>
#include <QCryptographicHash>
#include <QFile>
#include <QDebug>

#include <cstdlib>
#include <string>

#include "core/io/input/inputdata.hpp"
#include "core/io/input/common/commoncards.hpp"
#include "core/utils/message.hpp"



using namespace std;

namespace {



const char TESTDATADIR[] = "tests/auto/input/inputdata";
}


class Inputdata_testTest : public QObject
{
	Q_OBJECT

public:
	Inputdata_testTest();

private Q_SLOTS:
	void testComment();
	void testConstants();

};

Inputdata_testTest::Inputdata_testTest() {;}

void Inputdata_testTest::testComment()
{
	std::string str1("READ file=sdf $ aaaaabd $ ");
	inp::comm::removeMcnpPostComment(&str1);
	//std::cout << "result=\"" << str1 << "\"" << std::endl;
	QCOMPARE(str1, std::string("READ file=sdf "));

	std::string str2("infl:{aa} ! aaaaabd $ ");
    inp::comm::removePhitsPostCommentsExceptSharp(&str2);
//    std::cout << "result=\"" << str2 << "\"" << std::endl;
	QCOMPARE(str2, std::string("infl:{aa} "));

	std::string str3("%infl:{aa} ! aaaaabd $ ");
    auto str3m = str3;
    inp::comm::removePhitsPostCommentsExceptSharp(&str3m, false);
    QCOMPARE(str3m, std::string("%infl:{aa} "));
    inp::comm::removePhitsPostCommentsExceptSharp(&str3, true);
//    std::cout << "result=\"" << str3 << "\"" << std::endl;
	QCOMPARE(str3, std::string(""));

	std::smatch sm;
	std::string str4("       c infl:{aa ! a $");  // コメントではない
	std::string str5("c infl:{aa} ! aaaaabd $");  // コメント
//	std::string str6("c * extended input $");     // コメントではない
	std::string str7("c");                        // コメント

	QVERIFY(!std::regex_search(str4 , sm, inp::comm::getPreCommentPattern()));
	QVERIFY(std::regex_search(str5 , sm, inp::comm::getPreCommentPattern()));
//	QVERIFY(!std::regex_search(str6 , sm, inp::comm::getPreCommentPattern()));
	QVERIFY(std::regex_search(str7 , sm, inp::comm::getPreCommentPattern()));
}

void Inputdata_testTest::testConstants()
{
	std::smatch sm;
	std::string str1 = "c1";
	std::string str2 = "c2";
	std::string str3 = "c11";
	std::string str4 = "c14";
	std::string str5 = "c100";
	std::regex re(R"([cC]\d{1,2}(\D|$))");
	QVERIFY(std::regex_search(str1, sm, re));
	QVERIFY(std::regex_search(str2, sm, re));
	QVERIFY(std::regex_search(str3, sm, re));
	QVERIFY(std::regex_search(str4, sm, re));
	QVERIFY(!std::regex_search(str5, sm, re));
}




QTEST_APPLESS_MAIN(Inputdata_testTest)

#include "tst_inputdatatest.moc"
