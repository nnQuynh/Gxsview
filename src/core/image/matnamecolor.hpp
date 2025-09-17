/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MATNAMECOLOR_HPP
#define MATNAMECOLOR_HPP

#include <ostream>
#include <limits>
#include <list>
#include <memory>
#include <string>
#include <map>
#include <vector>


#include "color.hpp"
#include "component/picojson/picojson.h"

namespace inp{
class DataLine;
}

namespace img {



// 材料名、別名、表示文字サイズ、色、その他データをまとめたクラス
class MaterialColorData
{
    friend bool operator == (const MaterialColorData &mcd1, const MaterialColorData &mcd2);
    friend bool operator != (const MaterialColorData &mcd1, const MaterialColorData &mcd2);
public:
    // static
    struct jkey {
        static constexpr char MATERIALCOLORDATA[] = "MaterialColorData";
        static constexpr char MATERIALNAME[] = "materialName";
        static constexpr char ALIASNAME[] = "aliasName";
        static constexpr char PRINTSIZE[] = "printSize";
    };
    static bool isAppReservedColor(const MaterialColorData& matColData);
    static MaterialColorData fromJsonString(const std::string &jsonStr);
    static MaterialColorData fromJsonObject(picojson::object obj);

    // コンストラクタ
    MaterialColorData(const std::string &mname, const std::string &pname,
                 double sz, const std::shared_ptr<const img::Color> &col)
        : matName_(mname), aliasName_(pname), printSize_(sz), color_(col),
          densRange_(std::make_pair(std::numeric_limits<double>::max(), 0))
    {}
    // getter
	const std::string &matName() const {return matName_;}
    const std::string &aliasName() const {return aliasName_;}
	double printSize() const {return printSize_;}
	const std::shared_ptr<const img::Color> &color() const {return color_;}
    const std::pair<double, double> densRange() const {return densRange_;}

    // setter
    void setDensiryRange(double min, double max);

    // conversion
    std::string toString() const;
    picojson::object jsonObject()const;
	picojson::value jsonValue()const;


private:
    std::string matName_;                      // 計算内部で使用する材料名
    std::string aliasName_;                    // 表示用の別名
    double printSize_;                         // 表示サイズ
    std::shared_ptr<const img::Color> color_;  // 色

    // Added to change the color depending on density. unit:g  first:minimum density, second: maximum density
    std::pair<double, double> densRange_;  // this property is not included in the json;

};

bool operator == (const MaterialColorData &mcd1, const MaterialColorData &mcd2);
bool operator != (const MaterialColorData &mcd1, const MaterialColorData &mcd2);
std::ostream &operator <<(std::ostream &os, const MaterialColorData &mcd);

}// end namespace img
#endif // MATNAMECOLOR_HPP
