/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef XYZMESHTALLYDATA_H
#define XYZMESHTALLYDATA_H

#include <array>
#include <memory>
#include <vector>
#include <string>
#include <map>
#include "abstractmeshfieldvalues.hpp"
#include "meshtallyheader.hpp"

namespace inp{
namespace phits{
    enum class AXISTYPE;
}
}

namespace fd {

// 直交xyzメッシュタリーの結果を格納するクラス。
class XyzMeshTallyData : public AbstractMeshFieldValues {
public:
    static std::shared_ptr<const XyzMeshTallyData> createFromMcnpFile(const std::shared_ptr<const fd::MeshTallyHeader> &header, std::ifstream &ifs, bool withEnergyColumn);
    static std::vector<std::shared_ptr<const AbstractMeshFieldValues> > createDatasetFromPhitsFile(const std::shared_ptr<const fd::MeshTallyHeader> &header, std::ifstream &ifs, inp::phits::AXISTYPE axis);
    static size_t getIndex(const std::shared_ptr<const MeshTallyHeader> &header, size_t xindex, size_t yindex, size_t zindex);

    XyzMeshTallyData(){}
    XyzMeshTallyData(const std::shared_ptr<const MeshTallyHeader>& header, std::vector<double> &data, std::vector<double> &rErrs);

//    const std::vector<double> &xgrid() const {return header_->grids[0];}
//    const std::vector<double> &ygrid() const {return header_->grids[1];}
//    const std::vector<double> &zgrid() const {return header_->grids[2];}
//    const std::vector<double> &data() const {return data_;}
//    const std::vector<double> &rerr() const {return rerrs_;}

    // override fuctions
    double getValue(double x, double y, double z, bool enableInterpolation, bool isLogInterpolation) const override final;
    double getMin() const override final {return minValue_;}
    double getMax() const override final  {return maxValue_;}
    void clear()  override final ;
    std::string info() const  override final ;
    bool valid() const  override final ;

private:
	// grid_[0]がxgrid
    std::shared_ptr<const MeshTallyHeader> header_;
    std::vector<double> data_;
    std::vector<double> rerrs_;
	double maxValue_, minValue_;

	// xyz方向のgrid負側のindex(=メッシュのインデックス)からdata_のindexを取得
	//inline
    size_t getElementIndex(size_t xindex, size_t yindex, size_t zindex) const;
	//inline
	size_t getElementIndex(const std::array<size_t, 3> &indices) const;
};

}


#endif // XYZMESHTALLYDATA_H
