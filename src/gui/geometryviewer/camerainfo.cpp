/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "camerainfo.hpp"

#include "core/utils/message.hpp"
#include <array>

CameraInfo::CameraInfo(const std::array<double, 9> &arr)
{
    position_[0] = arr.at(0);
    position_[1] = arr[1];
    position_[2] = arr[2];
    focalPoint_[0] = arr[3];
    focalPoint_[1] = arr[4];
    focalPoint_[2] = arr[5];
    viewUp_[0] = arr[6];
    viewUp_[1] = arr[7];
	viewUp_[2] = arr[8];
}

CameraInfo CameraInfo::fromCamera(vtkCamera * const camera) {
    CameraInfo cinfo;
    camera->GetPosition(cinfo.position_.data());
    camera->GetFocalPoint(cinfo.focalPoint_.data());
    camera->GetViewUp(cinfo.viewUp_.data());
//    camera->Print(std::cout);
	return cinfo;
}

void CameraInfo::setToCamera(const CameraInfo &cinfo, vtkCamera *camera)
{
    camera->SetPosition(cinfo.position_.data());
    camera->SetFocalPoint(cinfo.focalPoint_.data());
    camera->SetViewUp(cinfo.viewUp_.data());

//    // Camera変更後にActorが表示されない問題に対して、cameraのプロパティをpointerで更新するという
//    // 対応策が有るらしい。(動かなかった)
//    // http://vtk.1045678.n5.nabble.com/Updating-vtkCamera-after-SetPosition-and-SetFocalPoint-td3227769.html
//    double *cpos = camera->GetPosition();
//    double *fpos = camera->GetFocalPoint();
//    double *vup = camera->GetViewUp();
//    for(size_t i = 0; i < 3; ++i) {
//        cpos[i] = cinfo.position[i];
//        fpos[i] = cinfo.focalPoint[i];
//        vup[i] = cinfo.viewUp[i];
//    }
}

std::string CameraInfo::toString() const {
	std::stringstream ss;
    ss << "pos = {" << position_[0] << ", " << position_[1] << ", " << position_[2] << "}  "
	   << "focal = {" << focalPoint_[0] << ", " << focalPoint_[1] << ", " << focalPoint_[2] << "}  "
	   << "viewup = {" << viewUp_[0] << ", " << viewUp_[1] << ", " << viewUp_[2] << "}";
	return ss.str();
}

QString CameraInfo::toQString() const { return QString::fromStdString(toString());}

/*
 * arrはGeometryViewerConfig::region()であり、xmin,xmax,ymin,ymax,zmin,zmax
 * szはQVTKOpenGLWidgetのサイズ(縦×横ピクセル)
 */
CameraInfo CameraInfo::getAutoAdjustedCameraInfo(const std::array<double, 6> arr, const QSize &sz) {
	// regionに応じてカメラを近づけるとりあえずZ方向から見るとするので xy方向の広がりから距離をだす。
	double factor1 = 0.5*((arr[1] - arr[0]) + (arr[3] - arr[2]));
	double factor2 = 0.5*(sz.width() + sz.height());
	double dist = factor1/factor2*1e+2  + arr[5]*1.2;
	//mDebug() << "viewArea===" << factor2 << "rendaArea====" << factor1 << "dist=" << dist;
	/*
	 * CameraInfoの9引数は 位置xyz 焦点xyz 上方向xyz
	 *
	 */
	return CameraInfo(std::array<double, 9>{0.5*(arr[0]+arr[1]), 0.5*(arr[2]+arr[3]), dist*10, // カメラ位置
											0, 0, 0,  // 焦点位置
											0, 1, 0   // 画面上に対応するQVTK世界の中での方向ベクトル
											});
}

void CameraInfo::clear()
{
	for(size_t i = 0; i < 3; ++i) {
        position_[i] = 0;
		focalPoint_[i] = 0;
		viewUp_[i] = 0;
    }
}

void CameraInfo::setFocalPoint(double x, double y, double z)
{
    focalPoint_[0] = x;
    focalPoint_[1] = y;
    focalPoint_[2] = z;
}



picojson::value CameraInfo::jsonValue() const
{
    picojson::object obj;
    std::vector<double> posVec{position_[0], position_[1], position_[2]};
    std::vector<double> focalVec{focalPoint_[0], focalPoint_[1], focalPoint_[2]};
    std::vector<double> viewUpVec{viewUp_[0], viewUp_[1], viewUp_[2]};
    obj.insert(std::make_pair(jkey::POSITION, picojson::array(posVec.cbegin(), posVec.cend())));
    obj.insert(std::make_pair(jkey::FOCALPOINT, picojson::array(focalVec.cbegin(), focalVec.cend())));
    obj.insert(std::make_pair(jkey::VIEWUP, picojson::array(viewUpVec.cbegin(), viewUpVec.cend())));
    return picojson::value(obj);
}

CameraInfo CameraInfo::fromJsonObject(const picojson::object &obj)
{
    try {
        CameraInfo cinfo;
        auto posJsonArray = obj.at(jkey::POSITION).get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) cinfo.position_[i] = posJsonArray.at(i).get<double>();
        auto focalJsonArray = obj.at(jkey::FOCALPOINT).get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) cinfo.focalPoint_[i] = focalJsonArray.at(i).get<double>();
        auto viewUpJsonArray = obj.at(jkey::VIEWUP).get<picojson::array>();
        for(size_t i = 0; i < 3; ++i) cinfo.viewUp_[i] = viewUpJsonArray.at(i).get<double>();
        return cinfo;
    } catch (std::out_of_range &oor) {
        (void) oor;
        mWarning() << "CameraInfo: restore from json failed.";
        return CameraInfo();
    }
}


vtkSmartPointer<vtkCamera> CameraInfo::createCamera(const CameraInfo &cinfo)
{
    auto camera = vtkSmartPointer<vtkCamera>::New();
    camera->SetPosition(cinfo.position_.data());
    camera->SetFocalPoint(cinfo.focalPoint_.data());
    camera->SetViewUp(cinfo.viewUp_.data());
	return camera;
}


