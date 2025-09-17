/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "mcnpcards.hpp"


#include <regex>
#include <vector>
#include "core/utils/string_utils.hpp"
#include "core/utils/message.hpp"
bool inp::mcnp::isValidMcnpCard(const std::string &org_str)
{
    if(org_str.empty()) return false;
    // if started with more than 5 spaces, false
    if(std::regex_search(org_str, std::regex("^ {5,}"))) return false;

    // comment card is a kind of valid card
    if(std::regex_search(org_str, std::regex("^ {0,4}[cC]"))) return true;



    std::string str = utils::trimmed(org_str);
    auto non_space_pos = str.find_first_of(" ");
    std::string firstEntry = str.substr(0, non_space_pos);


    // if started with a number, it is clearly not a card name.
    if(firstEntry.substr(0,1).find_first_not_of("-+0123456789.") == std::string::npos) return false;

    static const std::vector<std::regex> cardPatterns{
                std::regex("area", std::regex::icase),
                std::regex("awtab", std::regex::icase),
                std::regex("bbrem", std::regex::icase),
                std::regex("c[0-9]+", std::regex::icase),
                std::regex("cf[0-9]+", std::regex::icase),
                std::regex("cm[0-9]+", std::regex::icase),
                std::regex("continue", std::regex::icase),
                std::regex("ctme", std::regex::icase),
                std::regex("cut *:", std::regex::icase),
                std::regex("dbcn", std::regex::icase),
                std::regex("dd[0-9]+", std::regex::icase),
                std::regex("de[0-9]+", std::regex::icase),
                std::regex("df[0-9]+", std::regex::icase),
                std::regex("drxs", std::regex::icase),
                std::regex("dx[0-9]+", std::regex::icase),
                std::regex("dxc[0-9]+ *:", std::regex::icase),
                std::regex("dxt *:", std::regex::icase),
                std::regex("e[0-9]+", std::regex::icase),
                std::regex("elpt *:", std::regex::icase),
                std::regex("em[0-9]+", std::regex::icase),
                std::regex("esplt *:", std::regex::icase),
                std::regex("ext *:", std::regex::icase),
                std::regex("f[0-9]+ *:", std::regex::icase),
                std::regex("f[0-9]+[xyz] *:", std::regex::icase),
                std::regex("fc[0-9]+", std::regex::icase),
                std::regex("fcl *:", std::regex::icase),
                std::regex("fic[0-9]+ *:", std::regex::icase),
                std::regex("files", std::regex::icase),
                std::regex("fill", std::regex::icase),
                std::regex("fip[0-9]+ *:", std::regex::icase),
                std::regex("fir[0-9]+ *:", std::regex::icase),
                std::regex("fm[0-9]+", std::regex::icase),
                std::regex("fmesh[0-9]+ *:", std::regex::icase),
                std::regex("fq[0-9]+", std::regex::icase),
                std::regex("fs[0-9]+", std::regex::icase),
                std::regex("ft[0-9]+", std::regex::icase),
                std::regex("fu[0-9]+", std::regex::icase),
                std::regex("hsrc", std::regex::icase),
                std::regex("idum", std::regex::icase),
                std::regex("imp *:", std::regex::icase),
                std::regex("kcode", std::regex::icase),
                std::regex("ksrc", std::regex::icase),
                std::regex("lat", std::regex::icase),
                std::regex("lost", std::regex::icase),
                std::regex("m[0-9]+", std::regex::icase),
                std::regex("mesh", std::regex::icase),
                std::regex("message", std::regex::icase),
                std::regex("mgopt", std::regex::icase),
                std::regex("mode", std::regex::icase),
                std::regex("mplot", std::regex::icase),
                std::regex("mpn[0-9]+", std::regex::icase),
                std::regex("mt[0-9]+", std::regex::icase),
                std::regex("nonu", std::regex::icase),
                std::regex("notran", std::regex::icase),
                std::regex("nps", std::regex::icase),
                std::regex("pd[0-9]+", std::regex::icase),
                std::regex("pert[0-9]+ *:", std::regex::icase),
                std::regex("phys *:", std::regex::icase),
                std::regex("pikmt", std::regex::icase),
                std::regex("prdmp", std::regex::icase),
                std::regex("print", std::regex::icase),
                std::regex("ptrac", std::regex::icase),
                std::regex("pwt", std::regex::icase),
                std::regex("rand", std::regex::icase),
                std::regex("rdum", std::regex::icase),
                std::regex("sb[0-9]+", std::regex::icase),
                std::regex("sc[0-9]+", std::regex::icase),
                std::regex("sd[0-9]+", std::regex::icase),
                std::regex("sdef", std::regex::icase),
                std::regex("sf[0-9]+", std::regex::icase),
                std::regex("si[0-9]+", std::regex::icase),
                std::regex("spdtl", std::regex::icase),
                std::regex("sp[0-9]+", std::regex::icase),
                std::regex("ssr", std::regex::icase),
                std::regex("ssw", std::regex::icase),
                std::regex("t[0-9]+", std::regex::icase),
                std::regex("talnp", std::regex::icase),
                std::regex("thtme", std::regex::icase),
                std::regex("tm[0-9]+", std::regex::icase),
                std::regex("tmp[0-9]+", std::regex::icase),
                std::regex("totnu", std::regex::icase),
                std::regex("tr[0-9]+", std::regex::icase),
                std::regex("trcl", std::regex::icase),
                std::regex("tsplt *:", std::regex::icase),
                std::regex("u", std::regex::icase),
                std::regex("uran", std::regex::icase),
                std::regex("vect", std::regex::icase),
                std::regex("void", std::regex::icase),
                std::regex("vol", std::regex::icase),
                std::regex("wwe *:", std::regex::icase),
                std::regex("wwg *:", std::regex::icase),
                std::regex("wwge *:", std::regex::icase),
                std::regex("wwn[0-9]+ *:", std::regex::icase),
                std::regex("wwp *:", std::regex::icase),
                std::regex("xs[0-9]+", std::regex::icase),
                std::regex("za", std::regex::icase),
                std::regex("zb", std::regex::icase),
                std::regex("zc", std::regex::icase),
   };

    for(const auto& pattern: cardPatterns) {
        if(std::regex_search(str, pattern)) return true;
    }

    return false;
}
