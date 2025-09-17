/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "geometryviewer.hpp"
#include "ui_geometryviewer.h"

#include <QMenu>
#include <QMouseEvent>
#include <QScreen>

#include <QTimer>  // vtk shadow bug回避

#include <vtkProperty.h>
#include <vtkTextProperty.h>
#include <vtkRenderWindow.h>

#include "core/utils/string_utils.hpp"
#include "core/physics/particleexception.hpp"
#include "core/geometry/geometry.hpp"
#include "core/geometry/cell/cell.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/geometryviewer/opacityslider.hpp"

namespace {

const int OVERLAY_FONT_PT = 19;
static constexpr int PT_PER_INCH = 72;

// refPoint_との距離でlessするファンクタ
class PtPtrLess {
	typedef std::unique_ptr<math::Point> PPtr;
public:
	PtPtrLess(const math::Point &ptr): refPoint_(ptr){;}
	bool operator()(const PPtr &p1, const PPtr &p2) {
		return (refPoint_ - *p1.get()).abs() < (refPoint_ - *p2.get()).abs();
	}

private:
	math::Point refPoint_;
};

/*
 * 有効化されている補助平面との交点の内、最も遠いものを返す
 * これは補助平面で領域の画面手前がカットされている場合に
 * ray-tracingを継続する場合につかう。
 */
// cuttingBox考慮版
std::unique_ptr<math::Point>
    getFarestIntersectionWithAuxPlanes(const math::Point &pt,
                                       const CellCutter &cc,
                                       const math::Vector<3> &dir)
{
//    mDebug() << "Enter isInVisibleRegion, pt===" << pt.toString() << "dir===" << dir.toString();
    // 可視化領域内かつ補助平面カットされていないことを確認する。
    std::vector<std::unique_ptr<math::Point>> pts; // 補助平面との交点
    auto planes = cc.xyzPlaneInfo();
    for(size_t i = 0; i < planes.size(); ++i) {
        if(!planes.at(i).visible) continue;  // 有効化されていない補助平面は無視。

        double d = math::dotProd((pt - (planes.at(i).pos*planes.at(i).normal)), planes.at(i).normal);
        // d > 0ならptはnormal側なのでd*cuttingが>0なら、点はカット済みの不可視領域にある。
        if(d*planes.at(i).cutting > 0) {
            // ptが不可視領域でかつplaneとpt,dirが交点を持つ場合
            double dn = math::dotProd(dir, planes.at(i).normal);
            if(std::abs(dn) > math::EPS) {
                double t = (planes.at(i).pos - math::dotProd(pt, planes.at(i).normal))/dn;
                pts.emplace_back(std::make_unique<math::Point>(pt + (t+math::Vector<3>::delta())*dir));
            }
        }
    }

    // Boxがある場合さらに6平面との交点を検討対象に加える。
    if(cc.cuttingBox()) {
        double bd[6];
        cc.cuttingBox()->GetBounds(bd);
        for(size_t i = 0; i < 6; ++i) {
            auto plane = cc.cuttingBoxPlanes().at(i);
            double distance = plane->distanceToPoint(pt);
            // distance が負ならptは法線の反対側にあるので棄却
            if(distance < math::EPS) continue;

            auto np = plane->getIntersection(pt, dir);
            if(!np.isValid()) continue;  //交点なしか後方の場合はinvalid_vectorが返るのでこれは棄却

            // box外の点は除外
            if( (i==0 || i==1) && (np.y() < bd[2] || np.y() > bd[3] || np.z() < bd[4] || np.z() > bd[5]) )continue;
            if( (i==2 || i==3) && (np.x() < bd[0] || np.x() > bd[1] || np.z() < bd[4] || np.z() > bd[5]) )continue;
            if( (i==4 || i==5) && (np.x() < bd[0] || np.x() > bd[1] || np.y() < bd[2] || np.y() > bd[3]) )continue;
            pts.emplace_back(std::make_unique<math::Point>(np));
        }
    }

    if(!pts.empty()) {
        // 最も遠い点を選択
        std::sort(pts.begin(), pts.end(), PtPtrLess(pt));
        return std::move(pts.back());
    } else {
        return std::unique_ptr<math::Point>();
    }
}

/*
 * 点ptが補助平面の可視領域内にあればtrueを返す。
 */
bool isVisiblePoint(const math::Point &pt, const CellCutter &cc)
{
    // 可視化領域内かつ補助平面カットされていないことを確認する。
    if(!cc.enabled()) return true;
    if(cc.cuttingBox()) {
        double bd[6];
        cc.cuttingBox()->GetBounds(bd);
        if((bd[0] < pt.x() && pt.x() < bd[1])
        && (bd[2] < pt.y() && pt.y() < bd[3])
        && (bd[4] < pt.z() && pt.z() < bd[5])) {
            return false;
        }
    }
    for(const auto& plane: cc.xyzPlaneInfo()) {
        if(!plane.visible) continue;  // 有効化されていない補助平面は無視。
        double d = math::dotProd((pt - (plane.pos*plane.normal)), plane.normal);
        // d > 0ならptはnormal側なのでd*cuttingが>0なら、点はカット済みの不可視領域にある。
        if(d*plane.cutting > 0) return false;
    }
    return true;
}

}  // end anonymous namespace




