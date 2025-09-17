/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cgviewdata.hpp"

#include <atomic>
#include <fstream>
#include <regex>
#include <string>
#include <stdexcept>
#include <sstream>

#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/file_utils.hpp"
#include "core/io/input/pict/csta.hpp"

namespace {

// history番号指定行ならtrue、そうでなければfalse
bool CheckHistoryLine(const std::vector<std::string> &params)
{
    return params.size() == 2 && params.at(0) == cgv::CgViewData::START;
}

} // end anonymous namespace



std::string cgv::TrackSegment::toString() const
{
    std::stringstream ss;
    ss << ptype_ << ", " << pos_.toString()
       << ", E=" << energy_ << ", W=" << weight_ << ", T=" << time_;
    return ss.str();
}
std::ostream &cgv::operator<<(std::ostream &os, const cgv::TrackSegment &ts) {return os << ts.toString();}


cgv::TrackSegment cgv::TrackSegment::fromString(const std::string &str, inp::pict::TYPE type)
{
    using Rerror = std::runtime_error;
    try{
        std::vector<std::string> params;
        if(inp::pict::TYPE::FIXED == type){
            if(str.size() < 64) throw Rerror(str + " is not a valid CGVIEW track segment data line");
            params.clear();
            params.resize(7);
            params.at(0) = str.substr(0, 1);    // particle
            params.at(1) = str.substr(1, 13);   // px
            params.at(2) = str.substr(14, 13);  // py
            params.at(3) = str.substr(27, 13);  // pz
            params.at(4) = str.substr(40, 10);  // E
            params.at(5) = str.substr(50, 4);   // zone
            params.at(6) = str.substr(54, 10);  // weight
            if(str.size() > 64) params.emplace_back(str.substr(64));
        } else {
            const std::string SEPARATOR = (type == inp::pict::TYPE::FREE) ? " " : ",";
            params = utils::splitString(SEPARATOR, str);
        }

        if(params.size() < 7){
            std::stringstream ss;
            ss << "Too few params (required >= 7, actual = " << params.size() << ")\n"
               << "string = \"" << str << "\"";
            throw Rerror(ss.str());
        }
        std::string ptype = params.at(0);
//        phys::ParticleType ptype = phys::ParticleType::NOT_DEFINED;
//        int pint = utils::stringTo<int>(params.at(0));
//        if(pint == 4) {
//            ptype = phys::ParticleType::PHOTON;
//        } else if (pint == 5) {
//            ptype = phys::ParticleType::ELECTRON;
//        } else if (pint == 6) {
//            ptype = phys::ParticleType::POSITRON;
//        } else {
//            throw Rerror(std::string("Invalid particle type = ") + params.at(0));
//        }
        math::Point pt{
            utils::stringTo<double>(params.at(1)),
                    utils::stringTo<double>(params.at(2)),
                    utils::stringTo<double>(params.at(3))
        };

        double energy = utils::stringTo<double>(params.at(4));
        int zone = utils::stringTo<int>(params.at(5));
        double weight = utils::stringTo<double>(params.at(6));
        double time = phys::MAX_TIME;
        if(params.size() >= 8) time = utils::stringTo<double>(params.at(7));
        return TrackSegment(ptype, pt, energy, zone, weight ,time);

    } catch (std::exception &e) {
        std::stringstream ss;
        ss << "While creating CGVIEW track segments from a string, what =" << e.what();
        throw std::invalid_argument(ss.str());
    }
}



void cgv::Trajectory::addSegment(cgv::TrackSegment &&seg)
{
    if(energyRange_.first > seg.energy_) energyRange_.first = seg.energy_;
    if(energyRange_.second < seg.energy_) energyRange_.second = seg.energy_;
    if(weightRange_.first > seg.weight_) weightRange_.first = seg.weight_;
    if(weightRange_.second < seg.weight_) weightRange_.second = seg.weight_;
    if(timeRange_.first > seg.time_) timeRange_.first = seg.time_;
    if(timeRange_.second < seg.time_) timeRange_.second = seg.time_;
    trackSegments_.emplace_back(seg);
}

