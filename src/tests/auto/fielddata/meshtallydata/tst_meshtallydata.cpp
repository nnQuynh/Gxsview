/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QtTest>

#include <filesystem>
#include <string>

constexpr char TALLY_FILE1[] = "xyzNoEWithEmeshtal";

#include "../../../../core/fielddata/meshtallydata.hpp"
#include "../../../../core/utils/message.hpp"

using namespace std::literals;

class meshtallydata : public QObject
{
    Q_OBJECT

public:
    meshtallydata();
    ~meshtallydata();

private slots:
    void testReadFromFile();
//    void testReadOneHeaderFromFile();


private:
    std::shared_ptr<const std::filesystem::path> tallyFile_;
};

meshtallydata::meshtallydata()
{
    tallyFile_ = std::make_shared<const std::filesystem::path>(std::filesystem::path(__FILE__).parent_path().append(TALLY_FILE1));
}
meshtallydata::~meshtallydata() {}


void meshtallydata::testReadFromFile()
{
    auto taldataMap = fd::MeshTallyData::readFromFile(tallyFile_);
    QCOMPARE(taldataMap.size(),2);
}


//void meshtallydata::testReadOneHeaderFromFile()
//{
//    std::ifstream ifs(TALLY_FILE1);
//    if(ifs.fail()) {
//        throw std::runtime_error("File ="s + std::string(TALLY_FILE1) + " is not found");
//    }

//    auto codetype = fd::MeshTallyHeader::detectCodeType(ifs);

//    std::vector<fd::MeshTallyHeader> headers;
//    try {
//        while(true) {
//            auto header = fd::MeshTallyHeader::readFromFile(ifs, codetype);
////            mDebug() << header.toString();
//            if(!header.valid())break;
//            headers.emplace_back(std::move(header));
//        }
//    } catch (std::exception &e) {
//        QFAIL(std::string("Error: while reading "s + TALLY_FILE1 + " reason = "s + e.what()).c_str());
//    }
//    QVERIFY(headers.at(0).name == "4");
//    QVERIFY(headers.at(1).name == "14");
//    QVERIFY(headers.size() == 2);
////    for(const auto &header: headers) mDebug() << header.toString();
//}

QTEST_APPLESS_MAIN(meshtallydata)

#include "tst_meshtallydata.moc"
