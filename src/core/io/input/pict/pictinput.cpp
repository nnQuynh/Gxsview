/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "pictinput.hpp"

#include <fstream>
#include <cassert>
#include <regex>
#include <stdexcept>
#include <string>
#include <tuple>


#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/file_utils.hpp"

#include "core/io/input/cg/cgconversionmap.hpp"
#include "core/io/input/cg/cgbody.hpp"
#include "core/io/input/cg/cgzone.hpp"

namespace {

constexpr char DUMMY_DENSITY_STR[] = "-1.111";
constexpr int OUTER_VOID_CELL_NUMBER = 9999;

constexpr char CARD_END[] = "end";
constexpr char CARD_CGEND[] = "cend";
constexpr char CARD_GEND[] = "gend";
constexpr char CARD_MATSTART[] = "msta";



// CSTA行の読み取り方法
std::vector<std::string> getCSTAParams(const std::string &str, inp::pict::TYPE type)
{
    if(type == inp::pict::TYPE::FIXED) {
        const int DATA_WIDTH = 12;
        const int OFFSET = 11;
        const int numData = (str.size()-OFFSET)/DATA_WIDTH;
        std::vector<std::string> params(2);
        params.at(0) = str.substr(3, 3);
        params.at(1) = str.substr(6, 5);
        for(int i = 0; i < numData; ++i) {
            params.emplace_back(str.substr(OFFSET + i*DATA_WIDTH, DATA_WIDTH));
        }
        return params;
    } else {
        const std::string SEPARATOR = (type == inp::pict::TYPE::FREE) ? " " : ",";
        return utils::splitString(SEPARATOR, str, true);
    }
}
// CSTAの継続行の場合
std::vector<std::string> getCSTAParams2(const std::string &str, inp::pict::TYPE type)
{
    if(type == inp::pict::TYPE::FIXED) {
        const int DATA_WIDTH = 12;
        const int OFFSET = 11;
        const int numData = (str.size()-OFFSET)/DATA_WIDTH;
        std::vector<std::string> params;
        for(int i = 0; i < numData; ++i) {
            params.emplace_back(str.substr(OFFSET + i*DATA_WIDTH, DATA_WIDTH));
        }
        return params;
    } else {
        const std::string SEPARATOR = (type == inp::pict::TYPE::FREE) ? " " : ",";
        return utils::splitString(SEPARATOR, str, true);
    }
}

// CPRM行の読み取り方法
std::vector<std::string> getCPRMParams(const std::string &str, inp::pict::TYPE type)
{
    if(type == inp::pict::TYPE::FIXED) {
        const int DATA_WIDTH = 8;
        // +1するのは末尾のデータでは最後の1xが省略されている場合が有るため
        int numData = static_cast<int>((str.size()-12+1)/DATA_WIDTH);
        std::vector<std::string> params(1);
        params.at(0) = str.substr(3, 3);
        for(int i = 0; i < numData; ++i) {
            params.emplace_back(str.substr(12+i*DATA_WIDTH, 2));  // 空白か"OR
            params.emplace_back(str.substr(14+i*DATA_WIDTH, 5));  // 面番号
        }
        return params;
    } else {
        const std::string SEPARATOR = (type == inp::pict::TYPE::FREE) ? " " : ",";
        return utils::splitString(SEPARATOR, str, true);
    }
}

// MMAT行の読み取り
std::vector<std::string> getMMATParams(const std::string &str, inp::pict::TYPE type)
{
    if(type == inp::pict::TYPE::FIXED) {
        const int DATA_WIDTH = 4;
        int numData = static_cast<int>((str.size())/DATA_WIDTH);
        std::vector<std::string> params;
        for(int i = 0; i < numData; ++i) {
            params.emplace_back(str.substr(i*DATA_WIDTH, DATA_WIDTH));
        }
        return params;
    } else {
        const std::string SEPARATOR = (type == inp::pict::TYPE::FREE) ? " " : ",";
        return utils::splitString(SEPARATOR, str, true);
    }
}


// GCNT行の読み取り
std::vector<int> getGCNTParams(const std::string &str, inp::pict::TYPE type, inp::pict::GEOM geom)
{
    using Rerr = std::runtime_error;
    namespace ip = inp::pict;
    constexpr int WIDTH = 6;
    size_t sz = inp::pict::getNumGCNTParams(geom);
    std::vector<int> params;

    if(type == ip::TYPE::FIXED) {
        for(size_t i = 0; i < sz; ++i) {
            params.emplace_back(utils::stringTo<int>(str.substr(i+WIDTH, WIDTH)));
        }
    } else {
        const std::string SEPARATOR = (type == ip::TYPE::FREE) ? " " : ",";
        params = utils::stringVectorTo<int>(utils::splitString(SEPARATOR, str, true));
    }
    // check
    if(params.size() != sz) {
        std::stringstream ess;
        ess << "GCNT size should be " << sz << ", actual=" << params.size();
        throw Rerr(ess.str());
    }
    return params;
}
// GPRM行
std::vector<double> getGPRMParams(const std::string &str, inp::pict::TYPE type)
{
    namespace ip = inp::pict;
    if(type == ip::TYPE::FIXED) {
        constexpr int DATA_WIDTH = 15;
        int numParams = str.size()/DATA_WIDTH;
        std::vector<double> params;
        for(int i = 0; i < numParams; ++i) {
            params.emplace_back(utils::stringTo<double>(str.substr(i+DATA_WIDTH, DATA_WIDTH)));
        }
        return params;
    } else {
        const std::string SEPARATOR = (type == ip::TYPE::FREE) ? " " : ",";
        return utils::stringVectorTo<double>(utils::splitString(SEPARATOR, str));
    }
}

std::vector<std::string> getMaterialStrings(const inp::DataLine &numMatDl,
                                            const inp::DataLine &matDl,
                                            inp::pict::TYPE type)
{
    int numMaterials = utils::stringTo<int>(numMatDl.data);
    std::vector<std::string> materialStrings = getMMATParams(matDl.data, type);
    if(numMaterials > static_cast<int>(materialStrings.size())) {
        std::stringstream ess;
        ess << utils::location(numMatDl.pos())
            << " Number of Materials " << numMaterials
            << " and actual number entered " << materialStrings.size()
            << " are different";
        throw std::invalid_argument(ess.str());
    }
    return materialStrings;
}


std::list<inp:: DataLine> createMaterialCard(const std::shared_ptr<const std::filesystem::path> &file,
                                             size_t line,
                                             const std::vector<std::string> &materialStrings)
{
    std::set<int> materialSet;
    for(const auto &matStr: materialStrings) {
        materialSet.emplace(utils::stringTo<int>(matStr));
    }
    std::list<inp::DataLine> materialCards;
    for(const auto &matNum: materialSet) {
        if(matNum == 0) continue;
        std::stringstream ssm;
        ssm << "M" << matNum << "  1001  1";
        materialCards.emplace_back(file, line, ssm.str());
    }
    return materialCards;
}



}  // end anonymous namespace





