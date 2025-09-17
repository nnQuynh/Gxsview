/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "track.hpp"

#include <algorithm>
#include <sstream>

#include "core/utils/numeric_utils.hpp"
#include "core/utils/message.hpp"
#include "core/geometry/surface/surfacemap.hpp"
#include "core/geometry/surface/surface.hpp"

namespace {
bool compareSegments(const geom::Track::Segment &seg1, const geom::Track::Segment &seg2)
{
    return seg1.start_ < seg2.start_;
}

// 複数のTrackが同じ線上に乗っているかチェックする
bool isSameLine(const geom::Track &t1, const geom::Track &t2)
{
    if(!math::isSamePoint(t1.refPoint(), t2.refPoint())) {
        return false;
    } else if(!math::isSamePoint(t1.direction(), t2.direction())) {
        return false;
    } else {
        return true;
    }
}

}  // end anonymous namespace

std::string geom::Track::Segment::toString() const
{
    std::stringstream ss;
    ss << "{" << start_ << ", " << end_ << ": " << endSurfaceID_ <<"}";
    return ss.str();
}
std::ostream &geom::operator<<(std::ostream &os, const geom::Track::Segment &seg)
{
   return os << seg.toString();
}




geom::Track::Track(): direction_(math::Point::INVALID_VECTOR()) {}


geom::Track::Track(const math::Point &pt, const math::Vector<3> &dir, const std::vector<Segment> &segments)
    : refPoint_(pt), direction_(dir), segments_(segments)
{
    if(direction_.isZero()) {
        direction_ = math::Point::INVALID_VECTOR();
    } else {
        direction_.normalize();
        std::sort(segments_.begin(), segments_.end(), compareSegments);
    }
}
geom::Track::Track(const math::Point &pt, const math::Vector<3> &dir, const geom::Track::Segment &segment)
    : Track(pt, dir, Track::segvec_type{segment})
{}



bool geom::Track::isSameTrack(const geom::Track &t1, const geom::Track &t2, bool doCheckLine)
{
    if(doCheckLine) if(!isSameLine(t1, t2)) return false;
    if(t1.segments_.size() != t2.segments_.size()) return false;
    for(size_t i = 0; i < t1.segments_.size(); ++i) {
        if(!utils::isSameDouble(t1.segments_[i].start_, t2.segments_[i].start_)) return false;
        if(!utils::isSameDouble(t1.segments_[i].end_, t2.segments_[i].end_)) return false;
        if(!utils::isSameDouble(t1.segments_[i].endSurfaceID_, t2.segments_[i].endSurfaceID_)) return false;
    }
    return true;
}

std::string geom::Track::toInfoString() const
{
    if(!this->isValid()) return "{INVALID}";
    std::stringstream ss;
    ss << "{refPoint:" << refPoint_ << ", direction: " << direction_ << ", segments: {";
    for(const auto &p: segments_) {
        ss << " " << p.toString() << " ";
    }
    ss << "}";
    return ss.str();
}

std::vector<geom::Track::Segment> geom::Track::createSegment(double d1, double d2, int id)
{
    return std::vector<Segment>{Segment(d1, d2, id)};
}

std::ostream &geom::operator <<(std::ostream &os, const geom::Track &t) {return os << t.toInfoString();}



geom::Track geom::Track::OR(const geom::Track &t1, const geom::Track &t2, bool doCheckLine)
{
    if(doCheckLine) if(!isSameLine(t1, t2)) return Track();
    if(!t1.isValid()) {
        return t2;
    } else if (!t2.isValid()) {
        return t1;
    }

    std::vector<Segment> segs = t1.segments_;
    segs.insert(segs.end(), t2.segments_.begin(), t2.segments_.end());
    std::sort(segs.begin(), segs.end(), compareSegments);

    // t1,t2共にsegmentが空ならORしても当然空なので空trackであるt1を返す
    if(segs.empty()) return t1;

    std::vector<Segment> newSegs;
    newSegs.push_back(segs.front());

    for(const auto &seg: segs) {
        if(seg.start_ > newSegs.back().end_) {
            // 現在の線分が前の線分と重なっていない場合、新しい線分として追加
            newSegs.push_back(seg);
        } else {
            // 重なっている場合線分の最後尾を更新
            if(newSegs.back().end_ < seg.end_) {
               newSegs.back().end_ = seg.end_;
               newSegs.back().endSurfaceID_ = seg.endSurfaceID_;
            }
        }
    }

    return Track(t1.refPoint_, t1.direction_, newSegs);
}


