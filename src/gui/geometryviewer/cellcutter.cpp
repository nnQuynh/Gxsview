/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cellcutter.hpp"

#include <vector>


#include <vtkContourFilter.h>
#include <vtkImplicitBoolean.h>
#include <vtkPlane.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkSampleFunction.h>

#include "core/utils/message.hpp"
#include "core/math/nvector.hpp"

CellCutter::CellCutter()
    : actors_(std::array<vtkSmartPointer<vtkActor>, 3>{nullptr, nullptr, nullptr}),
      planeCutterBox_(geom::BoundingBox::universalBox()), cuttingBox_(nullptr)
{
    using Vec3 = math::Vector<3>;
    xyzPlaneInfo_ = std::array<PlaneInfo, 3>{
          PlaneInfo(false, Vec3{1,0,0}, 0, 1),
          PlaneInfo(false, Vec3{0,1,0}, 0, 1),
          PlaneInfo(false, Vec3{0,0,1}, 0, 1),
    };


}



// rangeは{xmin, xmax, ymin, ymax, zmin, zmax} ?min > ?maxの場合は無効なbox指定として無視する。
CellCutter::CellCutter(const std::array<PlaneInfo, 3> &planeSet, const geom::BoundingBox &sizeBB,
                       const std::array<double, 6> &range)
    :xyzPlaneInfo_(planeSet), planeCutterBox_(geom::BoundingBox::universalBox()), planeBox_(sizeBB)
{
    using Vec3 = math::Vector<3>;
    // cuttingBox
    adjustPlaneActors(planeBox_.range());



    bool validRange = true;
    for(size_t i = 0; i < 3; ++i) {
        if(range[2*i] > range[2*i+1]) {
            validRange = false;
            break;
        }
    }
    if(validRange) {
        cuttingBox_ = vtkSmartPointer<vtkBox>::New();
        cuttingBox_->SetBounds(range.data());
        cuttingBoxPlanes_ = std::array<std::shared_ptr<geom::Plane>,6>{
            std::make_shared<geom::Plane>("", Vec3{ 1,0,0}, Vec3{range[0], 0, 0}, false),
            std::make_shared<geom::Plane>("", Vec3{-1,0,0}, Vec3{range[1], 0, 0}, false),
            std::make_shared<geom::Plane>("", Vec3{0, 1,0}, Vec3{0, range[2], 0}, false),
            std::make_shared<geom::Plane>("", Vec3{0,-1,0}, Vec3{0, range[3], 0}, false),
            std::make_shared<geom::Plane>("", Vec3{0,0, 1}, Vec3{0, 0, range[4]}, false),
            std::make_shared<geom::Plane>("", Vec3{0,0,-1}, Vec3{0, 0, range[5]}, false),
        };
    }
}

void CellCutter::setXyzPlaneInfo(const std::array<PlaneInfo, 3> &xyzplanes)
{
    xyzPlaneInfo_ = xyzplanes;

    // BBを更新
    double MAX_EXTENT = geom::BoundingBox::MAX_EXTENT;
    std::array<std::pair<double, double>, 3> regions{
        std::make_pair(-MAX_EXTENT, MAX_EXTENT),
        std::make_pair(-MAX_EXTENT, MAX_EXTENT),
        std::make_pair(-MAX_EXTENT, MAX_EXTENT)
    };
    // 各planeの方向ベクトルは自明でxyzとする。将来的には拡張の可能性はある。
    for(size_t i = 0; i < 3; ++i) {
        if(xyzPlaneInfo_[i].cutting > 0 && xyzPlaneInfo_[i].visible) {
            regions[i].second = xyzPlaneInfo_[i].pos;
        } else if (xyzPlaneInfo_[i].cutting < 0 && xyzPlaneInfo_[i].visible) {
            regions[i].first = xyzPlaneInfo_[i].pos;
        }
    }
    planeCutterBox_ = geom::BoundingBox(
            regions[0].first, regions[0].second,
            regions[1].first, regions[1].second,
            regions[2].first, regions[2].second);
}

