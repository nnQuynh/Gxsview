/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "quadricbs_utils.hpp"

#include "core/utils/message.hpp"
#include "core/geometry/surface/plane.hpp"

std::vector<std::vector<std::shared_ptr<geom::Plane>> > bsutils::WHOLESPACE()
{
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using Vec3 = math::Vector<3>;
    static const std::vector<std::vector<PlanePtr>> wholespace {
        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{1, 0, 0}, 0, false)},
        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{-1, 0, 0}, 0, false)},
        };
    return wholespace;
}

std::vector<std::vector<std::shared_ptr<geom::Plane> > > bsutils::EMPTY()
{
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using Vec3 = math::Vector<3>;
    static const std::vector<std::vector<PlanePtr>> wholespace {
        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{1, 0, 0}, 1, false)},
        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{-1, 0, 0},1, false)},
        };
    return wholespace;
}

void bsutils::WarnError(const std::string &name, int rk1, int rk2, int s1p)
{
    mWarning() << "Calculation of bounding surface for" << name << "failed by unknown reasons. "
               << "(rank1, rank2, sig11) = (" << rk1 << rk2 << s1p << ")"
               << "No bounding surface is returned.";
}

void bsutils::WarnEmpty(const std::string &name, int rk1, int rk2, int s1p)
{
    mWarning() << "Surface =" << name << " is empty set."
               << "(rank1, rank2, sig11) = (" << rk1 << rk2 << s1p << ")"
               << "No bounding surface is returned.";
}

void bsutils::WarnNoPlane(const std::string &name, const std::string &surfaceName, int rk1, int rk2, int s1p)
{
    mWarning() << "Surface =" << name << " is" << surfaceName
               << ", and no bounding plane can be defined."
               << "(rank1, rank2, sig11, sig21) = (" << rk1 << rk2 << s1p << ")"
               << "No bounding surface is returned.";
}


