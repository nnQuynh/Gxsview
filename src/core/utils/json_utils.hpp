/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef JSON_UTILS_H
#define JSON_UTILS_H

#include "component/picojson/picojson.h"

#ifdef ENABLE_GUI
#include <string>
#include <QFont>
#include "core/utils/message.hpp"
#include "component/picojson/picojson.h"
#endif


namespace utils {

#ifdef ENABLE_GUI
// json QFont関数
picojson::value jsonValue(const QFont &font);
QFont fromJsonObject(picojson::object obj);

// json objectから値が有る場合は復元関数（引数はjson value）を実行し、なければ警告を返す。
// 復元関数funcは引数にpicojson::valueを取る。
template<class T>
void restoreFromObj(const picojson::object &obj, const char *key, T func)
{
    auto it = obj.find(key);
    if(it != obj.cend()) {
        func(it->second);
    } else {
        mWarning() << "\"" << std::string(key) << "\" "  << "not found in the state file.";
    }
}

#endif

} // end namespace pj

#endif // JSON_UTILS_H
