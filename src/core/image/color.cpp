/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "color.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <unordered_map>

#include "core/utils/string_utils.hpp"
#include "core/utils/message.hpp"



const std::unordered_map<std::string, std::array<double, 3>> &getNameHSBMap()
{
	// phitsの定義ではhueは逆になっているので
    // 1から引いてかつ(hue)は1.2で割るとだいたい同じ色になる
    static std::unordered_map<std::string, std::array<double, 3>> hsbMap {
        {"white",     {0, 0, 1.0}},
        {"lightgray", {0, 0, 0.8}},
        {"gray",      {0, 0, 0.6}},
        {"darkgray",  {0, 0, 0.4}},
        {"matblack",  {0, 0, 0.2}},
        {"black",     {0, 0, 0.0}},
        {"w", {0, 0, 1.0}},
        {"o", {0, 0, 0.8}},
        {"k", {0, 0, 0.6}},
        {"j", {0, 0, 0.4}},
        {"f", {0, 0, 0.2}},
        {"e", {0, 0, 0.0}},

		{"r",       {0.833333*(1.0-1.000), 1, 1}},
		{"red",     {0.833333*(1.0-1.000), 1, 1}},
		{"orange",  {0.833333*(1.0-0.933), 1, 1}},
		{"rr",      {0.833333*(1.0-0.933), 1, 1}},
		{"rrr",     {0.833333*(1.0-0.867), 1, 1}},
		{"y",       {0.833333*(1.0-0.800), 1, 1}},
		{"yellow",  {0.833333*(1.0-0.800), 1, 1}},
		{"yy",      {0.833333*(1.0-0.733), 1, 1}},
		{"yyy",     {0.833333*(1.0-0.667), 1, 1}},
		{"green",   {0.833333*(1.0-0.600), 1, 1}},
		{"g",       {0.833333*(1.0-0.600), 1, 1}},
		{"gg",      {0.833333*(1.0-0.533), 1, 1}},
		{"ggg",     {0.833333*(1.0-0.467), 1, 1}},
		{"c",       {0.833333*(1.0-0.400), 1, 1}},
		{"cyan",    {0.833333*(1.0-0.400), 1, 1}},
		{"cc",      {0.833333*(1.0-0.333), 1, 1}},
		{"ccc",     {0.833333*(1.0-0.267), 1, 1}},
		{"b",       {0.833333*(1.0-0.200), 1, 1}},
		{"bb",      {0.833333*(1.0-0.133), 1, 1}},
		{"bbb",     {0.833333*(1.0-0.067), 1, 1}},
		{"blue",    {0.833333*(1.0-0.200), 1, 1}},
		{"violet",  {0.833333*(1.0-0.133), 1, 1}},
		{"magenta", {0.833333*(1.0-0.067), 1, 1}},

		{"darkred",       {0.833333*(1.0-1.000), 1.000, 0.600}},
		{"red",           {0.833333*(1.0-1.000), 1.000, 1.000}},
		{"pink",          {0.833333*(1.0-1.000), 0.500, 1.000}},
		{"pastelpink",    {0.833333*(1.0-0.900), 0.500, 1.000}},
		{"orange",        {0.833333*(1.0-0.933), 1.000, 1.000}},
		{"brown",         {0.833333*(1.0-0.900), 1.000, 0.500}},
		{"darkbrown",     {0.833333*(1.0-0.900), 1.000, 0.300}},
		{"pastelbrown",   {0.833333*(1.0-0.900), 0.600, 0.500}},
		{"orangeyellow",  {0.833333*(1.0-0.867), 1.000, 1.000}},
		{"camel",         {0.833333*(1.0-0.800), 0.700, 0.700}},
		{"pastelyellow",  {0.833333*(1.0-0.800), 0.700, 1.000}},
		{"yellow",        {0.833333*(1.0-0.800), 1.000, 1.000}},
		{"pastelgreen",   {0.833333*(1.0-0.700), 0.600, 1.000}},
		{"yellowgreen",   {0.833333*(1.0-0.700), 1.000, 1.000}},
		{"green",         {0.833333*(1.0-0.600), 1.000, 1.000}},
		{"darkgreen",     {0.833333*(1.0-0.600), 1.000, 0.600}},
		{"mossgreen",     {0.833333*(1.0-0.500), 1.000, 0.300}},
		{"bluegreen",     {0.833333*(1.0-0.500), 1.000, 1.000}},
		{"pastelcyan",    {0.833333*(1.0-0.400), 0.400, 1.000}},
		{"pastelblue",    {0.833333*(1.0-0.250), 0.400, 1.000}},
		{"cyan",          {0.833333*(1.0-0.400), 1.000, 1.000}},
		{"cyanblue",      {0.833333*(1.0-0.400), 1.000, 0.500}},
		{"blue",          {0.833333*(1.0-0.200), 1.000, 1.000}},
		{"violet",        {0.833333*(1.0-0.133), 1.000, 1.000}},
		{"purple",        {0.833333*(1.0-0.100), 1.000, 0.500}},
		{"magenta",       {0.833333*(1.0-0.067), 1.000, 1.000}},
		{"winered",       {0.833333*(1.0-0.002), 0.800, 0.700}},
		{"pastelmagenta", {0.833333*(1.0-0.067), 0.600, 1.000}},
		{"pastelpurple",  {0.833333*(1.0-0.100), 0.400, 0.500}},
		{"pastelviolet",  {0.833333*(1.0-0.133), 0.400, 1.000}},
    };
    return hsbMap;
}