std::string cgv::Trajectory::toString() const
{
    std::stringstream ss;
//    ss << phys::particleTypeTostr(this->ptype_) << ":\n";
    for(const auto &seg: trackSegments_) {
        ss << seg << "\n";
    }
    return ss.str();
}
std::ostream &cgv::operator <<(std::ostream &os, const cgv::Trajectory &trj) { return os << trj.toString();}



void cgv::History::merge(const cgv::History &hist)
{
    for(auto &tp: trajectoryMap_) {
        const std::string &particle = tp.first;
        for(const auto &tp2: hist.trajectoryMap_) {
            if(particle == tp2.first) {
                tp.second.reserve(tp.second.size() + tp2.second.size());
                tp.second.insert(tp.second.end(), tp2.second.begin(), tp2.second.end());
            }
        }
    }
}

std::pair<double, double> cgv::History::energyRange(const std::string &ptype) const
{
    auto retPair = std::make_pair(phys::MAX_ENERGY, -phys::MAX_ENERGY);
    auto it = trajectoryMap_.find(ptype);
    if(it == trajectoryMap_.cend()) return retPair;
    for(const auto &trajectory: it->second) {
        auto range = trajectory.energyRange();
        if(retPair.first > range.first) retPair.first = range.first;
        if(retPair.second < range.second) retPair.second = range.second;
    }
    return retPair;
}

std::pair<double, double> cgv::History::weightRange(const std::string &ptype) const
{
    auto retPair = std::make_pair(phys::MAX_WEIGHT, -phys::MAX_WEIGHT);
    auto it = trajectoryMap_.find(ptype);
    if(it == trajectoryMap_.cend()) return retPair;
    for(const auto &trajectory: it->second) {
        auto range = trajectory.weightRange();
        if(retPair.first > range.first) retPair.first = range.first;
        if(retPair.second < range.second) retPair.second = range.second;
    }
    return retPair;
}

std::pair<double, double> cgv::History::timeRange(const std::string &ptype) const
{
    auto retPair = std::make_pair(phys::MAX_TIME, -phys::MAX_TIME);
    auto it = trajectoryMap_.find(ptype);
    if(it == trajectoryMap_.cend()) return retPair;
    for(const auto &trajectory: it->second) {
        auto range = trajectory.timeRange();
        if(retPair.first > range.first) retPair.first = range.first;
        if(retPair.second < range.second) retPair.second = range.second;
    }
    return retPair;
}

std::string cgv::History::toString() const
{
    std::stringstream ss;
    for(const auto &trajectoryPair: trajectoryMap_) {
        for(const auto &trajectory: trajectoryPair.second) {
            ss << "\n{" << trajectory << "}\n";
        }
    }
    return ss.str();
}

std::set<std::string> cgv::History::particleKeys() const
{
    std::set<std::string> keys;
    for(const auto &p: trajectoryMap_) keys.insert(p.first);
    return keys;
}
std::ostream &cgv::operator <<(std::ostream &os, const cgv::History &h) { return os << h.toString();}





/*
 * CGVIEWの粒子データはMENDの後なので、MENDが出てくるまでskipする
 */
size_t cgv::CgViewData::skipHeader(std::ifstream &ifs, size_t *line)
{
    size_t dataSize = 0;
    // この正規表現は文字列末端にCRがついていてもOK(\sにヒット)なのでCR削除関数は不要
    static auto MEND_PATTERN = std::regex(R"(^\s*MEND,?\s*$)", std::regex_constants::icase);
    std::string buff;
    while(!std::regex_search(buff, MEND_PATTERN)) {
        std::getline(ifs, buff);
        if(line) ++(*line);
        dataSize += buff.size()*sizeof(char);
        if(ifs.eof()) throw std::runtime_error("Unexpected EoF");
    }
    return dataSize;
}


cgv::CgViewData::CgViewData()
    : maxTime_(0)
{}

void cgv::CgViewData::clear()
{
    filePath_ = "";
    histories_.clear();
    maxTime_ = 0;
}


