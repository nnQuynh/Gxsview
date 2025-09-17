/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MESHTALLYDATA_HPP
#define MESHTALLYDATA_HPP

#include <memory>
#include <map>
#include "core/filesystem_mod.hpp"
#include "meshtallyheader.hpp"
#include "core/utils/string_utils.hpp"

namespace fd {

class AbstractMeshFieldValues;

class MeshTallyData
{
public:
    typedef  std::map<std::string, std::shared_ptr<const MeshTallyData>, utils::StringNumericLess> MeshTallyMapType;
    MeshTallyData();
    MeshTallyData(
        const std::shared_ptr<const MeshTallyHeader> &header,
        const std::vector<std::shared_ptr<const AbstractMeshFieldValues>> &fieldValues
        );
    const std::shared_ptr<const MeshTallyHeader> &header() const {return header_;}
    const std::vector<std::shared_ptr<const AbstractMeshFieldValues>>  &fieldValues() const {return fieldValues_;}
    // Create map from file. key: tally name, value:shared_ptr<MeshTallyData>
    static MeshTallyMapType readFromFile(const std::shared_ptr<const std::filesystem::path> &filepath);



private:
    /*
     * Header keeps
     * ・Tally File name
     * ・Tally type (MCNP_XYZ or MCNP_RZT)
     * ・Tally name
     * ・grid data (3 space grids and 1 energy grid)
     */
    std::shared_ptr<const MeshTallyHeader> header_;

    // tallied values for each energy group.
    std::vector<std::shared_ptr<const AbstractMeshFieldValues>> fieldValues_;
};


}  // end namespace fd
#endif // MESHTALLYDATA_HPP