inp::pict::PictInput::PictInput(
        const std::shared_ptr<const std::filesystem::path> &absInpPath,
        const conf::Config &conf
        )
    :InputData(absInpPath, conf),
      format_(FORMAT::UNDEFINED), type_(TYPE::UNDEFINED), isTimeDependent_(false)
{
    config_.mode = McMode::PICT;
}

void inp::pict::PictInput::init()
{
    /*
     * この関数では基底クラスの4リストlist<DataLine>である cellCards_, surfaceCards_, materialCards_, transformCards_;
     * を初期化する。
     * MARSではtransformは無いのでのととりあえずmaterialはよくわからないのでcell, surfaceを作成する。
     */


    // InputData::readFile()を使いたいとことではあるが、それだと後半の粒子飛跡データまで読み込んでしまう。
    // 故に手動でmaterialデータの終わりまで読む。ここですべて小文字化する。
    std::string buff;
    std::ifstream ifs(absInputFilePath_->string().c_str());
    if(ifs.fail()) {
        throw std::runtime_error(std::string("File ") + absInputFilePath_->u8string() + " not found");
    }
    size_t line = 0;
    while(utils::GetLine(ifs, buff, line, false)) {
        utils::tolower(&buff);  // pictファイルはincludeが無いので小文字化しても問題ないはず
        // 無駄なコンマが文末にある場合ここで削除
        if(!buff.empty() && buff.back() == ',') buff = buff.substr(0, buff.size()-1);
        dataLines_.push_back(DataLine(absInputFilePath_, line, buff));
        // 後半の粒子飛跡部分は読み込まない.fixed形式を想定してここではtrimしない
        if(utils::trimmed(buff) == "mend") break;
    }


    const std::string FILE_NAME = absInputFilePath_->u8string();
    const std::string UNEXPECTED_EOF = utils::location(FILE_NAME, dataLines_.back().line) + " Unexpected EOF";

    // 1行目はCSTA行
    if(dataLines_.empty()) throw std::runtime_error("Empty input file");
    std::tie(format_, type_, isTimeDependent_) = getFormatType(dataLines_.front().data);
    dataLines_.pop_front();

    if(dataLines_.empty()) throw std::runtime_error("Empty pict file body");

    auto numArgsMap = inp::getNumArgsMap();

//    mDebug() << "format, type, timedep ===" << format_ << type_ << isTimeDependent_;

    if(format_ == FORMAT::CSTA) {
        // 2行目〜ENDまではCSYM.ただここの部分は行単位の入力になっていないのでstringstreamへ移す
        DataLine dl;
        while(dl = dataLines_.front(), dataLines_.pop_front(), utils::trimmed(dl.data) != CARD_END) {
            std::vector<std::string> cgParams = getCSTAParams(dl.data, type_);
            if(cgParams.size() < 3) {
                throw std::invalid_argument(utils::location(dl.file->u8string(), dl.line)
                                            + " Too few CSTA parameter");
            }
            std::string mnemonic = cgParams.at(0);
            std::string idStr = cgParams.at(1);
            cgParams = std::vector<std::string>{cgParams.cbegin()+2, cgParams.cend()};  // 前2個削除
            auto mnemonicIt = numArgsMap.find(mnemonic);
            if(mnemonicIt == numArgsMap.cend()) {
                throw std::invalid_argument(utils::location(dl.file->u8string(), dl.line)
                                            + mnemonic + " is invalid mnemonic.");
            }
            size_t numParams = mnemonicIt->second;
            // パラメータが足りなければ次の行も読み込む
            if(numParams > cgParams.size()) {
                if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
                auto nextParams = getCSTAParams2(dataLines_.front().data, type_);
                dataLines_.pop_front();
                cgParams.insert(cgParams.cend(), nextParams.cbegin(), nextParams.cend());

            }
            // Surfaceカード1行できた。
            CGBody cgbody(std::move(mnemonic), utils::stringTo<int>(idStr), utils::stringVectorTo<double>(cgParams));
            surfaceCards_.emplace_back(dl.file, dl.line, cgbody.toInputString());

            if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
        }


        // #### ここからCPRM (セルカード相当)
        // この時点では材料データが欠けているのでセルデータが生成できない。
        // このため一時的にcprmLiesにデータを貯めておく。
        std::vector<DataLine> cprmLines;
        while(cprmLines.emplace_back(std::move(dataLines_.front())),
              dataLines_.pop_front(),
              utils::trimmed(cprmLines.back().data) != CARD_END) {
            if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
        }
        cprmLines.pop_back();  // "end" だけのデータ行は不要

        if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
        assert(utils::trimmed(dataLines_.front().data) == CARD_CGEND);
        dataLines_.pop_front();
        if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
        assert(utils::trimmed(dataLines_.front().data) == CARD_MATSTART);
        dataLines_.pop_front();

        // ##### ここからMSTA (材料カード相当)。多分1行データと思って良さそう。
        if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
        DataLine numMatDl = dataLines_.front();
        dataLines_.pop_front();
        if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
        DataLine matDl = dataLines_.front();
        dataLines_.pop_front();
        std::vector<std::string> materialStrings = getMaterialStrings(numMatDl, matDl, type_);
        materialCards_ = createMaterialCard(numMatDl.file, numMatDl.line, materialStrings);

        // ##### データが揃ったのでcellカードを作る
        assert(cprmLines.size() <= materialStrings.size());
        std::vector<std::string> allCellNames;
        for(size_t i = 0; i < cprmLines.size(); ++i) {
            const DataLine &cl = cprmLines.at(i);
            auto cellParams = getCPRMParams(cl.data, type_);
            if(cellParams.size() < 2) {
                throw std::invalid_argument(utils::location(cl.pos()) + " Too few CRPM parameters");
            }
            std::stringstream cellss;
            int matNum = utils::stringTo<int>(materialStrings.at(i));
            std::string density = (matNum == 0) ? "" : DUMMY_DENSITY_STR;
            cellss << cellParams.at(0) << " " << matNum << " " << density;
            allCellNames.push_back(cellParams.at(0));
            for(size_t j = 1; j < cellParams.size(); ++j) {
                std::string param = utils::trimmed(cellParams.at(j));
                // どうやらPICTのCG方式は内外逆向きのようなので反転させる。あとORは:に置き換え。
                if(param.find_first_not_of(" \t") == std::string::npos) {
                    continue;
                } else if(param == "or") {
                    param = ":";
                } else if(param.front() == '-') {
                    param = param.substr(1);
                } else if (param.front() == '+') {
                    param = "-" + param.substr(1);
                } else {
                    param = "-" + param;
                }
                cellss << " " << param;
            }
            cellCards_.emplace_back(cl.file, cl.line, cellss.str());
        }
        // TODO CSTA体系でもouter voidを作ったほうが何かと便利
        std::string voidDefinition = std::to_string(OUTER_VOID_CELL_NUMBER) + "  0 ";
        for(const auto &name: allCellNames) {
            voidDefinition += " #" + name;
        }
        cellCards_.emplace_back(cprmLines.back().file, 0, voidDefinition);

    // end  format_ == FORMAT::CSTA
    // ここからGSTA(球、円筒、平板)の場合
    } else if(format_ == FORMAT::GSTA) {
        GEOM geom = inp::pict::stringToGeom(utils::trimmed(dataLines_.front().data));
        dataLines_.pop_front();

        if(geom == GEOM::SPHERE) {
            createSphericalGeometry();
        } else if(geom == GEOM::CYLINDER) {
            createCylinderGeometry();
        } else if(geom == GEOM::SLAB) {
            createSlabGeometry();
        } else {
            throw std::runtime_error(geomToString(geom) + " is not supported PICT geometry");
        }
    }

//    for (const auto &dlc: cellCards_) mDebug() <<"dlc==="<< dlc;
//    for (const auto &dls: surfaceCards_) mDebug() <<"dls===" << dls;
//    for (const auto &dlm: materialCards_) mDebug()<<"dlm===" << dlm;

#ifdef ENABLE_GUI
    emit InputData::requestOpenTrackFile(std::make_pair(inp::ptrack::FORMAT::PICT, absInputFilePath_->u8string()));
#endif
}

