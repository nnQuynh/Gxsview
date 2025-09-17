/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CELLCUTTER_HPP
#define CELLCUTTER_HPP

#include <array>

#include <vtkActor.h>
#include <vtkBox.h>
#include <vtkImplicitFunction.h>
#include <vtkSmartPointer.h>

#include "component/picojson/picojson.h"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "gui/geometryviewer/planeinfo.hpp"


class CellCutter
{
    friend bool operator == (const CellCutter &c1, const CellCutter &c2);
    friend class CutCellsDialog;



public:
    struct jkey {
        static constexpr char CELLCUTTER[]="cellcutter";
        static constexpr char ENABLED[] = "enabled";
        static constexpr char XYZPLANE_INFO[] = "xyzPlaneInfo";
        static constexpr char PLANEBOX[] = "planeBox";
        static constexpr char CUTTINGBOX[] = "cuttingBox";
    };

    CellCutter();
    CellCutter(const std::array<PlaneInfo, 3> &planeSet, const geom::BoundingBox &sizeBB,
               const std::array<double, 6> &range);

    void clear(){*this = CellCutter();}
    std::array<PlaneInfo, 3> xyzPlaneInfo() const {return xyzPlaneInfo_;}

    void setXyzPlaneInfo(const std::array<PlaneInfo, 3> &xyzplanes);
    vtkSmartPointer<vtkImplicitFunction> cutImplicitFunction(vtkSmartPointer<vtkImplicitFunction> iFunc) const;
    std::array<vtkSmartPointer<vtkActor>, 3> planeActors() const {return actors_;}
    // ジオメトリカットが同じならtrueを返す
    bool isSameCutting(const CellCutter &c2);
    const geom::BoundingBox &planeCuttingBox() const {return planeCutterBox_;}  // 補助平面カットに対応したBBを返す。
    bool enabled() const;
    std::string toInfoString() const;
    // 表示領域サイズが変わった時に補助平面のActorのサイズも調整する。現存のActorは破棄されることに注意
    void adjustPlaneActors(const geom::BoundingBox &bb);

    vtkSmartPointer<vtkBox> cuttingBox() const {return cuttingBox_;}
    const std::array<std::shared_ptr<geom::Plane>, 6> & cuttingBoxPlanes() const {return cuttingBoxPlanes_;}

    // Save as JSON and restore from JSON
    picojson::value json() const;
    static CellCutter fromJsonObject(const picojson::object &obj);

    static vtkSmartPointer<vtkActor> createCutterPlaneActor(const PlaneInfo &plinfo, const geom::BoundingBox &refBB, int directionIndex);

private:
    // 平面カッター
    std::array<PlaneInfo, 3> xyzPlaneInfo_;
    std::array<vtkSmartPointer<vtkActor>, 3> actors_;
    // planeでカットした結果のBox.このBBはsyzPlaneInfo_から計算されるが、呼び出しが頻繁なので変数として保持する。
    geom::BoundingBox planeCutterBox_;
    geom::BoundingBox planeBox_;    // 平面表示する範囲のBox

    // Boxカッター
    vtkSmartPointer<vtkBox> cuttingBox_;
    std::array<std::shared_ptr<geom::Plane>, 6> cuttingBoxPlanes_; // cuttingBoxを構成する6平面
};

bool operator == (const CellCutter &c1, const CellCutter &c2);
bool operator != (const CellCutter &c1, const CellCutter &c2);

#endif // CELLCUTTER_HPP
