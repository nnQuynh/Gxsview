/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MARKER_HPP
#define MARKER_HPP

#include <ostream>
#include <memory>
#include <QColor>
#include <QString>
#include <vtkActor.h>
#include <vtkSmartPointer.h>

#include "component/picojson/picojson.h"



class MarkerData {
public:
    struct jkey {
        static constexpr char MARKERDATA[] = "markerData";
        static constexpr char X[] = "x";
        static constexpr char Y[] = "y";
        static constexpr char Z[] = "z";
        static constexpr char R[] = "r";
        static constexpr char VISIBLE[] = "visible";
        static constexpr char COLOR[] = "color";
    };
    static MarkerData fromJsonObject(const picojson::object &obj);

    MarkerData(const QString &name, double x, double y, double z, double r, bool v, const std::shared_ptr<QColor> &color);
    MarkerData(const QString &name, double x, double y, double z, double r, bool v, const std::shared_ptr<QColor> &color, int reso);
    MarkerData();

    vtkSmartPointer<vtkActor> actor() const {return actor_;}
    const QString &name() const {return name_;}
    double x() const {return x_;}
    double y() const {return y_;}
    double z() const {return z_;}
    double r() const {return r_;}
    bool visible() const {return visible_;}
    const std::shared_ptr<QColor> &color() const {return color_;}

    picojson::value jsonValue() const;



private:
    vtkSmartPointer<vtkActor> actor_;
    QString name_;
    double x_;
    double y_;
    double z_;
    double r_;
    bool visible_;
    std::shared_ptr<QColor> color_;

    static int ID_;
    static constexpr char prefix_[] = "_MARKER_";
};

std::ostream &operator<<(std::ostream &os, const MarkerData &markerData);

#endif // MARKER_HPP