void cgv::CgViewData::read(const std::string &filePath, long maxHistory,
                           int64_t maxDataSize, std::atomic_int64_t *dataSize, std::atomic_bool *stopFlag)
{
    if(maxHistory <= 0) maxHistory = std::numeric_limits<long>::max();
    using Rerror = std::runtime_error;
    assert(dataSize);
    // ここからファイル読み込み処理
    filePath_ = filePath;
    std::ifstream ifs(utils::utf8ToSystemEncoding(this->filePath_.c_str()));
    if(ifs.fail()) throw Rerror(std::string("File not found. file =") + filePath_);

    // TODO 最初のヘッダでFREEかFIXEDかの形式が書いてある。
    // 一行目はフォーマットしていなので読み取る。
    std::size_t line = 0;
    std::string buff;
    if(!utils::GetLine(ifs, buff, line, true)) throw Rerror("Undexpected EOF");
    inp::pict::FORMAT format;
    inp::pict::TYPE type;
    bool isTimeDenendant;
    std::tie(format, type, isTimeDenendant) = inp::pict::getFormatType(buff);

    // CGVIEWの場合MENDまで飛ばす必要がある。
    dataSize->store(1 + CgViewData::skipHeader(ifs, &line));

    /*
     * picファイル中身は以下のような感じ
     * 0  1
     * 4  0.000000E+00  3.397719E+00  0.000000E+00  1.110E+00         2  1.000E+00 0.00000E+00
     * 4  0.000000E+00  3.397719E+00  2.000000E+00  1.110E+00         4  1.000E+00 6.67128E-11
     * -1
     * 5  4.259961E-02  3.425711E+00  3.729555E+00  1.346E-01         4  1.000E+00 1.28053E-10
     * 5  4.246934E-02  3.425473E+00  3.729244E+00  1.293E-01         4  1.000E+00 1.28078E-10
     * -1
     * 0  2
     * ....
     * -1
     * 9
     *
     * ９が出てきたらヒストリ１個終わり。ただし無い場合もある(その時はEoFで終わる)
     *
     */

    // 最初の行は cgview::START  history番号
    utils::GetLine(ifs, buff, line, true);
    dataSize->fetch_add(buff.size()*sizeof(char));
    auto params = utils::splitString(" ,", buff);
    if(!CheckHistoryLine(params)) throw Rerror(location(line) + " History number line is invalid");

    bool fileEnd = false;  // ターミネーター"9"が省略された場合にこれを検知してデータ読み取り終了するフラグ
    do {
        if(fileEnd) break;
        long historyNumber = utils::stringTo<long>(params.at(1));
        History history;
        // ヒストリ番号が出てきた次の行は必ず新しいTrajectoryの開始
        Trajectory trajectory;
        while(true) {
            // 読み込みキャンセル処理
            if(stopFlag && stopFlag->load()) {
                this->clear();
                dataSize->store(maxDataSize);
                return;
            }

            if(!utils::GetLine(ifs, buff, line, true)) throw Rerror(location(line) + " Unexpected EoF");
            dataSize->fetch_add(buff.size()*sizeof(char));
            params = utils::splitString(" ,", buff);
            // データ行判定かBlockEndかを判定
            if(params.size() != 1 || params.at(0) != CgViewData::BLOCKEND) {
                // ここで１行分のデータ保存
                TrackSegment seg = TrackSegment::fromString(buff, type);
                if(trajectory.ptype_.empty()) {
                    trajectory.ptype_ = seg.ptype_;
                    particleSet_.insert(trajectory.ptype_);
                }
                if(maxTime_ < seg.time_ ) maxTime_ = seg.time_;
                trajectory.addSegment(std::move(seg));

            } else {
                // BLOCKEND が出たらTrajectory終わりなので、保存・初期化して次の行を調べる。
                auto pit = history.trajectoryMap_.find(trajectory.ptype_);
                if(pit == history.trajectoryMap_.cend()) {
                    history.trajectoryMap_[trajectory.ptype_] = std::vector<Trajectory>{trajectory};
//                    history.trajectoryMap_[trajectory.ptype_] = std::vector<Trajectory>{std::move(trajectory)};
                } else {
//                    history.trajectoryMap_[trajectory.ptype_].emplace_back(trajectory);
                    history.trajectoryMap_[trajectory.ptype_].emplace_back(std::move(trajectory));
                }
                trajectory = Trajectory();

                //「次のデータブロック」「次のヒストリ」「粒子データ終わり」のどれか。
                // データブロック以外ならbreakで抜ける
                if(!utils::GetLine(ifs, buff, line, true)) {
                    // ファイル終わりならデータエンド"9"が有るはずだが省略される場合も
                    // 有るようなので、ここでデータが読めなくてもエラーにはせず終了する。
                    //throw Rerror(location(line) + " Unexpected EoF");
                    fileEnd = true;
                    break;
                }
                dataSize->fetch_add(buff.size()*sizeof(char));
                params = utils::splitString(" ,", buff);
                if(CheckHistoryLine(params) || params.at(0) == CgViewData::END) {
                    break;
                } else {
                    // ここで１行分のデータ保存
                    TrackSegment seg = TrackSegment::fromString(buff, type);
                    if(maxTime_ < seg.time_ ) maxTime_ = seg.time_;
                    if(trajectory.ptype_.empty()) {
                        trajectory.ptype_ = seg.ptype_;
                        particleSet_.insert(trajectory.ptype_);
                    }
                    trajectory.addSegment(std::move(seg));
                }
            }
        }

        // 同じヒストリ番号があったらマージする。
        auto ith = histories_.find(historyNumber);
        if(ith == histories_.cend()) {
            histories_.emplace(historyNumber, std::move(history));
        } else {
            ith->second.merge(history);
        }

        if(static_cast<long>(histories().size()) >= maxHistory) break;
        // ここに来た時にはparams,buffはヒストリ行か、CgViewData::End行かのどちらか
        if(params.at(0) == CgViewData::END) {
            fileEnd = !utils::GetLine(ifs, buff, line, true);
            dataSize->fetch_add(buff.size()*sizeof(char));
            if(!fileEnd) params = utils::splitString(" ,", buff);
            if(ifs.eof()) break;
        }
    } while (true);
//    // データが残っていないかチェック
//    if (static_cast<long>(histories().size()) >= maxHistory) {
//        auto result = GetLine(ifs, buff, line);
//        if(result && !buff.empty()) throw Rerror("Residual data exist.");
//    }

    dataSize->store(maxDataSize);
}