std::vector<phys::ParticleType> inp::pict::PictInput::particleTypes() const
{
    return std::vector<phys::ParticleType>{phys::ParticleType::PHOTON};
}

void inp::pict::PictInput::createSphericalGeometry()
{
    size_t geomLine = dataLines_.front().line;
    const std::string UNEXPECTED_EOF
            = utils::location(absInputFilePath_->u8string(), dataLines_.back().line) + " Unexpected EOF";
    std::vector<int> gcnt = getGCNTParams(dataLines_.front().data, type_, GEOM::SPHERE);

    std::vector<double> bounds;  // boundsArray[0]がx方向の境界位置(cm)
    size_t lineNumber = 0;
    while(static_cast<int>(bounds.size()) < gcnt.at(0)) {
        if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
        std::vector<double> params = getGPRMParams(dataLines_.front().data, type_);
        lineNumber = dataLines_.front().line;
        dataLines_.pop_front();
        bounds.insert(bounds.cend(), params.cbegin(), params.cend());
    }
    // surface card
    int baseNumber = 100;
    int n = 0;
    for(const double &rpos: bounds) {
        auto surfData = std::to_string(baseNumber + (++n)) + "  SO " + std::to_string(rpos);
        surfaceCards_.emplace_back(absInputFilePath_, lineNumber, surfData);
    }

    if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
    assert(utils::trimmed(dataLines_.front().data) == CARD_GEND);
    dataLines_.pop_front();
    assert(utils::trimmed(dataLines_.front().data) == CARD_MATSTART);
    dataLines_.pop_front();

    // ここからmaterial
    if(dataLines_.size() < 2) throw std::runtime_error(UNEXPECTED_EOF);
    DataLine numMatDl = dataLines_.front(); dataLines_.pop_front();
    DataLine matDl = dataLines_.front(); dataLines_.pop_front();
    std::vector<std::string> materialStrings = getMaterialStrings(numMatDl, matDl, type_);
    materialCards_ = createMaterialCard(numMatDl.file, numMatDl.line, materialStrings);

    // cell card
    int cellNumber = 0;
    int numCells = bounds.size();
    for(int i = 0; i < numCells; ++i) {
        std::stringstream ssc;
        std::string matStr = materialStrings.at(i);
        std::string densStr = (matStr == "0") ? "" : DUMMY_DENSITY_STR;
        ssc << ++cellNumber << " " << matStr << " " << densStr;
        ssc << " " << ((i ==0) ? "" : std::to_string(baseNumber + i)) << " " << -(baseNumber + i +1);
        cellCards_.emplace_back(absInputFilePath_, geomLine, ssc.str());
    }
    // outer voidを追加する
    std::stringstream ss;
    ss << 9999 << " " << 0 << "  " << (baseNumber + bounds.size());
    cellCards_.emplace_back(absInputFilePath_, geomLine, ss.str());
}


