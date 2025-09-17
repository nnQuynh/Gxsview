/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef COLORPANE_HPP
#define COLORPANE_HPP

#include <functional>
#include <map>
#include <memory>
#include <vector>
#include "core/filesystem_mod.hpp"
#include <QFont>
#include <QString>
#include <QWidget>

#include <vtkRenderer.h>
#include <vtkScalarBarActor.h>
#include <vtkLookupTable.h>
#include <vtkSmartPointer.h>

#include "core/fielddata/meshtallydata.hpp"
#include "core/utils/string_utils.hpp"

namespace fd{
struct FieldColorData;
class AbstractMeshFieldValues;

}


namespace Ui {
class ColorPane;
}





class ColorPane : public QWidget
{
	Q_OBJECT
public:
	explicit ColorPane(QWidget *parent = 0);
	~ColorPane();
    std::shared_ptr<const fd::AbstractMeshFieldValues> meshData() const;
    QString scalarBarTitle() const;
    int numTics() const;
    bool useFieldDataChecked() const;
    bool isScalarBarEnabled() const;
	bool isChanged() const {return changed_;}
	// FieldColorData::validはなくす。存在する限りvalid。存在しなければスマポが未割り当て
	std::shared_ptr<const fd::FieldColorData>  fieldColorData() const;
	void updateChangedState(bool state);
    vtkSmartPointer<vtkScalarBarActor> scalarBarActor() {scalarBar_->SetLookupTable(lookupTable_);return scalarBar_;}
    vtkSmartPointer<vtkLookupTable> lookupTable() {return lookupTable_;}
	bool updateScalarBar(vtkSmartPointer<vtkRenderer> renderer);
	void retranslate();
    void updateFont(const QFont &uiFont, const QFont &edFont);
public slots:
	void clear();

signals:
	void requestShowLegend(bool);

private:
	Ui::ColorPane *ui;
	// セルの再描画をすべきかどうかの判定に色設定が変更されているかを用いる。
	// とりあえず何か変更したらtrueにする。(すぐに戻しても。)
	bool changed_;

    std::shared_ptr<const std::filesystem::path> currentDataAbsPath_;
    // meshtally 情報はとりあえず全部保持する。
    // タリー名をキーとしたメッシュタリーデータのマップ
    fd::MeshTallyData::MeshTallyMapType meshTallyMap_;
    std::shared_ptr<const fd::MeshTallyData> currentTallyData_;

    // フラックス色表示のときの凡例
    vtkSmartPointer<vtkScalarBarActor> scalarBar_;
    vtkSmartPointer<vtkLookupTable> lookupTable_;

    std::vector<QWidget*> uiWidgets_;
    std::vector<QWidget*> edWidgets_;

	void enableWidgets(bool flag);
    void updateColorLookupTable();


private slots:
	void selectFile();
	void setChanged();
    void changeMinColor();
    void changeMaxColor();
    void changeCurrentTallyData(const std::shared_ptr<const fd::MeshTallyData> talData);

};

#endif // COLORPANE_HPP
