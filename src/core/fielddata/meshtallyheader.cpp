/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "meshtallyheader.hpp"

#include <fstream>
#include <regex>
#include <sstream>
#include "core/utils/file_utils.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/message.hpp"
#include "core/io/input/dataline.hpp"
#include "core/io/input/mcnp/mcnpmeshtallyfile.hpp"
#include "core/io/input/phits/phitsmeshtallyfile.hpp"
#include "core/io/input/meshdata.hpp"
#include "core/io/input/common/commoncards.hpp"

using namespace std::literals;

namespace {

constexpr char NEWPAGE_HEADER[] = "#newpage:";
constexpr int MAX_PHITS_HEADERINPUT = 10000;


std::vector<double> toDoubleVector(const std::string &str)
{
    return utils::stringVectorTo<double>(utils::splitString(" ", str, true));
}

fd::MeshTallyHeader ReadPhitsMeshtallyHeader(const std::shared_ptr<const std::filesystem::path> &filepath, std::ifstream &ifs)
{
    fd::MeshTallyHeader header;
    std::string buff;

    // ### tally name
    try{
        header.name = utils::seekAndGetDataArg(inp::phits::tallyNameReg(), ifs);
    } catch (std::exception &e) {
		(void) e;
        return fd::MeshTallyHeader();
    }
    if(header.name.empty()) throw std::runtime_error("Phits mesh tally name is empty.");
//    mDebug() << "header name===" << header.name;

    // ### mesh type
    header.type = fd::stringToMeshtype(utils::seekAndGetDataArg(inp::phits::tallyMeshTypeReg(), ifs));
    if(header.type != fd::MESHTYPE::PHITS_XYZ) {
        throw std::runtime_error("Only xyz mesh is implemented. current = "s + fd::MeshtypeToString(header.type));
    }

    // ### construct grids
    // In the phits output file, xyz-mesh descriptions appear in the order x, y, z.
    // create meshdata from list<Dataline>
    std::list<inp::DataLine> headerInputList;
    size_t count = 0;
    while(std::getline(ifs, buff)) {
        ++count;
        if(buff.front() != '#') {
            inp::comm::removePhitsPostCommentSharp(&buff);
            headerInputList.emplace_back(filepath, count, buff, false);
        }
        if(ifs.eof()) throw std::runtime_error("Unexpected EOF while reading PHITS meshtally header.");
        if(count > MAX_PHITS_HEADERINPUT) throw std::runtime_error("No \"newpage\" entry found in the tally file.");
        if(buff.substr(0, sizeof(NEWPAGE_HEADER)) == NEWPAGE_HEADER) break;
    }
    auto xmesh = inp::MeshData::fromPhitsInput(headerInputList, inp::MeshData::KIND::X);
    auto ymesh = inp::MeshData::fromPhitsInput(headerInputList, inp::MeshData::KIND::Y);
    auto zmesh = inp::MeshData::fromPhitsInput(headerInputList, inp::MeshData::KIND::Z);
    auto emesh = inp::MeshData::fromPhitsInput(headerInputList, inp::MeshData::KIND::E);

    header.grids[0] = xmesh.bounds();
    header.grids[1] = ymesh.bounds();
    header.grids[2] = zmesh.bounds();
    header.grids[3] = emesh.bounds();

    return header;
}


fd::MeshTallyHeader ReadMcnpMeshtallyHeader(std::ifstream &ifs)
{
    fd::MeshTallyHeader header;
    std::string buff;
    std::smatch sm;
    // tally name
    try{
        header.name = utils::seekAndGetData(inp::mcnp::tallyNameReg(), ifs).at(1);
    } catch (std::exception &e) {
		(void) e;
        return fd::MeshTallyHeader();
    }


    if(header.name.empty()) throw std::runtime_error("MCNP mesh tally name is empty.");

    // advancing to bin boundary title.
    utils::seekAndGetData(inp::mcnp::binBoundsReg(), ifs);

    // In mcnp mesh tally file, mesh type is turned out in the next line to "Tally bin boundaries:".
    if(!std::getline(ifs, buff)) throw std::runtime_error("grid title entries not found");
    auto meshtype = std::regex_search(buff, sm, inp::mcnp::xgridReg().second) ? fd::MESHTYPE::MCNP_XYZ : fd::MESHTYPE::MCNP_RZT;
    header.type = meshtype;

    if(header.type == fd::MESHTYPE::MCNP_XYZ) {
        std::string xgridDataLine = sm.str(1);
        utils::sanitizeCR(&xgridDataLine);
        header.grids[0] = toDoubleVector(xgridDataLine);
        header.grids[1] = toDoubleVector(utils::seekAndGetData(inp::mcnp::ygridReg(), ifs, true).at(1));
        header.grids[2] = toDoubleVector(utils::seekAndGetData(inp::mcnp::zgridReg(), ifs, true).at(1));
        header.grids[3] = toDoubleVector(utils::seekAndGetData(inp::mcnp::egridReg(), ifs, true).at(1));
        if(header.grids[3].size() < 2) throw std::runtime_error("Number of epoints in meshtally should be >= 2.");
    } else if(meshtype == fd::MESHTYPE::MCNP_RZT) {
        // In RZT mesh, first line contains origin and axis.
        throw std::runtime_error("RZT mesh is not implemented yet.");
    } else{
        throw std::runtime_error("unknowm mesh type.");
    }
    return header;
}

}  // end anonymous namespace