void inp::pict::PictInput::createCylinderGeometry()
{
    size_t geomLine = dataLines_.front().line;
    const std::string UNEXPECTED_EOF
            = utils::location(absInputFilePath_->u8string(), dataLines_.back().line) + " Unexpected EOF";

    std::vector<int> gcnt = getGCNTParams(dataLines_.front().data, type_, GEOM::CYLINDER);
    dataLines_.pop_front();
    std::array<std::vector<double>, 2> boundsArray;  // boundsArray[0]がr方向の境界位置(cm) [1]がz
    std::array<size_t, 2> lineNumbers;
    for(size_t i = 0; i < boundsArray.size(); ++i) {
        while(static_cast<int>(boundsArray.at(i).size()) < gcnt.at(i)) {
            if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
            std::vector<double> params = getGPRMParams(dataLines_.front().data, type_);
            lineNumbers[i] = dataLines_.front().line;
            dataLines_.pop_front();
            boundsArray.at(i).insert(boundsArray.at(i).cend(), params.cbegin(), params.cend());
        }
    }
    // surfacecard
    std::array<std::string, 2> planeName{"cz", "pz"};
    std::array<int, 2> baseNumbers{100, 200};  // cz は101から、pzは201から…
    for(size_t i = 0; i < boundsArray.size(); ++i) {
        int n = 0; //baseNumberに足す面の番号
        for(const double &xpos: boundsArray.at(i)) {
            auto surfData = std::to_string(baseNumbers.at(i) + (++n)) + " " +  planeName[i] + " " + std::to_string(xpos);
            surfaceCards_.emplace_back(absInputFilePath_, lineNumbers.at(i), surfData);
        }
    }

    if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
    assert(utils::trimmed(dataLines_.front().data) == CARD_GEND);
    dataLines_.pop_front();
    assert(utils::trimmed(dataLines_.front().data) == CARD_MATSTART);
    dataLines_.pop_front();

    // ここからmaterial
    if(dataLines_.size() < 2) throw std::runtime_error(UNEXPECTED_EOF);
    DataLine numMatDl = dataLines_.front(); dataLines_.pop_front();
    DataLine matDl = dataLines_.front(); dataLines_.pop_front();
    std::vector<std::string> materialStrings = getMaterialStrings(numMatDl, matDl, type_);
    /*
     * CGVIEWのvoidの与え方は謎で
     * CYLS
     *      2     4
     *   0.381E+01  0.481E+01
     *   0.000E+00  0.200E+01  0.560E+01  0.760E+01
     *      * MSTA
     *    9
     *    0   4   4   2   4   4   4   0   0
     *
     * のようになっていて領域の数と材料指定が不整合を起こしている。
     * おそらく材料指定の最初のエントリは意味が無いので
     * 最初に０が出たら削除する。(おそらく最後の0にも意味はなさそうだが使わないのでほっておく)
     */
    assert(!materialStrings.empty());
    if(utils::stringTo<int>(materialStrings.front()) == 0) {
        materialStrings = std::vector<std::string>(materialStrings.begin()+1, materialStrings.end());
    }
    materialCards_ = createMaterialCard(numMatDl.file, numMatDl.line, materialStrings);


    int RBASE_NUMBER = baseNumbers[0];  //  円筒面の番号は100から開始
    int ZBASE_NUMBER = baseNumbers[1];  //  ｚ面の番号は200から開始

    // cell card
    int cellNumber = 0;
    int nr = boundsArray[0].size();  // r方向は内側には境界が無いので-1しない
    int nz = boundsArray[1].size()-1;
    const int numCells = nr*nz;  // outer void を除くセル数
    for(int i = 0; i < numCells; ++i) {
        int rindex = i%nr;
        int zindex = i/nr + 1;
//        mDebug() << "i ===" << i << "rz===" << rindex << zindex;
        std::stringstream ssc;
        std::string matStr = materialStrings.at(i);
        std::string densStr = (matStr == "0") ? "" : DUMMY_DENSITY_STR;
        ssc << ++cellNumber << " " << matStr << " " << densStr;
        ssc << " " << (rindex == 0 ? "" : std::to_string(RBASE_NUMBER + rindex)) << " " << -(RBASE_NUMBER + rindex +1);
        ssc << " " << (ZBASE_NUMBER + zindex) << " " << -(ZBASE_NUMBER + zindex +1);
        cellCards_.emplace_back(absInputFilePath_, geomLine, ssc.str());
    }
    // outer voidを追加する
    std::stringstream ss;
    ss << OUTER_VOID_CELL_NUMBER << " " << 0 << " "
       << (RBASE_NUMBER+boundsArray[0].size()) << ":"
       << -(ZBASE_NUMBER+1) << ":" << (ZBASE_NUMBER+boundsArray[1].size()) << ":";
    cellCards_.emplace_back(absInputFilePath_, geomLine, ss.str());
}