vtkSmartPointer<vtkImplicitFunction> CellCutter::cutImplicitFunction(vtkSmartPointer<vtkImplicitFunction> iFunc) const
{
    std::vector<vtkSmartPointer<vtkImplicitFunction>> planeFuncs;
    for(size_t i = 0; i < 3; ++i) {
        if(xyzPlaneInfo_[i].cutting != 0 && xyzPlaneInfo_[i].visible) {
            double sign = (xyzPlaneInfo_[i].cutting > 0) ? 1 : -1;

            math::Point center = xyzPlaneInfo_[i].pos*xyzPlaneInfo_[i].normal;
            math::Vector<3> normal = sign*xyzPlaneInfo_[i].normal;
            auto plane = vtkSmartPointer<vtkPlane>::New();
            plane->SetOrigin(center.x(), center.y(), center.z());
            plane->SetNormal(normal.x(), normal.y(), normal.z());
            planeFuncs.emplace_back(plane);
        }
    }

//    if(planeFuncs.empty()) {
//        return iFunc;
//    } else {
//        auto bop = vtkSmartPointer<vtkImplicitBoolean>::New();
//        for(auto func: planeFuncs) {
//            bop->AddFunction(func);
//        }
//        bop->AddFunction(iFunc);
//        bop->SetOperationTypeToIntersection();
//        return bop;
//    }

    vtkSmartPointer<vtkImplicitFunction> retFunc = iFunc;
    if(!planeFuncs.empty()) {
        auto bop = vtkSmartPointer<vtkImplicitBoolean>::New();
        for(auto func: planeFuncs) {
            bop->AddFunction(func);
        }
        bop->AddFunction(iFunc);
        bop->SetOperationTypeToIntersection();
        if(!cuttingBox_) {
            return bop;
        } else {
            retFunc = bop;
        }
    }
    if(cuttingBox_) {
        auto b = vtkSmartPointer<vtkImplicitBoolean>::New();
        b->AddFunction(retFunc);
        b->AddFunction(cuttingBox_);
        b->SetOperationTypeToDifference();
        return b;
    }

    return retFunc;
}

#include "core/utils/numeric_utils.hpp"
bool CellCutter::isSameCutting(const CellCutter &c2)
{
    assert(this->xyzPlaneInfo_.size() == c2.xyzPlaneInfo_.size());
    for(size_t i = 0; i < xyzPlaneInfo_.size(); ++i) {
        const PlaneInfo pi1 =  xyzPlaneInfo_.at(i);
        const PlaneInfo pi2 = c2.xyzPlaneInfo_.at(i);
        /*
         * カット設定の差異を調べる。
         * １．チェックしなくて良いケース=この方向では判別できないので保留(continue)
         * ・両平面無効化状態
         * ・両平面カットなし
         * ２．明らかにfalseのケース
         * ・一方が有効で片方が無効　かつ　有効の方がカットあり設定の場合
         * ・両平面でカットサイドが異なる場合
         * ３．カット位置を調べる必要があるケース
         * ・カットサイドが両者同じ場合
         *
         */
        // ケース１
        if(pi1.visible == pi2.visible && pi1.visible == false) continue;
        if(pi1.cutting == 0 && pi2.cutting == 0) continue;
        // ケース２
        if(pi1.visible != pi2.visible) {
            if(pi1.visible && pi1.cutting != 0) return false;
            if(pi2.visible && pi2.cutting != 0) return false;
        }
        if(pi1.cutting != pi2.cutting) return false;

        // ケース３
        // ここまでで両者visibleで両者cuttingが同じことが保証されている。
        double sum = std::abs(pi1.pos) + std::abs(pi2.pos);
        if(sum < math::EPS) {
            continue;  // 両者原点で一致と判断
        } else {
            if(std::abs((pi1.pos - pi2.pos)/sum) > math::EPS) return false;
        }
    }
    if(static_cast<bool>(this->cuttingBox_) != static_cast<bool>(c2.cuttingBox_)) return false;
    if(this->cuttingBox_) {
        double bd1[6], bd2[6];
        cuttingBox_->GetBounds(bd1);
        c2.cuttingBox_->GetBounds(bd2);
        for(size_t i = 0; i < 6; ++i) {
            if(!utils::isSameDouble(bd1[i], bd2[i])) return false;
        }
    }
    return true;
}

// 補助平面設定(カット/表示)あるいはcuttingBoxが1つでも有効になっていればtrue
bool CellCutter::enabled() const
{
    if(cuttingBox_) return true;
    for(const auto &pinfo: xyzPlaneInfo_) {
        if(pinfo.visible) return true;
    }
    return false;
}


std::string CellCutter::toInfoString() const
{
    std::stringstream ss;
    ss << "enabled:" << (enabled() ? "true" : "false") << ", bb:" << planeCutterBox_.toInputString() << std::endl;
    ss << "cutting planes: \n";
    for(size_t i = 0; i < xyzPlaneInfo_.size(); ++i) {
        const auto& pinfo = xyzPlaneInfo_.at(i);
        ss << "direction " << i << ", visible:" << (pinfo.visible ? "true" : "false")
           << ", cutting:" << pinfo.cutting << ", pos:" << pinfo.pos << "\n";
    }
    if(cuttingBox_) {
        double bounds[6];
        cuttingBox_->GetBounds(bounds);
        ss << "cutting box: " << std::vector<double>(bounds, bounds+6);
    }
    return ss.str();
}

