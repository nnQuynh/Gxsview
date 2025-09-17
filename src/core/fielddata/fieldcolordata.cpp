/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "fieldcolordata.hpp"

#include <sstream>

#include "abstractmeshfieldvalues.hpp"

fd::FieldColorData::FieldColorData(const std::shared_ptr<const AbstractMeshFieldValues> &meshData,
                                    bool isLog, bool ip, bool useMin)
    : meshData_(meshData), isLog_(isLog), interpolation_(ip), useMinvalue_(useMin)
//    : meshData_(meshData), range_(range), isLog_(isLog), interpolation_(ip)
{}


std::string fd::FieldColorData::toString() const
{
	std::stringstream ss;
	ss << "FieldColorData: mesh =\n" << meshData_->info();
	return ss.str();
}