bool fd::MeshTallyHeader::valid() const
{
    return !(grids[0].empty() || grids[1].empty() || grids[2].empty() || grids[3].empty() || name.empty());
}

std::string fd::MeshTallyHeader::info() const
{
    using Vec = std::vector<std::string>;
    if(!valid()) return "";
    Vec titles;
    if(type == MESHTYPE::MCNP_XYZ || type == MESHTYPE::PHITS_XYZ) {
        titles = Vec{"x", "y", "z"};
    } else if (type == MESHTYPE::MCNP_RZT || type == MESHTYPE::PHITS_RZT) {
        titles = Vec{"r", "z", "th"};
    }
    std::stringstream ss;
    for(size_t i = 0; i < 3; ++i) {
        ss << titles[i] << " = " << grids[i].front() << "/" << grids[i].back() << ", n = " << grids[i].size();
        if(i != 2) ss << std::endl;
    }
    return ss.str();
}

std::string fd::MeshTallyHeader::energyRangeStr(size_t index) const
{
    if(index >= grids[3].size()-1) throw std::runtime_error("out of energy index");
    double low = grids[3].at(index), up = grids[3].at(index+1);
    std::stringstream ss;
    ss << low << " -- " << up;
    return ss.str();
}

std::string fd::MeshTallyHeader::toString() const
{
    std::stringstream ss;
    ss << "name ==" << name << std::endl;
    ss << "xgrid ==" << grids[0] << std::endl;
    ss << "ygrid ==" << grids[1] << std::endl;
    ss << "zgrid ==" << grids[2] << std::endl;
    ss << "egrid ==" << grids[3] << std::endl;
    return ss.str();

}




fd::MeshTallyHeader fd::MeshTallyHeader::readFromFile(const std::shared_ptr<const std::filesystem::path> &filepath, std::ifstream &ifs, CODETYPE ctype)
{
    if(ctype == CODETYPE::PHITS) {
        auto header = ReadPhitsMeshtallyHeader(filepath, ifs);
        return header;
    } else {
        return  ReadMcnpMeshtallyHeader(ifs);
    }
}

fd::CODETYPE fd::MeshTallyHeader::detectCodeType(std::ifstream &ifs)
{
    std::string title;
    if(!std::getline(ifs, title)) throw std::invalid_argument("Empty file.");
    static const std::regex mcnpReg(R"(^ *mcnp)", std::regex_constants::icase);
    return std::regex_search(title, mcnpReg) ? fd::CODETYPE::MCNP : fd::CODETYPE::PHITS;
}



fd::MESHTYPE fd::stringToMeshtype(const std::string &str)
{
    static const std::unordered_map<std::string, MESHTYPE> meshtypeMap {
        {"xyz", MESHTYPE::PHITS_XYZ},
        {"r-z", MESHTYPE::PHITS_RZT},
    };

    auto it = meshtypeMap.find(str);
    return it == meshtypeMap.end() ? MESHTYPE::UNKNOWN : it->second;
}

std::string fd::MeshtypeToString(fd::MESHTYPE mtype)
{
    static const std::unordered_map<MESHTYPE, std::string> strMap {
        {MESHTYPE::PHITS_XYZ, "phits-xyz"},
        {MESHTYPE::PHITS_RZT, "phits-rzt"},
        {MESHTYPE::MCNP_XYZ, "mcnp-xyz"},
        {MESHTYPE::MCNP_RZT, "mcnp-rzt"},
    };
    auto it = strMap.find(mtype);
    return it == strMap.end() ? "unknown" : it->second;
}
