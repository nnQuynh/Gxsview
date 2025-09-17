/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "marker.hpp"

#include <vtkSphereSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
namespace {

constexpr int DEFAULT_RESOLUTION = 16;

constexpr char DEFAULT_COLOR[] = "#b40000";
constexpr double DEFAULT_X = 0;
constexpr double DEFAULT_Y = 0;
constexpr double DEFAULT_Z = 0;
constexpr double DEFAULT_R = 10;
constexpr bool DEFAULT_VISIBLE = true;
}  // end anonymous namespace


int MarkerData::ID_;

std::ostream &operator<<(std::ostream &os, const MarkerData &md)
{
    os << "{" << md.name().toStdString() << md.x() << " " << md.y() << " " << md.z()
       << ", " << md.r() << ", " << md.color()->name().toStdString() << "}";
    return os;
}




MarkerData::MarkerData(const QString &name, double x, double y, double z, double r, bool v, const std::shared_ptr<QColor> &color, int reso)
    :name_(name), x_(x), y_(y), z_(z), r_(r), visible_(v),color_(color)
{
    if(visible_) {
        actor_ = vtkSmartPointer<vtkActor>::New();
        auto  sphereSource = vtkSmartPointer<vtkSphereSource>::New();
        sphereSource->SetCenter(x_, y_, z_);
        sphereSource->SetRadius(r_);
        sphereSource->SetPhiResolution(reso);
        sphereSource->SetThetaResolution(reso);
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(sphereSource->GetOutputPort());
        actor_->SetMapper(mapper);
        actor_->GetProperty()->SetColor(color_->redF(), color_->greenF(), color_->blueF());
        actor_->GetProperty()->SetOpacity(color_->alphaF());
    }
}

MarkerData::MarkerData(const QString &name, double x, double y, double z, double r, bool v, const std::shared_ptr<QColor> &color)
    :MarkerData(name, x, y, z, r, v, color, DEFAULT_RESOLUTION)
{}

MarkerData::MarkerData()
    :MarkerData(QString(prefix_) + QString::number(++ID_),
                DEFAULT_X, DEFAULT_Y, DEFAULT_Z, DEFAULT_R,
                DEFAULT_VISIBLE, std::make_shared<QColor>(QColor(DEFAULT_COLOR)))
{}

picojson::value MarkerData::jsonValue() const
{
    namespace pj = picojson;
    pj::object obj;
    obj.insert(std::make_pair(jkey::X, x_));
    obj.insert(std::make_pair(jkey::Y, y_));
    obj.insert(std::make_pair(jkey::Z, z_));
    obj.insert(std::make_pair(jkey::R, r_));
    obj.insert(std::make_pair(jkey::VISIBLE, visible_));
    obj.insert(std::make_pair(jkey::COLOR, color_->name().toStdString()));
    return pj::value(obj);
}

MarkerData MarkerData::fromJsonObject(const picojson::object &obj)
{
    try {
        auto x = obj.at(jkey::X).get<double>();
        auto y = obj.at(jkey::Y).get<double>();
        auto z = obj.at(jkey::Z).get<double>();
        auto r = obj.at(jkey::R).get<double>();
        auto v = obj.at(jkey::VISIBLE).get<bool>();
        auto colStr = obj.at(jkey::COLOR).get<std::string>();
        return MarkerData("", x, y, z, r, v, std::make_shared<QColor>(QColor(QString::fromStdString(colStr))));
    } catch (...) {
        std::cerr << "Restoring from json object failed. Default values are applied.";
        return MarkerData();
    }
}


