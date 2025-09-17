/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef ABSTRACTMESHFIELDVALUE_HPP
#define ABSTRACTMESHFIELDVALUE_HPP

#include <string>

namespace fd {
// Abstract class for tallied values
class AbstractMeshFieldValues
{
public:
    static double MIN_VALUE;
    AbstractMeshFieldValues();
    virtual double getValue(double x, double y, double z, bool enableInterpolation, bool isLog) const = 0;
    virtual double getMin() const = 0;
    virtual double getMax() const = 0;
    virtual void clear() = 0;
    virtual std::string info() const = 0;
    virtual bool valid() const = 0;
};

}  // end namespace fd
#endif // ABSTRACTMESHFIELDVALUE_HPP