geom::Track geom::Track::AND(const geom::Track &t1, const geom::Track &t2, bool doCheckLine)
{
    if(doCheckLine) if(!isSameLine(t1, t2)) return Track();
    if(!t1.isValid() || !t2.isValid())  return Track();

    // endSurfaceID_ は後端を決定する方の値を採用する。
    std::vector<Segment> newSegs;
    double end=0;
    int surfID = 0;
    for(const auto &seg1: t1.segments_) {
        for(const auto &seg2: t2.segments_) {
            if(seg1.end_ >= seg2.start_  && seg1.start_ <= seg2.end_) {
                if(seg1.end_ < seg2.end_) {
                    end = seg1.end_;
                    surfID = seg1.endSurfaceID_;
                } else {
                    end = seg2.end_;
                    surfID = seg2.endSurfaceID_;
                }
                newSegs.emplace_back(std::max(seg1.start_, seg2.start_), end, surfID);
            }
        }
    }
    return Track(t1.refPoint_, t1.direction_, newSegs);
}


geom::Track geom::Track::evaluateTrack(
        const lg::LogicalExpression<int> &poly,
        const geom::SurfaceMap &smap,
        const std::unordered_map<int, geom::Track> &tracks
        )
{
    if(poly.empty()) return Track();

//    mDebug() << "#Enter evaluateTrack, size of fac, facPoly ====" << poly.factors().size() << poly.factorPolys().size()
//             << poly.terms().size() << "Eq==="  << poly.toString(smap.nameIndexMap());
    Track track;
    // 複数因子からなる論理式の場合、これらの複数因子の面を集めてBBを計算する。
    if(!poly.factors().empty()) {
        // factors()内は全てAND連結なのでこれらの面を集る。
        auto init = tracks.find(smap.at(poly.factors().front())->getID());
        if(init == tracks.cend()) {
            std::stringstream ss;
            ss << "No track is given for surface = " << smap.at(poly.factors().front())->name();
            throw std::runtime_error(ss.str());
        }
        track = init->second;
        for(size_t i = 0; i < poly.factors().size(); ++i) {
            auto it = tracks.find(smap.at(poly.factors().at(i))->getID());
            if(it == tracks.cend()) {
                std::stringstream ss;
                ss << "No track is given for surface = " << smap.at(poly.factors().at(i))->name();
                throw std::runtime_error(ss.str());
            }
            track = Track::AND(track, it->second);
        }
//        mDebug() << "Return1 Track of eq=" << poly.toString(smap.nameIndexMap()) << "Track===" << track;
        return track;

    } else if(!poly.factorPolys().empty()) {
        track = evaluateTrack(poly.factorPolys().front(), smap, tracks);
        for(size_t i = 1; i < poly.factorPolys().size(); ++i) {
            track = Track::AND(track, evaluateTrack(poly.factorPolys().at(i), smap, tracks));
        }
//        mDebug() << "Return2 Track of eq=" << poly.toString(smap.nameIndexMap()) << "Track===" << track;
        return track;

    } else {
        track = evaluateTrack(poly.terms().at(0), smap, tracks);
        // 論理多項式の項が2個以上の場合 Trackの和を取る。
        for(size_t i = 1; i < poly.terms().size(); ++i) {
            track = Track::OR(track, evaluateTrack(poly.terms().at(i), smap, tracks));
        }
//        mDebug() << "Return3 Track of eq=" << poly.toString(smap.nameIndexMap()) << "Track===" << track;
        return track;
    }
}

geom::Track geom::Track::createInfinity(const math::Point &pt, const math::Vector<3> &dir, int id)
{
    return Track(pt, dir, segvec_type{Segment(-math::MAX_LENGTH, +math::MAX_LENGTH, id)});
}









