/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "meshtallydata.hpp"

#include <fstream>
#include <stdexcept>
#include <string>


#include "core/utils/file_utils.hpp"
#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "core/io/input/mcnp/mcnpmeshtallyfile.hpp"
#include "core/io/input/phits/phitsmeshtallyfile.hpp"
#include "xyzmeshtallydata.hpp"

using namespace std::literals;

fd::MeshTallyData::MeshTallyData()
{
}



fd::MeshTallyData::MeshTallyData(const std::shared_ptr<const MeshTallyHeader> &header,
    const std::vector<std::shared_ptr<const fd::AbstractMeshFieldValues> > &fieldValues)
    : header_(header), fieldValues_(fieldValues)
{
}

fd::MeshTallyData::MeshTallyMapType fd::MeshTallyData::readFromFile(const std::shared_ptr<const std::filesystem::path> &filepath)
{
    std::ifstream ifs(utils::utf8ToSystemEncoding(filepath->string()).c_str());
    if(ifs.fail()) throw std::runtime_error("File not found. file = "s + filepath->string());


    auto codeType = fd::MeshTallyHeader::detectCodeType(ifs);
    MeshTallyMapType tallyDataMap;
    std::string buff;
    while(true) {
        auto header = std::make_shared<fd::MeshTallyHeader>(fd::MeshTallyHeader::readFromFile(filepath, ifs, codeType));
        if(!header->valid()) break;
//        mDebug() << "header===" << header->toString();

        if(header->type == MESHTYPE::PHITS_XYZ || header->type == MESHTYPE::PHITS_RZT) {
            // Axis parameter should be required to read PHITS output !!!!
            ifs.seekg(0, std::ios_base::beg);
            auto axisStr = utils::seekAndGetDataArg(inp::phits::tallyAxisReg(), ifs, false);
            inp::phits::AXISTYPE axis = inp::phits::strToAxis(axisStr);
            // In PHITS, the tallied values are arranged in slice order and the energy groups are **MIXED**.
            std::vector<std::shared_ptr<const fd::AbstractMeshFieldValues>>
                meshFieldValues = fd::XyzMeshTallyData::createDatasetFromPhitsFile(header, ifs, axis);
            tallyDataMap.emplace(header->name, std::make_shared<fd::MeshTallyData>(header, meshFieldValues));

        } else if (header->type == MESHTYPE::MCNP_XYZ || header->type == MESHTYPE::MCNP_RZT) {
            buff = utils::seekAndGetData(inp::mcnp::headerReg(), ifs, false).front();
            // There are two cases. One with a energy column, another without it.
            // It is confusing that there may exist "energy" column even if the number of energy goup is only one.
            bool withEnergyColumn = std::regex_search(buff, inp::mcnp::headerEReg().second);
            std::vector<std::shared_ptr<const fd::AbstractMeshFieldValues>> meshFieldValues;
            for(size_t i = 1; i < header->energyGrid().size(); ++i) {
                if(header->type == MESHTYPE::MCNP_XYZ) {
                    meshFieldValues.emplace_back(fd::XyzMeshTallyData::createFromMcnpFile(header, ifs, withEnergyColumn));
                } else {
                    throw std::invalid_argument("only mcnp xyz mesh is implemented.");
                }
            }
            tallyDataMap.emplace(header->name, std::make_shared<fd::MeshTallyData>(header, meshFieldValues));
        } else {
            throw std::runtime_error("Unkown mesh tally file.");
        }
    }



    return tallyDataMap;
}
