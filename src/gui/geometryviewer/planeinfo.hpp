/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef PLANEINFO_HPP
#define PLANEINFO_HPP

#include <sstream>
#include <string>

#include "component/picojson/picojson.h"
#include "core/math/nvector.hpp"


struct PlaneInfo{
    struct jkey {
        static constexpr char PLANEINFO[] = "planeinfo";
        static constexpr char VISIBLE[] = "visible";
        static constexpr char POS[] = "pos";
        static constexpr char CUTTING[] = "cutting";
        static constexpr char NORMAL[] = "normal";
    };

    PlaneInfo():visible(false), cutting(1){;}
    PlaneInfo(bool v, math::Vector<3> n, double p, int c):visible(v), normal(n), pos(p), cutting(c){;}
    bool visible;
    math::Vector<3> normal;
    double pos;
    int cutting; // 0:カットしない、 >0：+側を除去、<0:-側を除去

    // methods
    std::string toString() const {
        std::stringstream ss;
        ss << "visible=" << visible << ", pos=" << pos << ", normal=" << normal << ", cutting=" << cutting;
        return ss.str();
    }
    void clear() {*this = PlaneInfo();}

    // JSON
    picojson::value jsonValue() const;
    static PlaneInfo fromJsonObject(const picojson::object &obj);
};

bool operator == (const PlaneInfo &pi1, const PlaneInfo &pi2);
bool operator != (const PlaneInfo &pi1, const PlaneInfo &pi2);

#endif // PLANEINFO_HPP
