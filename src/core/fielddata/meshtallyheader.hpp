/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MESHTALLYHEADER_HPP
#define MESHTALLYHEADER_HPP

#include <array>
#include <memory>
#include <regex>
#include <string>
#include <utility>
#include <vector>
#include "core/filesystem_mod.hpp"

namespace fd {

enum class CODETYPE {PHITS, MCNP};
enum class MESHTYPE {UNKNOWN, MCNP_XYZ, MCNP_RZT, PHITS_XYZ, PHITS_RZT};

MESHTYPE stringToMeshtype(const std::string &str);
std::string MeshtypeToString(MESHTYPE mtype);

// Meshtally header data (metadaga) class
struct MeshTallyHeader {
    MESHTYPE type;
    std::string name;
    //grids[0]:xgrid, [1]:y, [2]:z, [3]:energy for xyz mesh
    //grids[0]:r,     [1]:z, [2]:t, [3]:energy for rtz mesh
    std::array<std::vector<double>, 4> grids;

public:
    bool empty() const {return name.empty();}
    bool valid() const;
    std::string info() const;
    std::string energyRangeStr(size_t index) const;
    const std::vector<double> &energyGrid() const {return grids[3];}
    std::string toString() const ;
    size_t numbeOfSpacialElements() const {return grids[0].size()*grids[1].size()*grids[2].size();}


// static
    // Read a header from input filestream and advance it to the end of the header.
    static MeshTallyHeader readFromFile(const std::shared_ptr<const std::filesystem::path> &filepath, std::ifstream &ifs, CODETYPE ctype);
    static CODETYPE detectCodeType(std::ifstream &ifs);
};


}  // end namespace fd


#endif // MESHTALLYHEADER_HPP
