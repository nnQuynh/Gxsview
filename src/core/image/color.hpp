/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef COLOR_HPP
#define COLOR_HPP

#include <array>
#include <string>
#include <sstream>

#ifdef ENABLE_GUI
    #include <QColor>
#endif

#include "component/picojson/picojson.h"


namespace img{


struct Color {
    struct jkey {
        static constexpr char COLOR[] = "color";
        static constexpr char R[] = "r";
        static constexpr char G[] = "g";
        static constexpr char B[] = "b";
        static constexpr char A[] = "a";
    };

    static std::array<double,3> hsvFToRgbF(double h, double s, double v);
    static std::array<double,3> rgbFTohsvF(double r, double g, double b);
	static Color fromPhitsString(std::string colorStr);
    static Color fromRgbFArray(const std::array<double, 3> &arr);

    static Color getDefaultColor(int i);  // 引数番号に応じて適当な色を返す
    static Color complement(const Color &c);  // 補色
    static Color complementWB(const Color &c);  // 引数が明るければ黒を、暗ければ白を返す

    static const Color &INVALID_COLOR();

    Color(){*this = INVALID_COLOR();}
    constexpr Color(int rv, int gv, int bv, int av = 255):r(rv), g(gv), b(bv), a(av) {}
    // 16進文字列#RRGGBBでの色設定
    explicit Color(const std::string &str);
	int r; // 0-255整数
	int g;
	int b;
    int a;

    // Methods
    double rf() const { return static_cast<double>(r)/255.0;}
    double gf() const { return static_cast<double>(g)/255.0;}
    double bf() const { return static_cast<double>(b)/255.0;}
    double af() const { return static_cast<double>(a)/255.0;}
    std::string toRgbString(bool enableAlpha=true) const;
    std::array<double, 4> rgbaFArray() const {return std::array<double, 4>{rf(), gf(), bf(), af()};}
    bool isValid() const;

    picojson::value jsonValue() const;
	static Color fromJsonObject(picojson::object obj);
#ifdef ENABLE_GUI
    QColor toQColor() const {return QColor(r, g, b, a);}
    static Color fromQColor(const QColor & qc){ return Color(qc.red(), qc.green(), qc.blue(), qc.alpha());}
#endif
};

bool operator == (const Color &c1, const Color &c2);
bool operator !=  (const Color &c1, const Color &c2);
std::ostream &operator << (std::ostream&os, const Color& color);



}  // end namespace img
#endif // COLOR_HPP
