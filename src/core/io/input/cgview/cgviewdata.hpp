/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CGVIEWDATA_HPP
#define CGVIEWDATA_HPP

#include <atomic>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef ENABLE_GUI
    #include <vtkActor.h>
    #include <vtkSmartPointer.h>
#endif

#include "core/math/nvector.hpp"
#include "core/physics/physconstants.hpp"
#include "core/io/input/pict/csta.hpp"


namespace cgv {

struct TrackSegment {
    TrackSegment(const std::string& p, const math::Point &pt, double e, int z, double w, double t)
        :ptype_(p), pos_(pt), energy_(e), zone_(z), weight_(w), time_(t)
    {}

    std::string toString() const;
    static TrackSegment fromString(const std::string &str, inp::pict::TYPE type);

    std::string ptype_;
    math::Point pos_;
    double energy_;
    int zone_;
    double weight_;
    double time_;
};
std::ostream &operator<<(std::ostream &os, const TrackSegment &ts);



struct Trajectory {
    Trajectory()
        : ptype_(""),
          energyRange_(std::make_pair(phys::MAX_ENERGY, -phys::MAX_ENERGY)),
          weightRange_(std::make_pair(phys::MAX_WEIGHT, -phys::MAX_WEIGHT)),
          timeRange_(std::make_pair(phys::MAX_TIME, -phys::MAX_TIME))
    {}
    std::string ptype_;
    std::vector<TrackSegment> trackSegments_;
    std::pair<double, double> energyRange_;
    std::pair<double, double> weightRange_;
    std::pair<double, double> timeRange_;
    void addSegment(TrackSegment && seg);
    // ヒストリのエネルギー、ウェイト、時間の範囲を返す。データなしならfirst>secondなる値を返す。
    const std::pair<double, double> &energyRange() const {return energyRange_;}
    const std::pair<double, double> &weightRange() const {return weightRange_;}
    const std::pair<double, double> &timeRange() const {return timeRange_;}

    std::string toString() const ;

};
std::ostream &operator <<(std::ostream &os, const Trajectory &trj);



struct History {
    // キーは粒子種
    std::unordered_map<std::string, std::vector<Trajectory>> trajectoryMap_;

    void merge(const History& hist);
    std::pair<double, double> energyRange(const std::string &ptype) const;
    std::pair<double, double> weightRange(const std::string &ptype) const;
    std::pair<double, double> timeRange(const std::string &ptype) const;
    long trajectoryCount() const ;
    std::string toString() const;
    std::set<std::string> particleKeys() const;

};
std::ostream &operator <<(std::ostream &os, const History &h);


class CgViewData{
public:
    // CGVIEWでの制御文字
    static constexpr char START[] = "0";
    static constexpr char END[] = "9";
    static constexpr char BLOCKEND[] = "-1";

    CgViewData();
    void clear();
    void read(const std::string &filePath,
              long maxHistory,
              int64_t maxDataSize,
              std::atomic_int64_t *dataSize,
              std::atomic_bool *stopFlag);
    long historyCount() const {return histories_.size();}
    std::map<long, History> &histories() {return histories_;}
    double maxTime() const {return maxTime_;}
    const std::set<std::string> &particleSet() const {return particleSet_;}
    std::pair<double, double> energyRange(const std::string &ptype) const;
    std::pair<double, double> weightRange(const std::string &ptype) const;
    std::pair<double, double> timeRange(const std::string &ptype) const;
    bool hasTimeInfo() const {return  maxTime_ < phys::MAX_TIME;}
    std::string toString() const;
    static size_t skipHeader(std::ifstream & ifs, size_t *line);


private:
    std::string filePath_;
    std::map<long, History> histories_;
    double maxTime_;
    std::set<std::string> particleSet_;


    std::string location(size_t line) const {return filePath_ + ":" + std::to_string(line);}
};



} // end namespace cgview

#endif // CGVIEW_HPP