// クリックなどで選択された点を返す。
// 以下のGeometryViewerメンバ変数を使用
// renderer_
// qvtkWidget_
// simulation_
// displayedCellNames_
const geom::Cell* GeometryViewer::getPickedCell(const QPoint &pos)
{
//    mDebug() << "### Enter getPickedCell, pos====" << pos;
	using Vec = math::Vector<3>;
	/*
	 * ev->pos()でQVTKWidget上での相対座標(左上が0,0)を取得可能
	 * 画面の中心位置はCameraInfoなどカメラの位置。
	 * 画面の上側と対応するベクトルもCameraInfoからわかるので
	 * カメラの存在する平面上での座標は取得可能。
	 * これをQVTKWidget上の座標に変換し、クリック点→視点直線とセルの交点を調べれば良い。
	 */

	/*
	 * 方針
	 * 1．マウスクリック点から視錘台のnear面上での座標を求める。
	 * 2. camera-near面上点の延長船上のセル交点を調べる。
	 */
	auto camera = renderer_->GetActiveCamera();
    if(!camera) return nullptr;

    Vec cameraPos, viewUp, focalPos, normal;
	camera->GetPosition(cameraPos.array().data());
	camera->GetViewUp(viewUp.array().data());
	camera->GetFocalPoint(focalPos.array().data());
	camera->GetViewPlaneNormal(normal.array().data());

	double angleR = math::toRadians(0.5*camera->GetViewAngle()); //, dist = camera->GetDistance();
	double dnear, dfar;
	camera->GetClippingRange(dnear, dfar);
    // 視体積が不正な場合、dfar=1.66E+298等が返るのでエラーにする。
    constexpr double MAX_DISTANCE = 1e+100;
//    mDebug() << "dnear, dfar===" << dnear << dfar;
    if(std::abs(dnear) >=  MAX_DISTANCE) {
        mWarning() << "Invalid cliping volume detected. dnear, dfar ===" << dnear << dfar;
        return nullptr;
    }


	//		mDebug() << "camera===" << cameraPos << ", viewUp===" << viewUp << ", Focal===" << focalPos << "planeNormal===" << normal;
	//		mDebug() << "angle(deg)===" << math::toDegrees(angleR) << "dnear, dfocal, dfar ==="<< dnear << dist << dfar;

	auto widgetSize = qvtkWidget_->size();
	double widgetAspect = static_cast<double>(widgetSize.width())/widgetSize.height();

	// hvMousePosをVTK中心を原点とするhv座標系へ移す。ややこしいのでv方向をviewupに合わせる。
	int hpos = pos.x() - 0.5*widgetSize.width();
	int vpos = -1*(pos.y() - 0.5*widgetSize.height());
	//		mDebug() << "mouse clicked widget-centered-hvpos===" << hpos << ", " << vpos;

	// near面への投影 normalは手前を向いているのでマイナスする。
	Vec nearCenter = cameraPos - dnear*normal;


	// 画面水平、垂直に対応したベクトル
	Vec vvec = viewUp.normalized(), hvec = math::crossProd(-normal, viewUp).normalized();
	//		mDebug() << "vvec===" << vvec << "hvec===" << hvec;

	double nearHWidthCm = 2.0*dnear*std::tan(angleR);  // dnear*tan(angle)で中心から画面上までの幅
	//		// near面での画面中央上端位置ベクトルと画面中央右端位置ベクトルはこう表す。
	//		Vec nearTopCenter = nearCenter + nearHWidthCm*vvec, nearCenterRight = nearCenter + 0.5*widgetAspect*nearHWidthCm*hvec;
	//		mDebug() << "nearCenter===" << nearCenter << "nearTopCenter===" << nearTopCenter << "nearCenterRight===" << nearCenterRight;

	math::Point p = nearCenter
			+ hpos*widgetAspect*nearHWidthCm/widgetSize.width()*hvec
			+ vpos*nearHWidthCm/widgetSize.height()*vvec;
	//		mDebug() << "hpos===" << hpos << "aspect===" << widgetAspect << "Hf===" << dnear*std::tan(angleR) << "width===" << widgetSize.width();
	//		mDebug() << "vpos===" << vpos << ", HF===" << dnear*std::tan(angleR) << ", wh===" << widgetSize.height()
	//				 << "y=" << static_cast<double>(vpos)/widgetSize.height()*dnear*std::tan(angleR);
	Vec dir = (p - cameraPos).normalized();
	//mDebug() << "point on the near plane===" << p << "dir===" << dir;



	// 2. 交点を求める
	// 光線上に未定義セルがあると例外発生だからエラーハンドリングをする。
    // 全セル総当たりで交差判定すれば復帰できないこともないがそこまでするひつようもない
//    mDebug() << "Tracing start at p ===" << p.toString() << "dir===" << dir;
	const geom::Cell* cellP = nullptr;
	while(true) {
		// セルを求める
		// ptからdir方向に進んだ時に次にぶつかるセルのスマポを返す。副作用でptは交点+deltaでセル内に入った点まで進む。
		cellP = simulation_->getGeometry()->getNextCell(cellP, dir, &p);
		if(cellP == nullptr) {
			// 交点なしならそれ以上調べても無駄なのでbreak
			break;
		} else if(displayedCellNames_.find(cellP->cellName()) == displayedCellNames_.end()) {
			// 表示中のセルリストに無い(==非表示セル）セルとの交点ならcontinueで続行。その先を調べる。
			continue;
		}

        // ここまでで点Pは可視セルとの交点となっている。あとはそれが補助平面でカットされていない領域内ならOK
//        if(!cellCutter_.enabled() || isVisiblePoint(p, cellCutter_.xyzPlaneInfo())) break;
        if(!cellCutter_.enabled() || isVisiblePoint(p, cellCutter_)) break;

		// 可視領域外だった場合にinterSection(補助平面との交点)が求まっている場合、その点の向こう側クリッピング交点候補
        std::unique_ptr<math::Point> interSection;
//        if(cellCutter_.enabled()) interSection= getFarestIntersectionWithAuxPlanes(p, cellCutter_.xyzPlaneInfo(), dir);
        if(cellCutter_.enabled()) interSection= getFarestIntersectionWithAuxPlanes(p, cellCutter_, dir);

		if(interSection) {
			auto nextCell = geom::Cell::guessCell(simulation_->getGeometry()->cells(), *interSection.get(), false, false);
			if(!nextCell->isUndefined() && displayedCellNames_.find(nextCell->cellName()) != displayedCellNames_.end()) {
				cellP = nextCell.get();
				break;
			}
		}
	}
    return cellP;
}






