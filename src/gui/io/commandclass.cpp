/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "commandclass.hpp"


CommandClass::CommandClass(const QString &com, const QString &effect, const QString &argTypeStr, func_type fun)
    :command_(com), function_(fun), effect_(effect), argStr_(argTypeStr)
{}

QString CommandClass::help() const
{
    return QString("\"") + command_ + QString("\"")
            + QString("  ") + effect_
            + QString("  Argument:") + argStr_;
}