std::array<double, 3> img::Color::rgbFTohsvF(double r, double g, double b)
{
    std::array<double, 3> colorArray{r, g, b};
    std::array<size_t, 3> indices{0, 1, 2};
    std::sort(indices.begin(), indices.end(), [&colorArray](size_t i1, size_t i2){
        return colorArray[i1] < colorArray[i2];
    });
    double min = colorArray[indices[0]], max = colorArray[indices[2]];
    double wid = max - min;
    double h = 0;
    if(std::abs(wid) >= 1e-3) {
        if(indices[2] == 0) {
            h = (colorArray[1] - colorArray[2])/wid;
        } else if (indices[2] == 1) {
            h = (colorArray[2] - colorArray[0])/wid + 2;
        } else {
            h = (colorArray[0] - colorArray[1])/wid + 4;
        }
        if(h > 6.0) h = h - static_cast<int>(h/6)*6;
        h /= 6.0;
    }
    double v = max;
    double s = max - min;
    if(std::abs(max) >= 1e-3) s /= max;
    return std::array<double, 3>{h, s, v};
}


// get RGB from HSV, all the component values are [0,1]float
std::array<double, 3> img::Color::hsvFToRgbF(double h, double s, double v)
{
    double r = v;
    double g = v;
    double b = v;
    if (s > 0) {
        h *= 6.0;
        int i = static_cast<int>(h);
        double f = h - static_cast<double>(i);
        switch (i) {
            default:
            case 0:
                g *= 1 - s * (1 - f);
                b *= 1 - s;
                break;
            case 1:
                r *= 1 - s * f;
                b *= 1 - s;
                break;
            case 2:
                r *= 1 - s;
                b *= 1 - s * (1 - f);
                break;
            case 3:
                r *= 1 - s;
                g *= 1 - s * f;
                break;
            case 4:
                r *= 1 - s * (1 - f);
                g *= 1 - s;
                break;
            case 5:
                g *= 1 - s;
                b *= 1 - s * f;
                break;
        }
    }
    return std::array<double, 3>{r, g, b};
}

