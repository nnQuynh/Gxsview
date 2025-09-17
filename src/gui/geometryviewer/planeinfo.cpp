/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "planeinfo.hpp"



namespace {
template <unsigned int N>
picojson::value VectorToJsonValue(const math::Vector<N> vec)
{
    picojson::object obj;
    for(size_t i = 0; i < N; ++i) obj.insert(std::make_pair(std::to_string(i), vec.at(i)));
    return picojson::value(obj);
}

template <unsigned int N>
math::Vector<N> JsonObjToVector(const picojson::object &obj)
{
    math::Vector<N> vec;
    for(size_t i = 0; i < N; ++i) {
        double v = obj.at(std::to_string(i)).get<double>();
        vec[i] = v;
    }
    return vec;
}

} // end anonymous namespace


bool operator == (const PlaneInfo &pi1, const PlaneInfo &pi2)
{
    if(pi1.visible != pi2.visible) return false;
    if(!math::isSamePoint(pi1.normal, pi2.normal)) return false;
    if(std::abs(pi1.pos - pi2.pos) > 0.0001) return false;
    if(pi1.cutting*pi2.cutting < 0) return false;
    if(pi1.cutting*pi2.cutting == 0 && (pi1.cutting != 0 || pi2.cutting != 0)) return false;
    return true;
}

bool operator !=(const PlaneInfo &pi1, const PlaneInfo &pi2)
{
    return !(pi1 == pi2);
}


picojson::value PlaneInfo::jsonValue() const
{
    picojson::object obj;
    obj.insert(std::make_pair(jkey::VISIBLE, visible));
    obj.insert(std::make_pair(jkey::POS, pos));
    obj.insert(std::make_pair(jkey::CUTTING, static_cast<double>(cutting)));
    obj.insert(std::make_pair(jkey::NORMAL, VectorToJsonValue(normal)));
    return picojson::value(obj);
}

PlaneInfo PlaneInfo::fromJsonObject(const picojson::object &obj)
{
    return PlaneInfo(
        obj.at(jkey::VISIBLE).get<bool>(),
        JsonObjToVector<3>(obj.at(jkey::NORMAL).get<picojson::object>()),
        obj.at(jkey::POS).get<double>(),
        static_cast<int>(obj.at(jkey::CUTTING).get<double>())
        );
}

