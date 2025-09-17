/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QtTest>

// add necessary includes here

#include "core/utils/message.hpp"
#include "core/utils/numeric_utils.hpp"
#include "core/io/input/cgview/cgviewdata.hpp"
#include "createtestfile.hpp"

constexpr char TESTFILE[] = "./test.pic";

class cgview : public QObject
{
    Q_OBJECT

public:
    cgview();
    ~cgview();

private slots:
    void testRead1();

};

cgview::cgview()
{
    createTestFile(TESTFILE);
}
cgview::~cgview() {}


void cgview::testRead1()
{  
    std::atomic_int64_t ds;
    std::atomic_bool stop;
    cgv::CgViewData cgvData;
    cgvData.read(TESTFILE, std::numeric_limits<long>::max(), std::numeric_limits<int64_t>::max(), &ds, &stop);
    QCOMPARE(cgvData.historyCount(), 3);
    QVERIFY(utils::isSameDouble(cgvData.maxTime(), 1.79914E-10));
    mDebug() << "cgv===" << cgvData.toString();
}

QTEST_APPLESS_MAIN(cgview)

#include "tst_cgview.moc"