void inp::pict::PictInput::createSlabGeometry()
{
    size_t geomLine = dataLines_.front().line;
    const std::string UNEXPECTED_EOF
            = utils::location(absInputFilePath_->u8string(), dataLines_.back().line) + " Unexpected EOF";

    std::vector<int> gcnt = getGCNTParams(dataLines_.front().data, type_, GEOM::SLAB);
    dataLines_.pop_front();
    std::array<std::vector<double>, 3> boundsArray;  // boundsArray[0]がx方向の境界位置(cm)
    std::array<size_t, 3> lineNumbers;
    for(size_t i = 0; i < boundsArray.size(); ++i) {
        while(static_cast<int>(boundsArray.at(i).size()) < gcnt.at(i)) {
            if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
            std::vector<double> params = getGPRMParams(dataLines_.front().data, type_);
            lineNumbers[i] = dataLines_.front().line;
            dataLines_.pop_front();
            boundsArray.at(i).insert(boundsArray.at(i).cend(), params.cbegin(), params.cend());
        }
    }
    // surfacecard
    std::array<std::string, 3> planeName{"px", "py", "pz"};
    std::array<int, 3> baseNumbers{100, 200, 300};  // px は100から、pyは200から…
    for(size_t i = 0; i < boundsArray.size(); ++i) {
        int n = 0; //baseNumberに足す面の番号
        for(const double &xpos: boundsArray.at(i)) {
            auto surfData = std::to_string(baseNumbers.at(i) + (++n)) + " " +  planeName[i] + " " + std::to_string(xpos);
            surfaceCards_.emplace_back(absInputFilePath_, lineNumbers.at(i), surfData);
        }
    }

    if(dataLines_.empty()) throw std::runtime_error(UNEXPECTED_EOF);
    assert(utils::trimmed(dataLines_.front().data) == CARD_GEND);
    dataLines_.pop_front();
    assert(utils::trimmed(dataLines_.front().data) == CARD_MATSTART);
    dataLines_.pop_front();

    // ここからmaterial
    if(dataLines_.size() < 2) throw std::runtime_error(UNEXPECTED_EOF);
    DataLine numMatDl = dataLines_.front(); dataLines_.pop_front();
    DataLine matDl = dataLines_.front(); dataLines_.pop_front();
    std::vector<std::string> materialStrings = getMaterialStrings(numMatDl, matDl, type_);
    /*
     * CGVIEWのvoidの与え方は謎で
     * SLAB
     *      2     2     4
     *         -5.0000         5.0000
     *         -5.0000         5.0000
     *          0.0000         5.0000        15.0000        20.0000
     * MSTA
     *    6
     *    0   4   3   4   0   0
     * のようになっていて領域の数と材料指定が不整合を起こしている。
     * おそらく材料指定の最初のエントリは意味が無いので
     * 最初に０が出たら削除する。(おそらく最後の0にも意味はなさそうだが使わないのでほっておく)
     */
    assert(!materialStrings.empty());
    if(utils::stringTo<int>(materialStrings.front()) == 0) {
        materialStrings = std::vector<std::string>(materialStrings.begin()+1, materialStrings.end());
    }
    materialCards_ = createMaterialCard(numMatDl.file, numMatDl.line, materialStrings);



    // cell card
    int cellNumber = 0;
    int xn = boundsArray[0].size()-1;
    int yn = boundsArray[1].size()-1;
    int zn = boundsArray[2].size()-1;
    int numCells = xn*yn*zn;
    for(int i = 0; i < numCells; ++i) {
        // FIXME ここのセルの並びは適当。サンプルと仕様の説明が少なすぎてセルの並び順がわからない
        int xindex = (i%(xn*yn))%yn + 1;
        int yindex = (i%(xn*yn))/yn + 1;
        int zindex = i/(xn*yn) + 1;
//        mDebug() << "i ===" << i << "xyz===" << xindex << yindex << zindex;
        std::stringstream ssc;
        std::string matStr = materialStrings.at(i);
        std::string densStr = (matStr == "0") ? "" : DUMMY_DENSITY_STR;
        ssc << ++cellNumber << " " << matStr << " " << densStr;
        ssc << " " << (baseNumbers[0] + xindex) << " " << -(baseNumbers[0] + xindex +1);
        ssc << " " << (baseNumbers[1] + yindex) << " " << -(baseNumbers[1] + yindex +1);
        ssc << " " << (baseNumbers[2] + zindex) << " " << -(baseNumbers[2] + zindex +1);
        cellCards_.emplace_back(absInputFilePath_, geomLine, ssc.str());
    }
    // outer voidを追加する
    std::stringstream ss;
    ss << 9999 << " " << 0 << " "
       << -(baseNumbers[0]+1) << ":" << (baseNumbers[0]+boundsArray[0].size()) << ":"
       << -(baseNumbers[1]+1) << ":" << (baseNumbers[1]+boundsArray[1].size()) << ":"
       << -(baseNumbers[2]+1) << ":" << (baseNumbers[2]+boundsArray[2].size());
    cellCards_.emplace_back(absInputFilePath_, geomLine, ss.str());
}



