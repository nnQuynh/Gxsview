/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef FIELDCOLORDATA_HPP
#define FIELDCOLORDATA_HPP

#include <memory>
#include <string>
#include <utility>
#include <numeric>
#include <limits>

namespace fd{

class AbstractMeshFieldValues;

struct FieldColorData{
public:
    static constexpr char FIELD_NAME[] = "fieldScalarData";
    FieldColorData(const std::shared_ptr<const fd::AbstractMeshFieldValues> &meshData,
                   bool isLog, bool ip, bool useMin);
	std::string toString() const;

    std::shared_ptr<const fd::AbstractMeshFieldValues> meshData_;
    bool isLog_;
	bool interpolation_;
    bool useMinvalue_;

    static constexpr double SMALL_FIELD_DATA = std::numeric_limits<double>::min()*10;

};

}
#endif // FIELDCOLORDATA_HPP