std::pair<double, double> cgv::CgViewData::energyRange(const std::string &ptype) const
{
    auto retPair = std::make_pair(phys::MAX_ENERGY, -phys::MAX_ENERGY);
    for(const auto &hpair: histories_) {
        //hpair.first: ヒストリ番号、　second:historyクラス
        auto range = hpair.second.energyRange(ptype);
        retPair.first = std::min(retPair.first, range.first);
        retPair.second = std::max(retPair.second, range.second);
    }
    return retPair;
}

std::pair<double, double> cgv::CgViewData::weightRange(const std::string &ptype) const
{
    auto retPair = std::make_pair(phys::MAX_WEIGHT, -phys::MAX_WEIGHT);
    for(const auto &hpair: histories_) {
        //hpair.first: ヒストリ番号、 second:historyクラス
        auto range = hpair.second.weightRange(ptype);
        retPair.first = std::min(retPair.first, range.first);
        retPair.second = std::max(retPair.second, range.second);
    }
    return retPair;
}

std::pair<double, double> cgv::CgViewData::timeRange(const std::string &ptype) const
{
    auto retPair = std::make_pair(phys::MAX_TIME, -phys::MAX_TIME);
    for(const auto &hpair: histories_) {
        //hpair.first: ヒストリ番号、 second:historyクラス
        auto range = hpair.second.timeRange(ptype);
        retPair.first = std::min(retPair.first, range.first);
        retPair.second = std::max(retPair.second, range.second);
    }
    return retPair;
}



std::string cgv::CgViewData::toString() const
{
    std::stringstream ss;
    ss << "File = " << filePath_ << "\n"
       << "Histories:\n";
    for(const auto &p: histories_) {
       ss << p.first  << ":" << p.second;
    }
    return ss.str();
}










