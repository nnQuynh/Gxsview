/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TRAJECTORYCREATINGWORKER_HPP
#define TRAJECTORYCREATINGWORKER_HPP

#include <vector>

#include <vtkActor.h>
#include <vtkCellArray.h>
#include <vtkLine.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkSmartPointer.h>

#include "core/math/nvector.hpp"
#include "core/physics/physconstants.hpp"
#include "core/utils/progress_utils.hpp"
#include "core/utils/workerinterface.hpp"
#include "gui/geometryviewer/trajectorypane/particleconfig.hpp"
#include "core/io/input/cgview/cgviewdata.hpp"

template<> struct WorkerTypeTraits<class TrajectoryCreatingWorker> {
    // 返り値はvtkSmartPointer<vtkActor>のvector
    typedef std::vector<vtkSmartPointer<vtkActor>> result_type;
};


class TrajectoryCreatingWorker: public WorkerInterface<TrajectoryCreatingWorker>
{
public:
    typedef WorkerTypeTraits<TrajectoryCreatingWorker>::result_type result_type;
    static OperationInfo info();


    TrajectoryCreatingWorker(double tmin, double tmax, const tjp::ParticleSetting &ps,
                             const std::vector<cgv::Trajectory> &trajectories)
        : tmin_(tmin), tmax_(tmax), particleSetting_(ps),
          trajectories_(trajectories)
    {}

    static result_type collect(std::vector<result_type> *resultVec) {return collectVector<result_type>(resultVec);}
    void impl_operation(size_t index, int threadNumber, result_type* results);

private:
    const double tmin_;
    const double tmax_;
    const tjp::ParticleSetting &particleSetting_;
    const std::vector<cgv::Trajectory> &trajectories_;
};



#endif // TRAJECTORYCREATINGWORKER_HPP