/*
 * Eventの処理について
 *
 * QVTKWidget上でのマウスイベント(クリック)などは明示的に呼ばなければ
 * 親クラス(GeometryViewer)には伝達されない。
 * はずであるが、QVTKOpenGLWidgetのイベントはvtkRenderWindowInteractorなどで処理されているので、
 * mouseEventを無効化したい場合はvtkRenderWindowInteractorをdisableする、サブクラス化して使う
 * 等の処理が必要になる。
 *
 */

#include <QWidgetAction>
#include <QSlider>
#include <QVBoxLayout>
#include <QLabel>

#include <QDebug>
#include "vtkRenderWindowInteractor.h"
#include "vtkInteractorStyle.h"
void GeometryViewer::handleQVTKMouseEvent(QMouseEvent *ev)
{
	if(!simulation_ || !simulation_->getGeometry()) return; // ジオメトリが読み込まれていないならレイトレーシングしてはならない。


	if(ev->type() == QEvent::MouseButtonPress
			&& ev->button() == Qt::RightButton
            && buttonBar_->isPickerEnabled()) {
    // ####### 右ボタンプレス
        const std::string cellName = this->handleLeftButtonPressed(ev->pos());
        if(cellName.empty()) return;

        // ここまで左クリックと同じ処理
        auto menu = std::make_unique<QMenu>(nullptr);

        // menu->addSection(tr("Cell:") + " " + QString::fromStdString(cellName) + QString("\n")) ;
        // 環境(ex. windows)によってはセクションは描画されないので使用不可↑。
        // https://doc.qt.io/qt-5/qmenu.html#addSection
        // のでaddSectionは使わない。
        // 代わりにActionを使うと、フォーカス時のアクションが紛らわしいのでこれも不可。
        // たるいがQWidgetActionでQLabelあたりを乗せる
        auto titleAction = new QWidgetAction(menu.get());
        auto titleWidget = new QWidget(menu.get());
        auto titleLayout = new QHBoxLayout(titleWidget);
        QLabel *titleLabel = new QLabel(tr("Cell:") + " " + QString::fromStdString(cellName));
        titleLayout->addWidget(titleLabel);
        titleAction->setDefaultWidget(titleWidget);
        menu->addAction(titleAction);
        menu->addSeparator();

        // hiding menu
        auto actHideCell = std::make_unique<QAction>(tr("Hide"));
        connect(actHideCell.get(), &QAction::triggered, this,
            [=](bool){
                 cellPane_->setChecked(cellName, false);  // Removing the check in the cell pane.
                this->updateView(true, false); // updateView without changing drawing region.
            });
        menu->addAction(actHideCell.get());
        // centering menu
        auto actCenterCell = std::make_unique<QAction>(tr("Center"));
        connect(actCenterCell.get(), &QAction::triggered, this,
            [=](bool){
                auto bbCenter = cellObjMap_.at(cellName).bb().center();
                vtkCamera *camera = renderer_->GetActiveCamera();
                camera->SetFocalPoint(bbCenter.x(), bbCenter.y(), bbCenter.z());
                this->updateView(true, false);
            });
        menu->addAction(actCenterCell.get());

        // slider
        auto widgetAction = new QWidgetAction(menu.get());
        auto widget = new QWidget(menu.get());
        auto layout = new QHBoxLayout(widget);
        auto *slider = new OpacitySlider(Qt::Horizontal, widget);
        slider->setValue(cellObjMap_.at(cellName).opacity_*slider->maximum());
        auto colorUpdateFunc = [=](){
            CellObject &cobj = cellObjMap_.at(cellName);
            int oldValue = std::round(cobj.opacity_*slider->maximum());
            if(oldValue != slider->value()) {
                cobj.opacity_ = static_cast<float>(slider->value())/slider->maximum();
                updateCellsColor(std::set<std::string>{cellName});
            }
        };
        connect(slider, &OpacitySlider::sliderReleased, this, colorUpdateFunc);
        connect(slider, &OpacitySlider::cursorJumpEnded, this, colorUpdateFunc);
        QLabel *label = new QLabel(tr("Opacity"));
        layout->addWidget(label);
        layout->addWidget(slider);
        widgetAction->setDefaultWidget(widget);
        menu->addAction(widgetAction);

        // メニュー可視化
        menu->exec(ev->globalPos());
        if(!selectedActors_.empty()){
            wireframingSelectedActors(false); // ワイアフレーム表示終了
            qvtkWidget_->customRender();
            // 右クリックからのセル消去時にはinteractorを止めないと、QVTKOpenGLWidgetの右クリック操作が始まってしまう。
            qvtkWidget_->customGetInteractor()->Disable();
        }





	} else if(ev->type() == QEvent::MouseButtonPress
			  && ev->button() == Qt::LeftButton
              && this->buttonBar_->isPickerEnabled()) {
    // ########### 左ボタンプレス

        this->handleLeftButtonPressed(ev->pos());



	} else 	if(ev->type() == QEvent::MouseButtonRelease && ev->button() == Qt::LeftButton) {
    // #######  左ボタンリリース
        wireframingSelectedActors(false);

        qvtkWidget_->customRender();


    }
}


