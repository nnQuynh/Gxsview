/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef LIGHTINFO_HPP
#define LIGHTINFO_HPP

#include <array>
#include <string>

#include "component/picojson/picojson.h"


class vtkRenderer;


class LightInfo
{
public:
    static constexpr int REF_SHADOW_RESOLUTION = 1024;
    struct jkey {
        static constexpr char LIGHTINFO[] = "lightinfo";
        static constexpr char POSITION[] = "position";
        static constexpr char FOCALPOINT[] = "focalPoint";
        static constexpr char AMBIENTCOLOR[] = "ambientColor";
        static constexpr char DIFFUSECOLOR[] = "diffuseColor";
        static constexpr char SPECULARCOLOR[] = "specularColor";
        static constexpr char SHADOWENABLED[] = "shadowEnabled";
        static constexpr char RESOLUTIONLEVEL[] = "resolutionLevel";
        static constexpr char LINKEDWITHCAMERA[] = "linkedWithCamera";
    };

    LightInfo();
    LightInfo(const std::array<double, 3> & pos,
              const std::array<double, 3> & focal,
              const std::array<double, 3> & ambient,
              const std::array<double, 3> & diffuse,
              const std::array<double, 3> & specular,
              bool enableShadow,
              int resolutionLevel,
              bool linkedWithCamera);

    std::string toString() const;
    double posX () const {return position_[0];}
    double posY () const {return position_[1];}
    double posZ() const {return position_[2];}
    double focalX() const {return focalPoint_[0];}
    double focalY() const {return focalPoint_[1];}
    double focalZ() const {return focalPoint_[2];}
    const std::array<double, 3> position() const {return position_;}
    const std::array<double, 3> focalPoint() const {return focalPoint_;}
    const std::array<double, 3> ambient() const {return ambientColor_;}
    const std::array<double, 3> diffuse() const {return diffuseColor_;}
    const std::array<double, 3> specular() const {return specularColor_;}
    bool shadowEnabled() const {return shadowEnabled_;}
    int resolutionLevel() const {return resolutionLevel_;}
    bool linkedWithCamera() const {return linkedWithCamera_;}

    picojson::value  jsonValue() const;

    // static
    static LightInfo fromRenderer(vtkRenderer *const renderer);
    static LightInfo fromJsonObject(const picojson::object &obj);

private:
    std::array<double, 3> position_;
    std::array<double, 3> focalPoint_;
    std::array<double, 3> ambientColor_;
    std::array<double, 3> diffuseColor_;
    std::array<double, 3> specularColor_;
    bool shadowEnabled_;
    int resolutionLevel_;
    bool linkedWithCamera_;

};

#endif // LIGHTINFO_HPP