void CellCutter::adjustPlaneActors(const geom::BoundingBox &bb)
{
    // ここで現在のPlaneBoxとregionを比較して変更がなければ何もしなくてよいが、
    // actor生成コストはしれているのでとりあえず生成にしている。
    planeBox_ = bb;
    for(size_t i = 0; i < xyzPlaneInfo_.size(); ++i) {
        actors_.at(i) = CellCutter::createCutterPlaneActor(xyzPlaneInfo_.at(i), planeBox_, i);
    }
}

picojson::value CellCutter::json() const
{
    picojson::object obj;

    obj.insert(std::make_pair(jkey::PLANEBOX, this->planeBox_.json()));
    picojson::array xyzPlaneValues;
    for(size_t i = 0; i < xyzPlaneInfo_.size(); ++i) xyzPlaneValues.emplace_back(xyzPlaneInfo_.at(i).jsonValue());
    obj.insert(std::make_pair(jkey::XYZPLANE_INFO, xyzPlaneValues));
    // cutterbox
    if(cuttingBox_) {
        double bd[6];
        cuttingBox_->GetBounds(bd);
        picojson::array arr(bd, bd+6);
        obj.insert(std::make_pair(jkey::CUTTINGBOX, picojson::value(arr)));
    }

    return picojson::value(obj);
}

CellCutter CellCutter::fromJsonObject(const picojson::object &obj)
{
    auto bb = geom::BoundingBox::fromJsonObject(obj.at(jkey::PLANEBOX).get<picojson::object>());
    picojson::array pinfoJsonArray = obj.at(jkey::XYZPLANE_INFO).get<picojson::array>();
    std::array<PlaneInfo, 3> pinfoArray;
    for(size_t i = 0; i < 3; ++i) pinfoArray.at(i) = PlaneInfo::fromJsonObject(pinfoJsonArray.at(i).get<picojson::object>());

    std::array<double, 6> range{1, -1, 1, -1, 1, -1};
    auto it = obj.find(jkey::CUTTINGBOX);
    if(it != obj.end()) {
        picojson::array vArray =it->second.get<picojson::array>();
        std::vector<double> bd;
        for(const auto &v: vArray) {
            bd.emplace_back(v.get<double>());
        }
        assert(bd.size() == 6);
        range = std::array<double, 6>{bd[0], bd[1], bd[2], bd[3], bd[4], bd[5]};
    }
    return CellCutter(pinfoArray, bb, range);
}



vtkSmartPointer<vtkActor> CellCutter::createCutterPlaneActor(const PlaneInfo &plinfo, const geom::BoundingBox &refBB, int directionIndex)
{
    using Vec3 = math::Vector<3>;
    static const std::array<Vec3,3> NORMALS{Vec3{1,0,0}, Vec3{0,1,0}, Vec3{0,0,1}};
    geom::BoundingBox bb = refBB;
    bb.expand(2.0);
    if(!plinfo.visible || plinfo.cutting != 0) return nullptr;
    math::Point center = refBB.center();
    center[directionIndex] = plinfo.pos;
    auto plane = vtkSmartPointer<vtkPlane>::New();
    plane->SetOrigin(center.x(), center.y(), center.z());
    const Vec3 &n = NORMALS.at(directionIndex);
    plane->SetNormal(n.x(), n.y(), n.z());
    auto sample = vtkSmartPointer<vtkSampleFunction>::New();
    sample->SetImplicitFunction(plane);
    double *bd = bb.range().data();
    sample->SetModelBounds(bd);
    sample->ComputeNormalsOff();
    sample->SetSampleDimensions(10, 10, 10);
    sample->Update();
    // contour
    auto surface = vtkSmartPointer<vtkContourFilter>::New();
    surface->SetInputConnection(sample->GetOutputPort());
    surface->SetValue(0, 0.0);
    surface->Update();
    auto polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->DeepCopy(surface->GetOutput());
    // mapper
    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);
    mapper->ScalarVisibilityOff();
    // actor
    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetOpacity(0.85);
    return actor;
}


bool operator ==(const CellCutter &c1, const CellCutter &c2)
{
    if(c1.xyzPlaneInfo_.size() != c2.xyzPlaneInfo_.size()) return false;
    for(size_t i = 0; i < c1.xyzPlaneInfo_.size(); ++i) {
        if(c1.xyzPlaneInfo_[i] != c2.xyzPlaneInfo_[i]) return false;
    }
    return true;
}
bool operator !=(const CellCutter &c1, const CellCutter &c2)
{
    return ! (c1==c2);
}