void GeometryViewer::showText(const std::string &text, const img::Color &color)
{
    if(textActor_) renderer_->RemoveActor2D(textActor_);
    textActor_ = vtkSmartPointer<vtkTextActor>::New();
    textActor_->SetInput(text.c_str());
    textActor_->SetPosition2 (20,40);
    textActor_->GetTextProperty()->SetFontSize(guiConfig_->infoFontSize);
    textActor_->GetTextProperty()->SetColor(color.rf(), color.gf(), color.bf());
    renderer_->AddActor2D (textActor_);
}

std::string GeometryViewer::createCellInformation(const geom::Cell *cellP, int viewWidth)
{
    std::string retStr = cellP->polynomialString();
    // 1pt = 1.0/72 inch
    static const double dpi = QApplication::screens().at(0)->logicalDotsPerInch();
    int charWidth = static_cast<double>(OVERLAY_FONT_PT)/PT_PER_INCH*dpi;
    size_t numCharPerLine = 2.0*viewWidth/charWidth;  // proportionalなら1.5倍位行けるはず。
    // numCharPerLineごとに\nを挿入する。どうせなら少し賢く空白で改行する
    size_t numLines = retStr.size()/numCharPerLine;
    for(size_t i = 0; i < numLines; ++i) {
        std::string::size_type pos = (i+1)*numCharPerLine + i;
        while(pos < retStr.size() && retStr.at(pos) != ' ') {
            //if(pos >= retStr.size()) break;
            ++pos;
        }
        if(pos < retStr.size()) {
            retStr.insert(pos, "\n");
        }
    }

    return  std::string("Name: ") + cellP->cellName() + "\n"
            + "Material: " + cellP->cellMaterialName() + ", density(g/cc) = " + std::to_string(cellP->density()) + "\n"
            + retStr;
}