// 文字列から色を作成。論理名あるいは{H,S,V}あるいはRGB文字列。
img::Color img::Color::fromPhitsString(std::string colorStr)
{
    auto hsbMap = getNameHSBMap();
    auto it = hsbMap.find(colorStr);
    std::array<double, 3> colorArray;
    if(it != hsbMap.end()){
        // 色名の場合
        colorArray = it->second;
    } else {
        // phits数値文字列入力
        colorStr = utils::dequote(std::make_pair('{', '}'), colorStr, true);
		std::vector<double> values = utils::stringVectorTo<double>(utils::splitString(" ", colorStr, true));
		if(values.size() == 1) {
			/*
			 * 数値が1個の場合は
			 * ・正ならばHの値と解釈し、S=B=1を補う
			 * ・負ならばグレースケールなので-1倍してBの値として、H,S＝0を適用
			 */
			// HSB のSBが省略されている場合はS,B共に1とすることになっている。
			if(values.front() > 0) {
				values.emplace_back(1.0);
				values.emplace_back(1.0);
			} else {
				values = std::vector<double>{0, 0, -values.front()};
			}
		} else if(values.size() != colorArray.size()) {
			throw std::invalid_argument(std::string("HSB color string should consit of 1 or 3 elements, string =") + colorStr);
        }
        for(size_t i =0; i < colorArray.size(); ++i) colorArray[i] = values.at(i);
        // Hueの定義に合わせる
		colorArray[0] = (1.0 - colorArray[0])*0.83333333;
    }
    // hsv -> rgb 変換
    for(size_t i = 0; i < colorArray.size(); ++i) {
        if(colorArray.at(i) > 1 || colorArray.at(i) < 0) {
            throw std::out_of_range("hsb values should be <1 and >0, data = " + colorStr);
        }
    }
    colorArray = hsvFToRgbF(colorArray.at(0), colorArray.at(1), colorArray.at(2));
    return Color(static_cast<int>(std::round(255.0*colorArray.at(0))),
                 static_cast<int>(std::round(255.0*colorArray.at(1))),
                 static_cast<int>(std::round(255.0*colorArray.at(2))),
                 255);
}

img::Color img::Color::fromRgbFArray(const std::array<double, 3> &arr)
{
    return Color(
        static_cast<int>(std::round(255*arr[0])),
        static_cast<int>(std::round(255*arr[1])),
        static_cast<int>(std::round(255*arr[2])),
        255
    );
}

img::Color::Color(const std::string &str)
{
    if(str.empty() || str.front() != '#' || (str.size() != 7 && str.size() != 9)
    || str.substr(1).find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) {
		throw std::invalid_argument(std::string("\"") + str + "\" is not a valid RGB string");
    }


    size_t idx;
	r = std::stoi(str.substr(1, 2), &idx, 16);
	g = std::stoi(str.substr(3, 2), &idx, 16);
	b = std::stoi(str.substr(5, 2), &idx, 16);
    a = 255;

    if (str.size() == 9) {
        a = std::stoi(str.substr(7, 2), &idx, 16);
    }
}

std::string img::Color::toRgbString(bool enableAlpha) const {
	std::stringstream ss;
	ss << std::hex;
	ss << std::setfill('0') << std::setw(2) << r
	   << std::setfill('0') << std::setw(2) << g
       << std::setfill('0') << std::setw(2) << b;
    if(enableAlpha) ss << std::setfill('0') << std::setw(2) << a;
    return std::string("#") + ss.str();
}

bool img::Color::isValid() const
{
    return !(this->r < 0 || this->g < 0 || this->b < 0 || this->a < 0
             || (this->r > 255) || (this->g > 255) || (this->b > 255) || (this->a > 255));
}

const img::Color &img::Color::INVALID_COLOR()
{
    static Color NG = img::Color(-1, -1, -1, 0);
    return NG;
}

img::Color img::Color::complement(const img::Color &c)
{
    return Color(255 - c.r, 255 - c.g, 255 - c.b, c.a);
}

img::Color img::Color::complementWB(const img::Color &c)
{
    static Color WHITE(235, 235, 235);
    static Color BLACK(15, 15, 15);

    return (c.r + c.g + c.b > 128*3) ? BLACK : WHITE;
}

