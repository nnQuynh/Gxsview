/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QtTest>


#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include "core/io/input/mcnp/mcnpinput.hpp"
#include "init_files.hpp"

namespace {

// ファイルの同一性はhashで確認する。
std::string GetHash(const std::string& fileName) {
    QCryptographicHash hash(QCryptographicHash::Sha1);
    QFile file(QString::fromStdString(fileName));
    if(!file.open(QFile::ReadOnly)) {
        qFatal(QString::fromStdString(std::string("No such a file=") + fileName).toLatin1());
    }
    hash.addData(file.readAll());
    return hash.result().toStdString();
}

// ファイル比較前に$コメント部分は削除する.ファイルの位置関係によってはインクルード結果のコメント部分は一致しないため。
void RemoveComments(const std::string &fileName)
{
    std::ifstream ifs(fileName.c_str());
    if(ifs.fail()) throw std::runtime_error("file not found");

    std::vector<std::string> contents;
    std::string buff;
    while(getline(ifs, buff)) {
        std::string::size_type dollarPos = buff.find('$');
        if(dollarPos != std::string::npos) {
            buff = buff.substr(0, dollarPos);
        }
        contents.push_back(buff);
    }

    ifs.close();
    std::ofstream ofs(fileName.c_str());
    for(const auto &data: contents) {
        ofs << data << std::endl;
    }
}

}  // end anonymous namespace


class mcnpinputtest : public QObject
{
    Q_OBJECT

public:
    mcnpinputtest();
    ~mcnpinputtest();

private:
    // DATA_DIRとCURRENT_DIR_は一致する場合もあれば一致しない場合もある。
    const std::string DATA_DIR_;  // 元データのあるディレクトリ
    const std::string CURRENT_DIR_;  // カレントディレクトリ　＝　テスト実行ディレクトリ
    void copy_file(const std::string &filename);

private slots:
    void test_case1();

};




mcnpinputtest::mcnpinputtest()
    :DATA_DIR_(QFileInfo(__FILE__).dir().absolutePath().toStdString()),
      CURRENT_DIR_(std::filesystem::current_path().u8string())
{
    std::cout << "current ===" << std::filesystem::current_path().u8string();
    namespace sf = std::filesystem;
    copy_file("test.mcn");
    copy_file("cells.mcn");
    copy_file("inner_cells.mcn");
    copy_file("comment.mcn");
    copy_file("surface.mcn");
    copy_file("transform.mcn");
    copy_file("material.mcn");

    copy_file("expected.mcn");
    copy_file("expected.cell");
    copy_file("expected.surf");
    copy_file("expected.tr");
    copy_file("expected.mat");
}


/*
 * MCNP/PHITSで入力ファイルから他のファイルをインクルードする時の相対パス起点は
 * 「入力ファイルを含むフォルダ」ではなく、「実行時のカレントフォルダ」である。
 * これは不自然かつテストしづらいけど実際そういう実装になっているからしゃーない。
 *
 */

mcnpinputtest::~mcnpinputtest() {}

// ファイルをDATA_DIRからカレントフォルダへコピーする。同一ファイルならコピーしない
void mcnpinputtest::copy_file(const std::string &filename)
{
    namespace sf = std::filesystem;
    sf::path source = sf::path(DATA_DIR_ + "/" + filename);
    sf::path dest = sf::path(CURRENT_DIR_ + "/" + filename);
    if(!std::filesystem::equivalent(source, dest)) {
        sf::copy_file(source, dest, sf::copy_options::overwrite_existing);
    }
}



void mcnpinputtest::test_case1()
{
    namespace stf = std::filesystem;
    conf::Config conf;


    // 自動テストではカレントフォルダはDATA_DIR_ではなく適当なワーキングフォルダが設定されるので、
    // カレントフォルダを使う(ファイル類はコンストラクタでコピー済み)
    std::shared_ptr<const stf::path> INPUT_FILE = std::make_shared<const stf::path>(DATA_DIR_ + "/test.mcn");
//    std::shared_ptr<const stf::path> INPUT_FILE = std::make_shared<const stf::path>(std::filesystem::current_path().u8string() + "/test.mcn");

    const std::string EXPECTED_FILE = CURRENT_DIR_ + "/expected.mcn";
    const std::string RESULT_FILE   = CURRENT_DIR_ + "/result.mcn";

    auto inp = std::make_shared<inp::mcnp::McnpInput>(INPUT_FILE, conf);
    inp->init();
    std::ofstream ofs(RESULT_FILE.c_str());
    inp->dumpData(ofs);
    RemoveComments(RESULT_FILE);
    RemoveComments(EXPECTED_FILE);

    QCOMPARE(GetHash(RESULT_FILE), GetHash(EXPECTED_FILE));


    // cell, surf, data切り分け
    const std::string RESULT_CELL = CURRENT_DIR_ + "/result.cell";
    const std::string RESULT_SURF = CURRENT_DIR_ + "/result.surf";
    const std::string RESULT_TR = CURRENT_DIR_ + "/result.tr";
    const std::string RESULT_MAT = CURRENT_DIR_ + "/result.mat";
    const std::string EXPECT_CELL = CURRENT_DIR_ + "/expected.cell";
    const std::string EXPECT_SURF = CURRENT_DIR_ + "/expected.surf";
    const std::string EXPECT_TR = CURRENT_DIR_ + "/expected.tr";
    const std::string EXPECT_MAT = CURRENT_DIR_ + "/expected.mat";
    std::ofstream cof(RESULT_CELL), sof(RESULT_SURF), tof(RESULT_TR), mof(RESULT_MAT);
    inp::InputData::dumpData(cof, inp->cellCards());
    inp::InputData::dumpData(sof, inp->surfaceCards());
    inp::InputData::dumpData(tof, inp->transformCards());
    inp::InputData::dumpData(mof, inp->materialCards());


    QCOMPARE(GetHash(RESULT_CELL), GetHash(EXPECT_CELL));
    QCOMPARE(GetHash(RESULT_SURF), GetHash(EXPECT_SURF));
    QCOMPARE(GetHash(RESULT_TR), GetHash(EXPECT_TR));
    QCOMPARE(GetHash(RESULT_MAT), GetHash(EXPECT_MAT));
}

QTEST_APPLESS_MAIN(mcnpinputtest)

#include "tst_mcnpinputtest.moc"
