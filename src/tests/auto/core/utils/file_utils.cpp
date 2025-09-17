/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "file_utils.hpp"

using namespace std::literals;

#include "core/utils/message.hpp"

std::vector<std::string> utils::seekAndGetData(const std::pair<std::string, std::regex> &regpair, std::ifstream &ifs, bool removeCR)
{
    std::string buff;
    std::smatch sm;
    do {
        if(!std::getline(ifs, buff) || ifs.eof()) {
            throw std::runtime_error("Unexpected EOF. while searching \""s + regpair.first + "\"");
        }
        if(removeCR) utils::sanitizeCR(&buff);
//        mDebug() << "bufff=========" << buff;
    } while(!std::regex_search(buff, sm, regpair.second));
    std::vector<std::string> retvec;
    retvec.reserve(sm.size());
    for(size_t i = 0; i < sm.size(); ++i) retvec.emplace_back(sm.str(i));
    return retvec;
}

std::string utils::seekAndGetDataArg(const std::pair<std::string, std::regex> &regpair, std::ifstream &ifs, bool removeCR)
{
    return seekAndGetData(regpair, ifs, removeCR).at(1);
}