std::vector<img::Color> mcnpColorMap()
{
    using Co = img::Color;
    // Similar to MCNP default color.
    std::vector<img::Color> mcnpColorVec {
        Co(209,31,143),  Co(0,0,255),     Co(255,255,0),   Co(0,255,0),     Co(0,255,255),
        Co(255,166,0),   Co(255,191,204),
#ifndef CREATE_PHITSVIEW
                Co(161,31,240),  // 紫はPHITSでは未定義領域に予約されているので削除
#endif
        Co(166,43,43),   Co(112,128,143),
        Co(240,255,255), Co(222,184,135), Co(128,255,0),   Co(255,0,255),   Co(255,128,79),
        Co(255,248,219), Co(178,33,33),   Co(255,214,0),   Co(240,255,240), Co(240,230,140),
        Co(176,48,97),   Co(217,112,214), Co(217,166,31),  Co(222,161,222), Co(255,245,237),
        Co(161,82,46),   Co(217,191,217), Co(255,99,71),   Co(64,225,209),  Co(245,222,178),
        Co(250,128,115), Co(94,150,161),  Co(184,135,10),  Co(84,107,46),   Co(107,89,204),
        Co(255,140,0),   Co(153,51,204),  Co(143,189,143), Co(46,79,79),    Co(255,20,148),
    };

// ambientlightを止めたら特にブライトネスを下げる必要はなくなった。
//#ifdef USE_CSGJS
//    // for CSG model, Value(Brightness) should be decreased.
//    for(auto &col: mcnpColorVec) {
//        auto hsvFArray = img::Color::rgbFTohsvF(col.rf(), col.gf(), col.bf());
//        auto rgbFArray = img::Color::hsvFToRgbF(hsvFArray[0], hsvFArray[1], hsvFArray[2]*0.8);
//        col = img::Color::fromRgbFArray(rgbFArray);
//    }
//#endif
    return mcnpColorVec;
}



img::Color img::Color::getDefaultColor(int i)
{
    static const std::vector<img::Color> defaultColorMap = mcnpColorMap();
    return defaultColorMap.at(i%defaultColorMap.size());
}


bool img::operator ==(const img::Color &c1, const img::Color &c2) {
	// 1個でも値が違えばfalse
    return !(c1.r != c2.r || c1.g != c2.g || c1.b != c2.b || c1.a != c2.a);
}

std::ostream &img::operator <<(std::ostream &os, const img::Color &color)
{
    os << color.toRgbString();
	return os;
}





picojson::value img::Color::jsonValue() const
{
	/*
	 * Colorの内部変数は
	 * 	int r;
	 * 	int g;
	 * 	int b;
	 * 	double a;
	 * なので、
	 *
	 * ["r":rvalue, "g":gvalue, "b":bvalue, "a":alpha]
	 *
	 * というjsonvalueを作る。
	 *
	 */
	picojson::object colorObj;
    colorObj.insert(std::make_pair(jkey::R, static_cast<double>(r)));
    colorObj.insert(std::make_pair(jkey::G, static_cast<double>(g)));
    colorObj.insert(std::make_pair(jkey::B, static_cast<double>(b)));
    colorObj.insert(std::make_pair(jkey::A, static_cast<double>(a)));
	return picojson::value(colorObj);
}

img::Color img::Color::fromJsonObject(picojson::object obj)
{
    auto red = static_cast<int>(obj.at(jkey::R).get<double>());
    auto green = static_cast<int>(obj.at(jkey::G).get<double>());
    auto blue = static_cast<int>(obj.at(jkey::B).get<double>());
    auto alpha = static_cast<int>(obj.at(jkey::A).get<double>());
    return Color(red, green, blue, alpha);
}




bool img::operator !=(const img::Color &c1, const img::Color &c2) {return !(c1 == c2);}
