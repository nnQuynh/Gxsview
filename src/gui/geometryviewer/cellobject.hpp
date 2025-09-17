/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CELLOBJECT_HPP
#define CELLOBJECT_HPP

#include <memory>
#include "vtkSmartPointer.h"
#include "vtkActor.h"
#include "vtkImplicitFunction.h"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/cell/cell.hpp"

/*
 * Cell additional information required by vtk system.
 *
 */
struct CellObject
{
public:
    // CellObjectが二重定義/未定義領域のものの場合trueを返す.
    static bool isInvalidRegionObject(const CellObject &obj);

	// コンストラクタ
    CellObject(){;}
    CellObject(const std::shared_ptr<const geom::Cell>& cell_,
			   const geom::BoundingBox &bb,
			   const vtkSmartPointer<vtkImplicitFunction> &ifunc,
			   const vtkSmartPointer<vtkActor> &actor, int nRefPts, int nRealPts);
    CellObject(std::shared_ptr<const geom::Cell>&& cell_,
               geom::BoundingBox &&bb,
               vtkSmartPointer<vtkImplicitFunction> &&ifunc,
               vtkSmartPointer<vtkActor> &&actor,
               int &&nRefPts, int &&nRealPts);

    const std::shared_ptr<const geom::Cell>& cell() const {return cell_;}
    const geom::BoundingBox &bb() const {return bb_;}
    const vtkSmartPointer<vtkActor> &actor() const {return actor_;}

    void setBB(const geom::BoundingBox &bb) {bb_ = bb;}

    std::shared_ptr<const geom::Cell> cell_;
    geom::BoundingBox bb_;
    vtkSmartPointer<vtkImplicitFunction> implicitFunction_;
	vtkSmartPointer<vtkActor>actor_;
	int numRefPoints_;
	int numRealPoints_;
    int polyDataSizeMB_;
    float opacity_;
};


#endif // CELLOBJECT_HPP
