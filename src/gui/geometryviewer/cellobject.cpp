/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cellobject.hpp"

#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/cell/cellname_utils.hpp"

bool CellObject::isInvalidRegionObject(const CellObject &obj)
{
    return geom::isInvalidRegionName(obj.cell_->cellName());
}

CellObject::CellObject(const std::shared_ptr<const geom::Cell> &cell,
                       const geom::BoundingBox &bb,
                       const vtkSmartPointer<vtkImplicitFunction> &ifunc,
                       const vtkSmartPointer<vtkActor> &actor,
                       int nRefPts, int nRealPts)
    : cell_(cell), bb_(bb), implicitFunction_(ifunc), actor_(actor),
      numRefPoints_(nRefPts), numRealPoints_(nRealPts), polyDataSizeMB_(0), opacity_(1.0)
{;}

CellObject::CellObject(std::shared_ptr<const geom::Cell> &&cell,
                       geom::BoundingBox &&bb,
                       vtkSmartPointer<vtkImplicitFunction> &&ifunc,
                       vtkSmartPointer<vtkActor> &&actor,
                       int &&nRefPts, int &&nRealPts)
    : cell_(cell), bb_(bb), implicitFunction_(ifunc), actor_(actor),
      numRefPoints_(nRefPts), numRealPoints_(nRealPts), polyDataSizeMB_(0), opacity_(1.0)
{;}
