/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "polypainter.hpp"

#include <QObject>

#include <vtkLookupTable.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkScalarsToColors.h>


#include "core/utils/progress_utils.hpp"
#include "gui/config/guiconfig.hpp"

namespace {
constexpr double MIN_DOUBLE = std::numeric_limits<double>::min()*100;
constexpr double MAX_SAT_FACTOR = 1;
constexpr double MIN_SAT_FACTOR = 0.3;
constexpr double MAX_VAL_FACTOR = 1;
constexpr double MIN_VAL_FACTOR = 0.3;

constexpr double INV255 = 1.0/255;
}

/*
 * Actorの更新と着色を行う。
 * polyDataTuplesに（名前が）含まれているセルは全て着色対象。
 * 前回の着色方法を保持していないので、現状似合うようにmapperは全てnewで新規作成する。
 */
void PolyPainter::impl_operation(size_t i, int threadNumber, PolyPainter::result_type *thisThreadResult)
{
	(void) threadNumber;
    //auto tID = std::this_thread::get_id();


//	// Debug用
//	if (i >= polyDataTuples_.size()) {
//		mDebug() << "index ===" << i << "is out of range for polyDataTuples_, size===" << polyDataTuples_.size() << "tID===" << tID;
//	}
	const std::string &cellName = std::get<0>(polyDataTuples_.at(i));
	vtkSmartPointer<vtkPolyData> &polyData = std::get<1>(polyDataTuples_.at(i));


	// ポリゴンデータが未更新ならpolyDataはnullptrであることに注意。

	// 着色用fielddataを作成
	if(fcData_ && polyData != nullptr) {
		size_t numPolys = polyData->GetNumberOfPolys();
		auto  scalars = vtkSmartPointer<vtkFloatArray>::New();
		scalars->SetNumberOfValues(numPolys);
        scalars->SetName(fd::FieldColorData::FIELD_NAME);
		polyData->GetPolys()->InitTraversal();
		auto idList = vtkSmartPointer<vtkIdList>::New();
		double *center;
		double x, y, z, factor;
		vtkIdType cellId;
		while(polyData->GetPolys()->GetNextCell(idList)) {
			x = 0; y = 0; z = 0;
			factor = 1.0/idList->GetNumberOfIds();
			// idListにはセル(三角形ポリゴン)の頂点IDが入っている。のでそこから座標を取得する。
			for(vtkIdType i = 0; i < idList->GetNumberOfIds(); ++i) {
				center = polyData->GetPoint(idList->GetId(i));
				x += center[0];
				y += center[1];
				z += center[2];
			}
			x *= factor;
			y *= factor;
			z *= factor;
			cellId = polyData->GetPolys()->GetTraversalLocation(idList->GetNumberOfIds());
            // ポリゴン中心のxyz位置がわかったのでその位置でのfieldデータを取得する。
//            double val = fcData_->meshData_->getValue(x, y, z, fcData_->interpolation_, fcData_->isLog_, fcData_->useMinvalue_);
            double val = fcData_->meshData_->getValue(x, y, z, fcData_->interpolation_, fcData_->isLog_);


            // valが0あるいはnumeric_limits<double>::quiet_NaN()の場合データ欠落なのでどうするか？
            if(std::abs(val) < MIN_DOUBLE || std::isnan(val)) {
                if(fcData_->useMinvalue_) {
                    val = fcData_->meshData_->getMin();
                    if(fcData_->isLog_) val = std::log10(val);
                } else {
                    val = std::numeric_limits<double>::quiet_NaN();
                }
            } else {
                if(fcData_->isLog_) val = std::log10(val);
            }




            // If "val" is Nan the polygon is drawn with white.
            // Therefore, if "use min value if absent" is false, set Nan to "val" in Meshdata::getValue.
			scalars->SetValue(cellId/4, val);
            // ここでlookupTableをセットしてもポリゴン描画には使われないが、
            // PLY形式でエクスポートする時に使いやすくするためにセットしておく
            scalars->SetLookupTable(lookupTable_);
		}
		polyData->GetCellData()->SetScalars(scalars);  // これでfieldデータのセット完了
	}

	vtkSmartPointer<vtkActor> targetActor = nullptr;
	auto it0 = cellObjMap_->find(cellName);
//	if(polyData == nullptr && actorMap_->find(cellName) != actorMap_->end()) {
	if(polyData == nullptr && it0 != cellObjMap_->end() && it0->second.actor_ != nullptr) {
		// ポリゴンデータを更新しておらず、actorMapにエントリがある場合はそれを使う
		targetActor = it0->second.actor_;
	} else {
		targetActor = vtkSmartPointer<vtkActor>::New();
	}

	// 前回の着色モード(単色 or fielddata)は記憶されていないのでmapperは毎回更新する。
	auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapper->SetInputData(polyData);
	if(fcData_) {
		mapper->ScalarVisibilityOn();
        mapper->SetLookupTable(lookupTable_);
		mapper->SetScalarModeToUseCellData(); // スカラーモードの選択
		mapper->SetColorModeToMapScalars();  // カラーモードの選択。 lookupテーブルを参照する。
        auto rang = mapper->GetLookupTable()->GetRange();
        // 一見意味がなさそうだが、明示的にsetScalarRangeを呼ばないとレンジはセットされない。(lookuptableがセット済みでも)
        mapper->SetScalarRange(rang[0], rang[1]);
    } else {
        // ソリッド着色を選択した場合はpolydataのスカラー値は削除する。
        if(polyData && polyData->GetCellData()) {
            polyData->GetCellData()->SetScalars(nullptr);
        }
    }
	targetActor->SetMapper(mapper);

    // NOTE Painting Actor(PolyData) here.
    // If ScalarVisibility is on, this painting process is ignored.
    // So in case fcData_ == false, mapper->ScalarVisibilityOff(); is requrired.
    if(!fcData_ && targetActor != nullptr) {
        targetActor->GetMapper()->ScalarVisibilityOff();
        auto colorPtr = palette_.colorByMatName(it0->second.cell()->cellMaterialName());
        const std::pair<double, double> &densRange = palette_.colorMap().at(it0->second.cell()->cellMaterialName()).densRange();
        auto colorChangeRatio = gconf_->cuiConfig.colorChangingRatio;
        if(std::abs(colorChangeRatio) > 1 || densRange.second <= densRange.first) {
//            mDebug() << "Do not change color cell === " << cellName << "absColorRatio===" << std::abs(colorChangeRatio_) << "min, max===" << densRange.first << densRange.second;
            targetActor->GetProperty()->SetColor(colorPtr->rf(), colorPtr->gf(), colorPtr->bf());
        } else {
            /*
             * Change color depending on its density.
             * 1. Get hsv values,
             * 2. Modify Hue, and
             * 3. Convert to rgb.
             */
            auto colorArray = img::Color::rgbFTohsvF(colorPtr->rf(), colorPtr->gf(), colorPtr->bf());
            double density = it0->second.cell()->density();
            /*
             *  if density == densRange->second   ----> factor = MAX_HUE_FACTOR(==1)
             *  if density == densRange->first    ----> factor = MIN_HUE_FACTOR
             *  In other case, interpolated.
             */
            double wcoeff = 1.0/((densRange.second - densRange.first));
            if(colorChangeRatio < 0) {
                // 彩度saturation mode. Decreasing saturation.
                double factor = wcoeff*((1+colorChangeRatio)*(densRange.second - density) + 1*(density - densRange.first));
//                mDebug() << "change cell color cellname===" << cellName <<   " colorchangeratio, density, factor===" << colorChangeRatio_ <<  density << factor;
                colorArray[1] *= factor;
//                colorArray[2] /= (factor);
            } else if(colorChangeRatio > 0) {
                // 明度value mode. Decreasing value.
                double factor = wcoeff*(1*(densRange.second - density) + (1-colorChangeRatio)*(density - densRange.first));
                colorArray[2] *= factor;
            }
            colorArray = img::Color::hsvFToRgbF(colorArray[0], colorArray[1], colorArray[2]);
            targetActor->GetProperty()->SetColor(colorArray[0], colorArray[1], colorArray[2]);
        }
        targetActor->GetProperty()->SetOpacity(it0->second.opacity_*static_cast<double>(colorPtr->a)/255.0);
	}

    // ambient light(環境光)のデフォルトは０, diffuseは１
//    targetActor->GetProperty()->SetMetallic(1.0);
//    targetActor->GetProperty()->SetRoughness(0);
//    targetActor->GetProperty()->SetSpecular(1);  // 反射光

    targetActor->GetProperty()->SetDiffuse(gconf_->diffuseLightIntensity*INV255);
    targetActor->GetProperty()->SetAmbient(gconf_->ambientLightIntensity*INV255);


	int numRefPoints = std::get<2>(polyDataTuples_.at(i));
	int numRealPoints = std::get<3>(polyDataTuples_.at(i));
    long dataSizeKB = std::get<4>(polyDataTuples_.at(i));
    thisThreadResult->emplace_back(
                std::make_tuple(cellName, targetActor, numRefPoints, numRealPoints, dataSizeKB));

}

OperationInfo PolyPainter::info()
{
    std::string title = QObject::tr("Progress polygon painting").toStdString();
	std::string operatingText = QObject::tr("Updating polygon color ").toStdString();
	std::string cancelingText = QObject::tr("Waiting for the subthreads to finish").toStdString();
	std::string cbuttonLabel = QObject::tr("Cancel").toStdString();
	return OperationInfo(title, operatingText, cancelingText, cbuttonLabel);
}

PolyPainter::result_type PolyPainter::collect(std::vector<PolyPainter::result_type> *resultVec)
{
	return collectVector<PolyPainter::result_type>(resultVec);
}
