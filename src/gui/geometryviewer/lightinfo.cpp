/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "lightinfo.hpp"

#include <algorithm>
#include <cassert>
#include <sstream>

#include <vtkLight.h>
#include <vtkLightCollection.h>
#include <vtkRenderer.h>

#include <vtkShadowMapBakerPass.h>
#include <vtkRenderPass.h>
#include <vtkShadowMapPass.h>
#include <vtkCameraPass.h>
#include <vtkSequencePass.h>
#include <vtkRenderPassCollection.h>

#include "core/utils/message.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/json_utils.hpp"


LightInfo::LightInfo() :
    position_(std::array<double, 3>{0,0,100}),
    focalPoint_(std::array<double, 3>{0,0,0}),
    ambientColor_(std::array<double, 3>{0,0,0}),
    diffuseColor_(std::array<double, 3>{1,1,1}),
    specularColor_(std::array<double, 3>{1,1,1}),
    shadowEnabled_(false),
    resolutionLevel_(1),
    linkedWithCamera_(true)
{}

LightInfo::LightInfo(const std::array<double, 3> &pos,
                     const std::array<double, 3> &focal,
                     const std::array<double, 3> &ambient,
                     const std::array<double, 3> &diffuse,
                     const std::array<double, 3> &specular,
                     bool enableShadow,
                     int resolutionLevel,
                     bool likedWithCamera)
    : position_(pos), focalPoint_(focal),
      ambientColor_(ambient), diffuseColor_(diffuse), specularColor_(specular),
      shadowEnabled_(enableShadow), resolutionLevel_(resolutionLevel), linkedWithCamera_(likedWithCamera)
{}

std::string LightInfo::toString() const
{
    std::stringstream ss;
    ss << "pos = {" << position_[0] << ", " << position_[1] << ", " << position_[2] << "}  "
       << "focal = {" << focalPoint_[0] << ", " << focalPoint_[1] << ", " << focalPoint_[2] << "}  "
       << "ambient = {" << ambientColor_[0] << ", " << ambientColor_[1] << ", " << ambientColor_[2] << "}  "
       << "diffuse = {" << diffuseColor_[0] << ", " << diffuseColor_[1] << ", " << diffuseColor_[2] << "}  "
       << "specular = {" << specularColor_[0] << ", " << specularColor_[1] << ", " << specularColor_[2] << "}  "
       << "shadowEnabled = " << (shadowEnabled_ ? "true  " : "false  ")
       << "resolutionLevel = " << resolutionLevel_ << " "
       << "linkedWithCamera = " << (linkedWithCamera_ ? "true" : "false");
    return ss.str();
}

picojson::value LightInfo::jsonValue() const
{
    picojson::object obj;
    std::vector<double> posVec{position_[0], position_[1], position_[2]};
    std::vector<double> focalVec{focalPoint_[0], focalPoint_[1], focalPoint_[2]};
    std::vector<double> ambientVec{ambientColor_[0], ambientColor_[1], ambientColor_[2]};
    std::vector<double> diffuseVec{diffuseColor_[0], diffuseColor_[1], diffuseColor_[2]};
    std::vector<double> specularVec{specularColor_[0], specularColor_[1], specularColor_[2]};
    obj.insert(std::make_pair(jkey::POSITION, picojson::array(posVec.cbegin(), posVec.cend())));
    obj.insert(std::make_pair(jkey::FOCALPOINT, picojson::array(focalVec.cbegin(), focalVec.cend())));
    obj.insert(std::make_pair(jkey::AMBIENTCOLOR, picojson::array(ambientVec.cbegin(), ambientVec.cend())));
    obj.insert(std::make_pair(jkey::DIFFUSECOLOR, picojson::array(diffuseVec.cbegin(), diffuseVec.cend())));
    obj.insert(std::make_pair(jkey::SPECULARCOLOR, picojson::array(specularVec.cbegin(), specularVec.cend())));
    obj.insert(std::make_pair(jkey::SHADOWENABLED, shadowEnabled_));
    obj.insert(std::make_pair(jkey::RESOLUTIONLEVEL, std::to_string(resolutionLevel_)));
    obj.insert(std::make_pair(jkey::LINKEDWITHCAMERA, linkedWithCamera_));
    return picojson::value(obj);
}



