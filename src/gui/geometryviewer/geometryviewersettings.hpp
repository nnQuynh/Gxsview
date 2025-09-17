/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GEOMETRYVIEWERSETTINGS_HPP
#define GEOMETRYVIEWERSETTINGS_HPP

#include <array>

#include <QFont>
#include <vtkImplicitFunction.h>
#include <vtkSmartPointer.h>
#include <vtkActor.h>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/nvector.hpp"
#include "component/picojson/picojson.h"
#include "gui/geometryviewer/polydataalgo.hpp"




class GeometryViewerSettings
{
friend 	bool operator==(const GeometryViewerSettings &c1, const GeometryViewerSettings &c2);
friend 	bool operator!=(const GeometryViewerSettings &c1, const GeometryViewerSettings &c2);

static constexpr double DEFAULT_NUM_PTS_CELL = 50000;
static constexpr double DEFAULT_SMOOTHING_FACTOR = 0.4;
static constexpr double DEFAULT_MEMORY_SAFETY_FACTOR = 90;


public:
    struct jkey {
        static constexpr char GEOMETRYVIEWERSETTINGS[] = "geomviewerSettings";
        static constexpr char NUMPOINTS[] = "numPoints";
        static constexpr char REGION[] = "region";
        static constexpr char SMOOTHINGFACTOR[] = "smoothingFactor";
        static constexpr char MEMSAFETYFACTOR[] = "memSafetyFactor";
        static constexpr char POLYDATAALGO[] = "polyDataAlgo";
        static constexpr char LATTICERESOFACTOR[] = "latticeResolutionFactor";

    };

    GeometryViewerSettings()
        : numPoints_(DEFAULT_NUM_PTS_CELL),
          region_(std::array<double, 6>{0, 0, 0, 0, 0, 0}),
          smoothingFactor_(DEFAULT_SMOOTHING_FACTOR),
          memorySafetyFactor_(DEFAULT_MEMORY_SAFETY_FACTOR),
          polyDataAlgo_(PolyDataAlgo::Auto),
          latticeResolutionFactor_(1.0)
    {;}
    GeometryViewerSettings(size_t pts,
                           const std::array<double, 6> region,
                           double smoothFactor,
                           int memoryFactor,
                           PolyDataAlgo pdalgo,
                           double latticeResoFactor)
        :numPoints_(pts), region_(region),
          smoothingFactor_(smoothFactor), memorySafetyFactor_(memoryFactor), polyDataAlgo_(pdalgo),
          latticeResolutionFactor_(latticeResoFactor)
    {;}

    void clear();
	size_t numPoints() const {return numPoints_;}
	const std::array<double, 6> &region() const {return region_;}
    double smoothingFactor() const {return smoothingFactor_;}
	int memoryUsagePercentLimit() const {return memorySafetyFactor_;}
    PolyDataAlgo polyDataAlgo() const {return polyDataAlgo_;}
    double latticeResolutionFactor() const {return latticeResolutionFactor_;}
	// 補助平面以外で変更点がある場合trueを返す。
    bool hasChangedExceptAuxPlanes(const GeometryViewerSettings &gconf) const;

    // Save as JSON and restore from JSON
    picojson::value json() const;
    static GeometryViewerSettings fromJson(const picojson::value &val);

private:
	// セルあたりのサンプリング点数
	size_t numPoints_;
	// 描画領域(xmin, xmax, ymin, ymax ...
	std::array<double, 6> region_;
	// 体積の大きいセルはpow(vol, smoothingFactor_)で点数を増やす。
	double smoothingFactor_;
	// メモリ安全係数(0-100）。メモリ確保の限界をメモリ空き容量×この係数%分だけにする。
	int memorySafetyFactor_;
    // ポリゴン構築アルゴリズム
    PolyDataAlgo polyDataAlgo_;
    // lattice要素描画時に解像度を落とす因子(0,1]
    double latticeResolutionFactor_;


};

bool operator==(const GeometryViewerSettings &c1, const GeometryViewerSettings &c2);
bool operator!=(const GeometryViewerSettings &c1, const GeometryViewerSettings &c2);

#endif // GEOMETRYVIEWERSETTINGS_HPP
