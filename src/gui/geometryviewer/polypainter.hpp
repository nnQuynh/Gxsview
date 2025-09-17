/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef POLYPAINTER_HPP
#define POLYPAINTER_HPP

#include <atomic>
#include <exception>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include <vtkActor.h>
#include <vtkCellData.h>
#include <vtkFloatArray.h>
#include <vtkIdList.h>
#include <vtkLookupTable.h>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>

#include "gui/geometryviewer/cellobject.hpp"
#include "core/fielddata/fieldcolordata.hpp"
#include "core/fielddata/xyzmeshtallydata.hpp"
#include "core/image/cellcolorpalette.hpp"
#include "core/utils/progress_utils.hpp"
#include "core/utils/workerinterface.hpp"

namespace gconf{
struct GuiConfig;
}
struct OperationInfo;  // 先行宣言


template<>
struct WorkerTypeTraits<class PolyPainter> {
    // セル名, vtkActor, refサンプル点数, 実サンプル点数, のタプルをvectorに保存
  typedef std::vector<std::tuple<std::string, vtkSmartPointer<vtkActor>, int, int, long>> result_type;
};

class PolyPainter : public WorkerInterface<PolyPainter>
{
public:
	// return_typeは更新したセル名のvector
	typedef WorkerTypeTraits<PolyPainter>::result_type result_type;

	// tupleはセル名、plydata, refサンプル点数、実サンプル点数
    PolyPainter(const std::vector<std::tuple<std::string, vtkSmartPointer<vtkPolyData>, int, int, long>> &polyDataTuples,
				const std::unordered_map<std::string, CellObject> *cellObjMap,
				const img::CellColorPalette &palette,
				const std::shared_ptr<const fd::FieldColorData> &fcData,
                const vtkSmartPointer<vtkLookupTable> &lookupTable,
                const gconf::GuiConfig *gconf
				)
		: polyDataTuples_(polyDataTuples),
          cellObjMap_(cellObjMap),
        palette_(palette), gconf_(gconf),
        fcData_(fcData), lookupTable_(lookupTable)
    {
        lookupTable_->SetNanColor(1.0, 1.0, 1.0, 1.0);
    }
	void impl_operation(size_t i, int threadNumber, result_type *thisThreadResult);

	static OperationInfo info();
	static result_type collect(std::vector<result_type> *resultVec);

private:
	// 生成済みポリゴンデータ
    std::vector<std::tuple<std::string, vtkSmartPointer<vtkPolyData>, int, int, long>> polyDataTuples_;
	// actorマップ
	const std::unordered_map<std::string, CellObject> *cellObjMap_;

	// 着色用パレット(スカラデータが無い場合はこちらが適用される)
	const img::CellColorPalette &palette_;

    // 光源データ、密度で色変えする場合のデータはguiConfigから取得する
    const gconf::GuiConfig *gconf_;

    // field valueで着色する場合のスカラデータ
	const std::shared_ptr<const fd::FieldColorData> fcData_;
	const vtkSmartPointer<vtkLookupTable> &lookupTable_;

};

#endif // POLYPAINTER_HPP