LightInfo LightInfo::fromRenderer(vtkRenderer * const renderer)
{
    LightInfo linfo;
    vtkLightCollection* lightCollection = renderer->GetLights();
    lightCollection->InitTraversal();
    vtkLight* light = lightCollection->GetNextItem();
    assert(light);

    double *buff;
    buff = light->GetPosition();
    linfo.position_ = {buff[0], buff[1], buff[2]};
    buff = light->GetFocalPoint();
    linfo.focalPoint_ = {buff[0], buff[1], buff[2]};
    buff = light->GetAmbientColor();
    linfo.ambientColor_ = {buff[0], buff[1], buff[2]};
    buff = light->GetDiffuseColor();
    linfo.diffuseColor_ = {buff[0], buff[1], buff[2]};
    buff = light->GetSpecularColor();
    linfo.specularColor_ = {buff[0], buff[1], buff[2]};

    // 醜いコードだが、passをセットする手順の逆をたどらないとshadowmapがセットされているかは
    // 判定できない。
    bool isShadowEnabled = false;
    auto cameraPass = dynamic_cast<vtkCameraPass*>(renderer->GetPass());
    if(cameraPass) {
        auto dpass = cameraPass->GetDelegatePass();
        if(dpass) {
            auto seqPass = dynamic_cast<vtkSequencePass*>(dpass);
            if(seqPass) {
                auto passes = dynamic_cast<vtkRenderPassCollection*>(seqPass->GetPasses());
                if(passes) {
                    passes->InitTraversal();
                    vtkRenderPass* passElement;
                    while(passElement = passes->GetNextRenderPass(), passElement) {
                        auto pass = dynamic_cast<vtkShadowMapBakerPass*>(passElement);
                        if(pass) {
                            isShadowEnabled = true;
                            linfo.resolutionLevel_ = pass->GetResolution()/REF_SHADOW_RESOLUTION;
                            break;
                        }
                    }
                }
            }
        }
    }
    linfo.shadowEnabled_ = isShadowEnabled;
    if(linfo.resolutionLevel_ <= 0) linfo.resolutionLevel_ = 1;
    linfo.linkedWithCamera_ = static_cast<bool>(renderer->GetLightFollowCamera());

    return linfo;
}


LightInfo LightInfo::fromJsonObject(const picojson::object &obj)
{
    using Pv = picojson::value;

    LightInfo linfo;
    utils::restoreFromObj(obj, jkey::POSITION, [&linfo](const Pv &v){
        auto posJsonArray = v.get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) linfo.position_[i] = posJsonArray.at(i).get<double>();
    });
    utils::restoreFromObj(obj, jkey::FOCALPOINT, [&linfo](const Pv &v){
        auto focalJsonArray = v.get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) linfo.focalPoint_[i] = focalJsonArray.at(i).get<double>();
    });
    utils::restoreFromObj(obj, jkey::AMBIENTCOLOR, [&linfo](const Pv &v){
        auto arr = v.get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) linfo.ambientColor_[i] = arr.at(i).get<double>();
    });
    utils::restoreFromObj(obj, jkey::DIFFUSECOLOR, [&linfo](const Pv &v){
        auto arr = v.get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) linfo.diffuseColor_[i] = arr.at(i).get<double>();
    });
    utils::restoreFromObj(obj, jkey::SPECULARCOLOR, [&linfo](const Pv &v){
        auto arr = v.get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) linfo.specularColor_[i] = arr.at(i).get<double>();
    });

    utils::restoreFromObj(obj, jkey::SHADOWENABLED, [&linfo](const Pv &v){
        linfo.shadowEnabled_ = v.get<bool>();
    });
    utils::restoreFromObj(obj, jkey::RESOLUTIONLEVEL, [&linfo](const Pv &v){
        linfo.resolutionLevel_ = utils::stringTo<int>(v.get<std::string>());
    });
    utils::restoreFromObj(obj, jkey::LINKEDWITHCAMERA, [&linfo](const Pv &v){
        linfo.linkedWithCamera_ = v.get<bool>();
    });

    return linfo;
}


