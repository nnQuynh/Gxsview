/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "mcnpmeshtallyfile.hpp"



const std::pair<std::string, std::regex> &inp::mcnp::tallyNameReg()
{
    constexpr char regchars[] = R"(Mesh *Tally *Number *([-+.0-9a-zA-Z]+))";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::binBoundsReg()
{
    constexpr char regchars[] = R"(Tally bin boundaries: *$)";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::xgridReg()
{
    constexpr char regchars[] = R"(X *direction: *([-+.0-9e ]+))";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::ygridReg()
{
    constexpr char regchars[] = R"(Y *direction: *([-+.0-9e ]+))";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::zgridReg()
{
    constexpr char regchars[] = R"(Z *direction: *([-+.0-9e ]+))";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::egridReg()
{
    constexpr char regchars[] = R"(Energy bin boundaries: *([-+.0-9e ]+))";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::headerNoEReg()
{
    constexpr char regchars[] = R"(^ *X +Y +Z +Result +Rel *Error)";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::headerEReg()
{
    constexpr char regchars[] = R"(^ *energy *X +Y +Z +Result +Rel *Error)";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
const std::pair<std::string, std::regex> &inp::mcnp::headerReg()
{
    constexpr char regchars[] = R"(^ *[a-z]* *X +Y +Z +Result +Rel *Error)";
    static const std::pair<std::string, std::regex> regpair{regchars, std::regex(regchars, std::regex_constants::icase)};
    return regpair;
}
