/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CAMERAINFO_HPP
#define CAMERAINFO_HPP

#include <array>
#include <sstream>
#include <QSize>
#include <QString>
#include <vtkCamera.h>
#include "component/picojson/picojson.h"

class CameraInfo {
#ifdef ENABLE_TCP
    friend class CommandExecutor;
#endif
public:
    struct jkey {
        static constexpr char CAMERAINFO[] = "camerainfo";
        static constexpr char POSITION[] = "position";
        static constexpr char FOCALPOINT[] = "focalPoint";
        static constexpr char VIEWUP[] = "viewUp";
    };

    CameraInfo(){;}
    CameraInfo(const std::array<double, 9>& arr);

    std::string toString() const;
    QString toQString() const;
    void clear();
    void setFocalPoint(double x, double y, double z);
    void setFocalPoint(const std::array<double,3> &arr) {for(size_t i = 0; i < arr.size(); ++i) focalPoint_[i] = arr[i];}
    void setPosition(const std::array<double,3> &arr) {for(size_t i = 0; i < arr.size(); ++i) position_[i] = arr[i];}
    void setViewUp(const std::array<double,3> &arr) {for(size_t i = 0; i < arr.size(); ++i) viewUp_[i] = arr[i];}
    picojson::value  jsonValue() const;

    const std::array<double, 3> &position() const {return position_;}
    const std::array<double, 3> &focalPoint() const {return focalPoint_;}
    const std::array<double, 3> &viewUp() const {return viewUp_;}

    double posX () const {return position_[0];}
    double posY () const {return position_[1];}
    double posZ() const {return position_[2];}
    double focalX() const {return focalPoint_[0];}
    double focalY() const {return focalPoint_[1];}
    double focalZ() const {return focalPoint_[2];}
    double upX() const {return viewUp_[0];}
    double upY() const {return viewUp_[1];}
    double upZ() const {return viewUp_[2];}

private:
    std::array<double, 3> position_;
    std::array<double, 3> focalPoint_;  // 焦点
    std::array<double, 3> viewUp_;      // 画面上側方向を示すベクトル





//static
public:
    static CameraInfo fromJsonObject(const picojson::object &obj);

	static vtkSmartPointer<vtkCamera> createCamera(const CameraInfo &cinfo);
	static CameraInfo fromCamera(vtkCamera *const camera);
    static void setToCamera(const CameraInfo &cinfo, vtkCamera* camera);  // set to vtkCamera from cinfo
	// 視野と物体から適当なサイズの初期カメラを生成する。
	static CameraInfo getAutoAdjustedCameraInfo(const std::array<double, 6> arr, const QSize &sz);


};


#endif // CAMERAINFO_HPP
