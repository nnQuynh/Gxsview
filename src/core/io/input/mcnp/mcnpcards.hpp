/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MCNPCARDS_HPP
#define MCNPCARDS_HPP

#include <string>

namespace inp {
namespace mcnp{


// return true if str starts with valid card.
bool isValidMcnpCard(const std::string &org_str);

}  // end namespace mcnp
}  // end namespace inp
#endif // MCNPCARDS_HPP
