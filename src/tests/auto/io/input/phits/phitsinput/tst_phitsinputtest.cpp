/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include <QtTest>

// add necessary includes here


#include <iostream>
#include <memory>
#include <string>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include "core/io/input/phits/phitsinput.hpp"

namespace {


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





class phitsinputtest : public QObject
{
    Q_OBJECT

public:
    phitsinputtest();
    ~phitsinputtest();

private:
    const std::string DATA_DIR_;
    const std::string CURRENT_DIR_;
    void copy_file(const std::string &filename);

private slots:
    void test_case1();

};

phitsinputtest::phitsinputtest()
    :DATA_DIR_(QFileInfo(__FILE__).dir().absolutePath().toStdString()),
      CURRENT_DIR_(std::filesystem::current_path().u8string())
{
    // 実行ディレクトリがどこでも正しいテストになるように、
    // カレントディレクトリにファイル類をコピーする。
    namespace sf = std::filesystem;
    copy_file("test.phi");
    copy_file("set.phi");
    copy_file("cells.phi");
    copy_file("inner_cells.mcn");
    copy_file("surface.mcn");
    copy_file("transform.mcn");
    copy_file("material.mcn");
    copy_file("expected.phi");

}


phitsinputtest::~phitsinputtest() {}

// データフォルダ(このソースのあるフォルダ)から
// 実行フォルダ(カレントディレクトリ)へファイルをコピーする
void phitsinputtest::copy_file(const std::string &filename)
{
    namespace sf = std::filesystem;
    sf::path source = sf::path(DATA_DIR_ + "/" + filename);
    sf::path dest = sf::path(CURRENT_DIR_ + "/" + filename);
    if(!std::filesystem::exists(source)) {
        throw std::runtime_error(std::string("file not found file=") + source.u8string());
    }
    if(!std::filesystem::equivalent(source, dest)) {
        sf::copy_file(source, dest, sf::copy_options::overwrite_existing);
    }
}






void phitsinputtest::test_case1()
{
    conf::Config conf;
    // include処理、comment削除, 連結、ijmr展開
    const std::string INPUT_FILE   = CURRENT_DIR_ + "/test.phi";
    const std::string EXPECTED_FILE = CURRENT_DIR_ + "/expected.phi";
    const std::string RESULT_FILE   = CURRENT_DIR_ + "/result.phi";
    auto inputFile = std::make_shared<const std::filesystem::path>(INPUT_FILE);
    auto input = std::make_shared<inp::phits::PhitsInput>(inputFile, conf);
    input->init();
    std::ofstream of(RESULT_FILE);
    input->dumpData(of);

    RemoveComments(RESULT_FILE);
    RemoveComments(EXPECTED_FILE);

    QCOMPARE(GetHash(RESULT_FILE), GetHash(EXPECTED_FILE));
}

QTEST_APPLESS_MAIN(phitsinputtest)

#include "tst_phitsinputtest.moc"
