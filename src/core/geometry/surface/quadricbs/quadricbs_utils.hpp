/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef QUADRICBS_UTILS_HPP
#define QUADRICBS_UTILS_HPP

#include <memory>
#include <string>
#include <vector>
namespace geom{
class Plane;
}


namespace bsutils {

std::vector<std::vector<std::shared_ptr<geom::Plane> > > EMPTY();
std::vector<std::vector<std::shared_ptr<geom::Plane> > > WHOLESPACE();
void WarnError (const std::string &name, int rk1, int rk2, int s1p);
void WarnEmpty(const std::string &name, int rk1, int rk2, int s1p);
void WarnNoPlane(const std::string &name, const std::string &surfaceName, int rk1, int rk2, int s1p);

}






#endif // QUADRICBS_UTILS_HPP
