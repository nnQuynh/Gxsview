/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TRACK_HPP
#define TRACK_HPP

#include <ostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>


#include "core/math/nvector.hpp"
#include "core/formula/logical/lpolynomial.hpp"

namespace geom {

class SurfaceMap;




// Cell内での粒子軌道に対応したクラス
class Track
{

public:
    static constexpr int INVALID_ID = std::numeric_limits<int>::min();

    struct Segment {
        double start_;     // 線分始点、refPointに対するdirection_方向の相対位置
        double end_;       // 線分終点、refPointに対するdirection_方向の相対位置
        int endSurfaceID_;  // 線分の終点で交差する面のID
        Segment(double d1, double d2, int id=std::numeric_limits<int>::min()):start_(d1), end_(d2), endSurfaceID_(id){}
        Segment()
            : start_(std::numeric_limits<int>::max()),
              end_(std::numeric_limits<int>::min()),
              endSurfaceID_(INVALID_ID){}
        std::string toString() const;
        bool isValid() const {return start_ < end_;}


    };

    typedef std::vector<Segment> segvec_type;

    Track();
    Track(const math::Point &pt, const math::Vector<3> &dir, const std::vector<Segment> &segments);
    Track(const math::Point &pt, const math::Vector<3> &dir, const Segment &segment);

    bool isValid() const {return direction_.isValid();}
    const math::Point &refPoint() const {return refPoint_;}
    const math::Vector<3> direction() const {return direction_;}
    std::string toInfoString() const;
    const std::vector<Segment> &segments() const {return segments_;}


// static
    static std::vector<Segment> createSegment(double d1, double d2, int id=std::numeric_limits<int>::min());
    static bool isSameTrack(const Track &t1, const Track &t2, bool doCheckLine = false);
    static Track AND(const Track &t1, const Track &t2, bool doCheckLine = false);
    static Track OR(const Track &t1, const Track &t2, bool doCheckLine = false);
    static Track evaluateTrack(const lg::LogicalExpression<int> &poly,
                               const SurfaceMap &smap,
                               const std::unordered_map<int, Track> &tracks
                               );
    // 基準点pt, 方向dirの無限長trackを返す。
    static Track createInfinity(const math::Point &pt, const math::Vector<3> &dir, int id=Track::INVALID_ID);

private:
    math::Point refPoint_; // 基準点
    math::Vector<3> direction_; // 方向
    // 始点と終点のペア(複数).
    // 値は位置 = refPoint_ + t*direction_ のt. でt=0がrefPoint_に対応
    // 近い方からvectorの前に置く。
    std::vector<Segment> segments_;


};

Track evaluateTrack(const lg::LogicalExpression<int> &poly,
                    const SurfaceMap &smap,
                    const std::unordered_map<int, Track> &tracks);

std::ostream &operator << (std::ostream &os, const Track &t);
std::ostream &operator<<(std::ostream &os, const Track::Segment &seg);

}  // end namespace geom

#endif // TRACK_HPP