std::string GeometryViewer::handleLeftButtonPressed(const QPoint &pos)
{
    // ビューで左クリックしたらとりあえずセルツリーの選択は解除してワイアフレームも解除する。
    this->cellPane_->clearSelection();
    wireframingSelectedActors(false);

    const geom::Cell* cellP = nullptr;
    bool isUndefinedCell = false;
    std::string text;  // QVTKWidget内に表示する情報
    try{
        cellP = getPickedCell(pos);
    } catch (phys::InvalidSource &is) {
        // クリックした点が未定義領域の場合
        text = "Clicked position is in the undefined region.\n";
        text += "position = " + is.position().toString();
        text += " direction = " + is.direction().toString();
        mWarning() << text;
        isUndefinedCell = true;
    } catch (phys::ParticleException &pe) {
        // 粒子追跡中に未定義領域に遭遇した場合
        // messageboxを出すとmouseReleaseイベントがmessageboxへ行ってしまって、
        // qvtkwidget上でのmouseReleaseイベントが発生しなくなり、回転モードを解除できなくなる。よって採用しない。
        text = "Undefined region exists between clicked position and the cells\n";
        text += "position = " + pe.position().toString();
        text += " direction = " + pe.direction().toString();
        mWarning() << text;
        isUndefinedCell = true;
        // 未定義セルに遭遇した場合でもその情報を表示するので、ここではリターンしない。
    }



    /*
     * cellPの値がnullptrになるのは、交差セルなしの場合と不定義領域の場合と２通りあるので
     * isUndefinedCellフラグで区別している。
     */

    if(!isUndefinedCell) {
        if(!cellP) {
            // 交差しているセルがない場合はテキストを削除してそのままリターン
            if(textActor_) renderer_->RemoveActor2D(textActor_);
#ifdef WORKAROUND_VTKBUG5057
            // ここでのRender()呼び出しは本来不要だがvtkバグ回避には必要になる
            qvtkWidget_->customRender();
#endif
            return "";
        } else {
            // 正常にセルが選択された場合。
            text = createCellInformation(cellP, qvtkWidget_->size().width());
            text = utils::trimTextToMaxNewlines(text, guiConfig_->maxInfoLines, OMITTED_TEXT);
            // 選択セルはワイアフレーム化する。
            // ここで物理モデルがundefセルを返すのにcellObjMapにundefセルが描画失敗で登録されていない場合がある。
            selectedActors_.clear();
            auto itr = cellObjMap_.find(cellP->cellName());
            if(itr != cellObjMap_.end()) selectedActors_.emplace_back(itr->second.actor_);
            wireframingSelectedActors(true);
        }
    }

    // セル情報をqvtkOpenGLwidgetにオーバーレイして表示する。
    static const img::Color RED(230, 0, 0);
    img::Color col = isUndefinedCell ? RED : img::Color::complementWB(guiConfig_->bgColor3D);
    this->showText(text, col);

    qvtkWidget_->customRender();


    // 未定義セルが選択された場合 isUndefined == trueなので、
    // ここでcellPがnullptrの可能性は残る。
    return cellP ? cellP->cellName() : "";
}





void GeometryViewer::wireframingSelectedActors(bool on)
{
    for(auto &actor: selectedActors_) {
        if(on) {
            if(actor) actor->GetProperty()->SetRepresentationToWireframe();
        } else {
            if(actor) actor->GetProperty()->SetRepresentationToSurface();
        }
    }
}









