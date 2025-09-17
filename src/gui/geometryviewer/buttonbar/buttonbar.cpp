/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "buttonbar.hpp"
#include "ui_buttonbar.h"

#include <array>
#include <memory>
#include <QRawFont>
#include <QTimer>
#include <QToolButton>

#include <vtkLight.h>
#include <vtkLightCollection.h>
#include <vtkSphereSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkTextProperty.h>

#include "core/geometry/cell/cellname_utils.hpp"
#include "core/image/cellcolorpalette.hpp"
#include "core/math/nmatrix.hpp"
#include "core/reserved.hpp"
#include "core/simulation.hpp"
#include "core/utils/message.hpp"
#include "gui/geometryviewer/buttonbar/camera/cameradialog.hpp"
#include "gui/geometryviewer/buttonbar/marker/markerdialog.hpp"
#include "gui/geometryviewer/buttonbar/overlap/overlapdialog.hpp"
#include "gui/geometryviewer/buttonbar/cutcell/cutcellsdialog.hpp"
#include "gui/geometryviewer/camerainfo.hpp"
#include "gui/geometryviewer/cellcutter.hpp"
#include "gui/geometryviewer/cellpane/cellpane.hpp"
#include "gui/geometryviewer/cellobject.hpp"
#include "gui/geometryviewer/customqvtkwidget.hpp"
#include "gui/geometryviewer/lightinfo.hpp"
#include "gui/geometryviewer/geometryviewersettings.hpp"
#include "gui/geometryviewer/settingpane/settingpane.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/settings.hpp"
#include "gui/utils/guiutils.hpp"
#include "gui/utils/font_utils.hpp"
#include "gui/subdialog/messagebox.hpp"

// camera shadow
#include <vtkActor2DCollection.h>
#include <vtkShadowMapPass.h>
#include <vtkShadowMapBakerPass.h>
#include <vtkSequencePass.h>
#include <vtkRenderPassCollection.h>
#include <vtkCameraPass.h>
#include <vtkOpenGLRenderer.h>


namespace {

//const double OFFSET_FACTOR = 1.01;  // 陰関数サンプリングレンジはboundinbboxより少し大きくする
CameraInfo CAMERA_INFO_XY = CameraInfo(std::array<double, 9>{   0,    0,   150,  0, 0, 0,  0, 1, 0});
CameraInfo CAMERA_INFO_XZ = CameraInfo(std::array<double, 9>{   0, -150,     0,  0, 0, 0,  0, 0, 1});
CameraInfo CAMERA_INFO_YX = CameraInfo(std::array<double, 9>{   0,    0,  -150,  0, 0, 0,  1, 0, 0});
CameraInfo CAMERA_INFO_YZ = CameraInfo(std::array<double, 9>{ 150,    0,     0,  0, 0, 0,  0, 0, 1});
CameraInfo CAMERA_INFO_ZX = CameraInfo(std::array<double, 9>{   0,  150,     0,  0, 0, 0,  1, 0, 0});
CameraInfo CAMERA_INFO_ZY = CameraInfo(std::array<double, 9>{-150,    0,     0,  0, 0, 0,  0, 1, 0});

constexpr int MATERIAL_LEGENT_FONT_PT = 25;
}  // end anonymous namespace

//ButtonBar::ButtonBar(vtkSmartPointer<vtkRenderer> renderer, CustomQVTKWidget *qvtkWidget, const GuiConfig *guiConfig, QWidget *parent) :
//    QWidget(parent), ui(new Ui::ButtonBar), renderer_(renderer), qvtkWidget_(qvtkWidget), guiConfig_(guiConfig)
ButtonBar::ButtonBar(vtkSmartPointer<vtkRenderer> renderer,
                     CustomQVTKWidget *qvtkWidget,
                     const gconf::GuiConfig *guiConfig,
                     std::shared_ptr<const Simulation> *simulation,
                     SettingPane *settingPane,
                     CellPane *cellPane,
                     std::unordered_map<std::string, CellObject> *cellObjMap,
                     GeometryViewerSettings *geomSettings,
                     CellCutter *cellCutter,
                     QWidget *parent)
    : QWidget(parent), ui(new Ui::ButtonBar), renderer_(renderer), qvtkWidget_(qvtkWidget), guiConfig_(guiConfig),
      simulation_(simulation), settingPane_(settingPane), cellPane_(cellPane), cellObjMap_(cellObjMap),
      geomSettings_(geomSettings), cellCutter_(cellCutter)

{
    ui->setupUi(this);


    // カメラボタン類のサイズ調整
    auto referenceIconSize = ui->buttonCameraXy->size();
    auto sideLength = 0.9*std::min(referenceIconSize.width(), referenceIconSize.height());
    referenceIconSize = QSize(sideLength, sideLength);
    ui->buttonEnableAutoStateSave->setIconSize(referenceIconSize);
    ui->buttonCutCell->setIconSize(referenceIconSize);
    ui->buttonCameraXy->setIconSize(referenceIconSize);
    ui->buttonCameraXz->setIconSize(referenceIconSize);
    ui->buttonCameraYx->setIconSize(referenceIconSize);
    ui->buttonCameraYz->setIconSize(referenceIconSize);
    ui->buttonCameraZx->setIconSize(referenceIconSize);
    ui->buttonCameraZy->setIconSize(referenceIconSize);
    ui->buttonRotateHorizontally->setIconSize(referenceIconSize);
    ui->buttonRotateVertically->setIconSize(referenceIconSize);
    ui->buttonShowGrid->setIconSize(referenceIconSize);
    ui->buttonShowArrows->setIconSize(referenceIconSize);
    ui->buttonEnableCellPicker->setIconSize(referenceIconSize);
    ui->buttonEnableLegend->setIconSize(referenceIconSize);
    ui->buttonCameraInfo->setIconSize(referenceIconSize);
    ui->buttonMarkers->setIconSize(referenceIconSize);
    ui->buttonOverlap->setIconSize(referenceIconSize);
    ui->buttonOverlap->setCheckable(false);

    connect(qvtkWidget_, &CustomQVTKWidget::resized, this, &ButtonBar::updateMaterialLegendPosition);
    connect(ui->buttonShowArrows, &QToolButton::clicked, this, &ButtonBar::requestShowArrows);
    connect(ui->buttonShowGrid, &QToolButton::clicked, this, [=](bool buttonChecked){
#ifdef WORKAROUND_VTKBUG_CUBEAXES_SEGV_WITH_SHADOW
        if(buttonChecked) {
            auto linfo = LightInfo::fromRenderer(renderer_);
            if(linfo.shadowEnabled()) {
                GMessageBox::warning(this, tr("The grid axes are not displayed because the shadowing are enabled."));
                ui->buttonShowGrid->setChecked(false);
                return;
            }
        }
#endif
        emit requestShowGrid(buttonChecked);
    });
    connect(ui->buttonEnableLegend, &QToolButton::clicked, this, [=](bool buttonChecked){
#ifdef WORKAROUND_VTKBUG_CUBEAXES_SEGV_WITH_SHADOW
        if(buttonChecked) {
            auto linfo = LightInfo::fromRenderer(renderer_);
            if(linfo.shadowEnabled()) {
                GMessageBox::warning(this, tr("The material legends are not displayed because the shadowing are enabled."));
                ui->buttonEnableLegend->setChecked(false);
                return;
            }
        }
#endif
        showMaterialLegend(buttonChecked);
    });
    connect(ui->buttonEnableCellPicker, &QToolButton::clicked, this, &ButtonBar::requestEnableCellPicker);
    connect(ui->buttonEnableAutoStateSave, &QToolButton::clicked, this, &ButtonBar::requestEnableAutoStateSave);
    connect(ui->buttonOverlap, &QToolButton::clicked, this, &ButtonBar::requestOpenOverlapDialog);
}

ButtonBar::~ButtonBar() {delete ui;}

void ButtonBar::clear()
{
    markers_.clear();
    this->clearInvalidPoints();
}

bool ButtonBar::isPickerEnabled() const {return ui->buttonEnableCellPicker->isChecked();}
bool ButtonBar::isArrowsEnabled() const {return ui->buttonShowArrows->isChecked();}
bool ButtonBar::isGridEnabled() const {return ui->buttonShowGrid->isChecked();}
bool ButtonBar::isLegendEnabled() const {return ui->buttonEnableLegend->isChecked();}

void ButtonBar::enablePicker(bool flag) {ui->buttonEnableCellPicker->setChecked(flag);}
void ButtonBar::enableArrows(bool flag) {ui->buttonShowArrows->setChecked(flag);}
void ButtonBar::enableGrid(bool flag) {ui->buttonShowGrid->setChecked(flag);}
void ButtonBar::enableLegend(bool flag) {ui->buttonEnableLegend->setChecked(flag);}

void ButtonBar::setCheckedAutoStateSave(bool flag) {ui->buttonEnableAutoStateSave->setChecked(flag);}


CameraInfo ButtonBar::currentCameraInfo() const
{
    // まだ一度も描画していない場合camera位置はまだ不定であるという問題があるのでチェックが必要。
    if(renderer_->IsActiveCameraCreated() == 1) {
        return CameraInfo::fromCamera(renderer_->GetActiveCamera());
    } else {
        return CameraInfo();
    }
}

void ButtonBar::retranslate() {ui->retranslateUi(this);}


picojson::value ButtonBar::json() const
{
    picojson::object obj;
    picojson::array markerArray;
    for(const auto &mk: markers_) markerArray.push_back(mk.jsonValue());
    obj.insert(std::make_pair(jkey::MARKERS, markerArray));
    obj.insert(std::make_pair(CameraInfo::jkey::CAMERAINFO, currentCameraInfo().jsonValue()));
    if(renderer_) obj.insert(std::make_pair(LightInfo::jkey::LIGHTINFO, LightInfo::fromRenderer(renderer_).jsonValue()));
    obj.insert(std::make_pair(jkey::ARROWENABLED, isArrowsEnabled()));
    obj.insert(std::make_pair(jkey::GRIDENABLED, isGridEnabled()));
    obj.insert(std::make_pair(jkey::CELLPICKERENABLED, isPickerEnabled()));
    obj.insert(std::make_pair(jkey::LEGENDENABLED, isLegendEnabled()));
    return picojson::value(obj);
}


void ButtonBar::restoreJson(const picojson::value &val)
{
    namespace pj = picojson;
    picojson::object obj = val.get<picojson::object>();
    picojson::array array = obj.at(jkey::MARKERS).get<picojson::array>();
    for(const auto &v: array) {
        markers_.emplace_back(MarkerData::fromJsonObject(v.get<picojson::object>()));
    }

    try{
        CameraInfo cinfo = CameraInfo::fromJsonObject(obj.at(CameraInfo::jkey::CAMERAINFO).get<pj::object>());
        setCameraInfo(cinfo, false);
    } catch (...) {}
    try{
        LightInfo linfo = LightInfo::fromJsonObject(obj.at(LightInfo::jkey::LIGHTINFO).get<pj::object>());
#ifdef WORKAROUND_VTKBUG_CUBEAXES_SEGV_WITH_SHADOW
        if(linfo.shadowEnabled()) warnThenDisableGridAndLegends();
#endif
        setLightInfo(linfo);
    } catch(...) {}
    // legend
    try{
        bool legendEnabled = obj.at(jkey::LEGENDENABLED).get<bool>();
        enableLegend(legendEnabled);
        showMaterialLegend(legendEnabled);
    } catch(...) {}
    // picker
    try {enablePicker(obj.at(jkey::CELLPICKERENABLED).get<bool>());} catch(...) {}
    // grid
    try {enableGrid(obj.at(jkey::GRIDENABLED).get<bool>());} catch(...) {}
    // arrows
    try {enableArrows(obj.at(jkey::ARROWENABLED).get<bool>());} catch (...){}
}


void ButtonBar::updateQVTKView()
{
    qvtkWidget_->update();
    qvtkWidget_->customRender();
}

void ButtonBar::warnThenDisableGridAndLegends()
{
    // CubeGrid, Material legend, TrajectoriesはShadowに対応していないので無効化する。
    std::stringstream ss;
    if(ui->buttonShowGrid->isChecked()) {
        ss << tr("Grid axes ").toStdString();
        ui->buttonShowGrid->setChecked(false);
        emit requestShowGrid(false);
    }
    if(ui->buttonEnableLegend->isChecked()) {
        if(!ss.str().empty()) ss << "and ";
        ss << tr("Material legends ").toStdString();
        ui->buttonEnableLegend->setChecked(false);
        this->showMaterialLegend(false);
    }
    // レンダラからShadowを計算できないActorがあるか検知できないだろうか?
    // →全actorスキャンは膨大な量になり得るから不可
    // Grid, 凡例以外に、粒子軌道が描画されているとShadow計算時にsegvする。
    // 粒子軌道が描画されているか調べる方法は...TrajectoryPaneに問い合わせるしか無い
    // のでここではemitしてGeometryViewer等でconnectしてもらう。
    emit requestClearTrajectories();

    if(!ss.str().empty()) {
        ss << tr("do not support the calculation of shadows. They are disabled when the shadowing is enabled");
        GMessageBox::warning(this, QString::fromStdString(ss.str()));
    }
}

void ButtonBar::rotateCamera(double angle, int numFrames, const math::Vector<3> &rotAxis, QToolButton *button)
{
    assert(numFrames >= 0);
    if(button) button->setEnabled(false);

    constexpr int intervalMsec = 35;
    const CameraInfo cinfo = currentCameraInfo();
    const math::Point focalPos{cinfo.focalX(), cinfo.focalY(), cinfo.focalZ()};
    const math::Point cameraPos{cinfo.posX(), cinfo.posY(), cinfo.posZ()};
    const math::Vector<3> viewUpVector{cinfo.upX(), cinfo.upY(), cinfo.upZ()};
    double dTheata = angle/numFrames;

    for(int i = 0; i < numFrames; ++i) {
        double rotAngle = (i+1)*dTheata;
        math::Matrix<3> matrix = math::generateRotationMatrix2(rotAxis, math::toRadians(rotAngle));

        QTimer::singleShot(intervalMsec*(i), [=](){
            math::Point newPos = (cameraPos - focalPos)*matrix + focalPos;
            math::Vector<3> newUpVec = viewUpVector*matrix;
            CameraInfo cinfo2 = cinfo;
            cinfo2.setPosition(newPos.data());
            cinfo2.setViewUp(newUpVec.data());
            this->setCameraInfo(cinfo2, false);

            // enable button if button is valid
            if(button && i == numFrames-1) button->setEnabled(true);
        });
    }
}

void ButtonBar::setCameraInfo(const CameraInfo &cinfo, bool autoAdjust)
{
    CameraInfo::setToCamera(cinfo, renderer_->GetActiveCamera());
    /*
     * ResetCamera: camera properties are adjusted automatically.
     * ResetCameraClippingRange(): not ajusted.
     * https://stackoverflow.com/questions/35485696/vtk-camera-update-issue-in-vtkimagereslicemapper
     */
    if(autoAdjust) {
        renderer_->ResetCamera();
    } else {
        renderer_->ResetCameraClippingRange();
    }
    qvtkWidget_->customRender();
}

void ButtonBar::setLightInfo(const LightInfo &linfo)
{
    std::array<double, 3> pos, focal;
    auto ambient = linfo.ambient();
    auto diffuse = linfo.diffuse();
    auto specular = linfo.specular();

    if(linfo.linkedWithCamera()) {
        // 光源手動設定を適用しない場合は、光源位置をカメラ位置に設定して追随を有効化する
        auto cinfo = currentCameraInfo();
        pos = cinfo.position();
        focal = cinfo.focalPoint();
    } else {
        pos = linfo.position();
        focal = linfo.focalPoint();
        //light->SetConeAngle(10);
        //light->SetPositional(true); // required for vtkLightActor below
    }

    auto light = vtkSmartPointer<vtkLight>::New();
    light->SetPosition(pos[0], pos[1], pos[2]);
    light->SetFocalPoint(focal[0], focal[1], focal[2]);
    light->SetDiffuseColor(diffuse[0], diffuse[1], diffuse[2]);
    light->SetAmbientColor(ambient[0], ambient[1], ambient[2]);
    light->SetSpecularColor(specular[0], specular[1], specular[2]);
//    light->PositionalOn(); // defaultは平行線(無限遠点光源)

    if(linfo.linkedWithCamera()) {
        light->SetLightTypeToHeadlight();
        renderer_->LightFollowCameraOn();
    } else {
        light->SetLightTypeToSceneLight();
        renderer_->LightFollowCameraOff();
    }
    renderer_->RemoveAllLights();
    renderer_->AddLight(light);


    // ※ここからShadow追加ルーチンあり。(混在しているので不要ならif enableShadowブロックを削除すること)
    if(linfo.shadowEnabled()) { // #######################  Shadow  ########################
        auto shadows = vtkSmartPointer<vtkShadowMapPass>::New();
        auto seq = vtkSmartPointer<vtkSequencePass>::New();
        auto passes = vtkSmartPointer<vtkRenderPassCollection>::New();
        auto cameraP = vtkSmartPointer<vtkCameraPass>::New();
        auto shadowBakerPass = shadows->GetShadowMapBakerPass();
        shadowBakerPass->SetResolution(LightInfo::REF_SHADOW_RESOLUTION*linfo.resolutionLevel());
        passes->AddItem(shadowBakerPass);
        passes->AddItem(shadows);
        seq->SetPasses(passes);
        cameraP->SetDelegatePass(seq);
        // tell the renderer to use our render pass pipeline
//        auto glrenderer = dynamic_cast<vtkOpenGLRenderer*>(renderer_.GetPointer());
//        glrenderer->SetPass(cameraP);
        renderer_->SetPass(cameraP);
        qvtkWidget_->setEnableShadow(true);
    } else {
        renderer_->SetPass(nullptr);
        qvtkWidget_->setEnableShadow(false);
    }
}

void ButtonBar::setDefaultCamera()
{
#ifdef CREATE_PHITSVIEW
    this->setCameraZx();
#else
    this->setCameraXy();
#endif
}

void ButtonBar::rotateHorizontally()
{
    using Vec3 = math::Vector<3>;
    CameraInfo cinfo = currentCameraInfo();
    math::Vector<3> upVec{cinfo.upX(), cinfo.upY(), cinfo.upZ()};
//    rotateCamera(90, 20, upVec);
//    return;

    // Select unit vector closest to upVec as a rotation axis.
    static const std::array<Vec3, 6> unitVecs{Vec3{1,0,0}, Vec3{0,1,0}, Vec3{0,0,1}, Vec3{-1,0,0}, Vec3{0,-1,0}, Vec3{0,0,-1}};
    std::array<size_t, 6> indices{0,1,2,3,4,5};
    std::sort(indices.begin(), indices.end(), [upVec](size_t index1, size_t index2) {
        return  math::dotProd(unitVecs.at(index1), upVec) > math::dotProd(unitVecs.at(index2), upVec);
    });
    rotateCamera(90, 10, unitVecs.at(indices.front()), ui->buttonRotateHorizontally);
    return;
}

void ButtonBar::rotateVertically()
{
    using Vec3 = math::Vector<3>;
    CameraInfo cinfo = currentCameraInfo();
    // The rotation axis is perpendicular to both eyesight and viewup. The rotation center is focalpoint
    math::Vector<3> focalPos{cinfo.focalX(), cinfo.focalY(), cinfo.focalZ()};
    math::Vector<3> cameraPos{cinfo.posX(), cinfo.posY(), cinfo.posZ()};
    math::Vector<3> eyeSightVector = focalPos - cameraPos;
    math::Vector<3> viewUpVector{cinfo.upX(), cinfo.upY(), cinfo.upZ()};
    math::Vector<3> horizontalAxis = math::crossProd(eyeSightVector, viewUpVector).normalized();
//    rotateCamera(90, 20, horizontalAxis);
//    return;

    static const std::array<Vec3, 6> unitVecs{Vec3{1,0,0}, Vec3{0,1,0}, Vec3{0,0,1}, Vec3{-1,0,0}, Vec3{0,-1,0}, Vec3{0,0,-1}};
    std::array<size_t, 6> indices{0,1,2,3,4,5};
    std::sort(indices.begin(), indices.end(), [horizontalAxis](size_t index1, size_t index2) {
        return  math::dotProd(unitVecs.at(index1), horizontalAxis) > math::dotProd(unitVecs.at(index2), horizontalAxis);
    });
    rotateCamera(-90, 10, unitVecs.at(indices.front()), ui->buttonRotateVertically);
}

void ButtonBar::setCameraXy() {setCameraInfo(CAMERA_INFO_XY, true);}
void ButtonBar::setCameraXz() {setCameraInfo(CAMERA_INFO_XZ, true);}
void ButtonBar::setCameraYx() {setCameraInfo(CAMERA_INFO_YX, true);}
void ButtonBar::setCameraYz() {setCameraInfo(CAMERA_INFO_YZ, true);}
void ButtonBar::setCameraZx() {setCameraInfo(CAMERA_INFO_ZX, true);}
void ButtonBar::setCameraZy() {setCameraInfo(CAMERA_INFO_ZY, true);}


void ButtonBar::openCameraDialog()
{
    auto cinfo = CameraInfo::fromCamera(renderer_->GetActiveCamera());
    auto linfo = LightInfo::fromRenderer(renderer_);
    auto cameraDialog = new CameraDialog(cinfo, linfo, this);
    auto result = cameraDialog->exec();
    if(result != QDialog::Accepted) return;

    // Light
    linfo = cameraDialog->getLightInfo();
#ifdef WORKAROUND_VTKBUG_CUBEAXES_SEGV_WITH_SHADOW
    if(linfo.shadowEnabled()) warnThenDisableGridAndLegends();
#endif
    this->setLightInfo(linfo);
    cinfo = cameraDialog->getCameraInfo();
    this->setCameraInfo(cinfo, false);
}



void ButtonBar::showMaterialLegend(bool checked)
{
    /*
     * ■を表示するには
     * ・表示可能フォントを選択する必要がある。フォントを再度ペインから選択可能なようにして、デフォルトをarialあたりにする。
     * ・フォントファイルを選択。utils::fontFilePath(const QFont &font)でフォントファイルを選択する。
     * ・VTKではSetFontFamily(VTK_FONT_FILE)が必要
     */
    if(!guiConfig_) return;
    // 外部コマンドからこのルーチンを事項する場合もあるのでchecked状態をこの引数とボタンで一致させておく
    ui->buttonEnableLegend->setChecked(checked);
    for(auto& lactor: legendActors_)if(lactor) renderer_->RemoveActor(lactor);
    legendActors_.clear();
    if(checked) {
        // check capability to display black square
        std::string symbol = std::string("\U000025A0 ");
//       QFont::setStyleStrategy(QFont::NoFontMerging)すればQRawFontでなくてもいけるはず
        if (QRawFont::fromFont(settings::loadUiFont()).boundingRect(0x25a0).width() == 0) {
            mWarning() << "Font " << gutils::simpleFontString(settings::loadUiFont().toString())
                       << "canot display \"black square\" in the material legend. Replacing by \'*\'";
            symbol = "* ";
        }
        for(const auto & matColPair: guiConfig_->cuiConfig.colorMap) {
            const img::MaterialColorData &matColData = matColPair.second;
            const std::shared_ptr<const img::Color> &col = matColData.color();
            std::string legendString;
            legendString += symbol + matColData.matName() + " " + matColData.aliasName();
            std::string fontFile = utils::fontFilePath(settings::loadUiFont());
            auto actor = vtkSmartPointer<vtkTextActor>::New();
            actor->GetTextProperty()->SetFontFamily(VTK_FONT_FILE);
//            mDebug() << "vtkTextActor: setting font file ===" << fontFile;
            actor->GetTextProperty()->SetFontFile(fontFile.c_str());
            /*
             *  vtkTextProperty::SetVerticalJustifitionToTop()はバグっていて機能しない。
             * 従ってvtkTextActor::SetPosition(int, int)を使用することになるが、
             * 上寄せをしようとするとresizeイベントごとに位置更新が必要になる。
             */
            int fsz = static_cast<int>(std::round(matColData.printSize()*MATERIAL_LEGENT_FONT_PT));
            actor->GetTextProperty()->SetFontSize(fsz);
            actor->GetTextProperty()->SetColor(col->rf(), col->gf(), col->bf());
            actor->SetInput(legendString.c_str());
            legendActors_.emplace_back(actor);
        }
        for(auto &actor: legendActors_) renderer_->AddActor(actor);
    } else {
        legendActors_.clear();
    }
    this->updateMaterialLegendPosition();
    updateQVTKView();
}


void ButtonBar::showMarkers()
{
    for(auto &marker: markers_) renderer_->AddActor(marker.actor());
    updateQVTKView();
}

void ButtonBar::showAuxPlanes(const std::array<double, 6> &region)
{
    // 一旦補助平面Actorは削除する。
    for(auto &actor: cellCutter_->planeActors()) if(actor) renderer_->RemoveActor(actor);
    // サイズ調整
    cellCutter_->adjustPlaneActors(geom::BoundingBox(region));
    // 再度追加
    for(auto &actor: cellCutter_->planeActors()) if(actor) renderer_->AddActor(actor);
    updateQVTKView();
}

void ButtonBar::showInvalidPoints()
{
    for(auto &ptmarker: undefPointMarkers_) renderer_->AddActor(ptmarker.actor());
    for(auto &ptmarker: ddefPointMarkers_) renderer_->AddActor(ptmarker.actor());
    updateQVTKView();
}

void ButtonBar::updateMaterialLegendPosition()
{
    // actorの指定する座標系はQVTKOpenGLWidgetの "***左下を原点とする***" 座標系。
    // ただし指定するのはレジェンドの左下隅の点であることに注意。
    QSize sz = qvtkWidget_->size();
    constexpr int OFFSET = 20;  // offset width between 1st entry and screen edge.
    constexpr int XPOS = 10;
    int ypos = sz.height() - OFFSET;
    constexpr int REF_DPI = 72;
    double dpi = renderer_->GetRenderWindow()->GetDPI();
    for(const auto& actor:legendActors_) ypos -= actor->GetTextProperty()->GetFontSize()*dpi/REF_DPI;
    // ypos here is the bottom of the legend.
    // (xpos, ypos)が基準点(legend左下隅)なのでそこから上に表示していく
    for(int i = static_cast<int>(legendActors_.size())-1 ; i >= 0; --i) {
        legendActors_.at(static_cast<size_t>(i))->SetPosition(XPOS, ypos);
        ypos += legendActors_.at(static_cast<size_t>(i))->GetTextProperty()->GetFontSize()*dpi/REF_DPI;
    }
}

void ButtonBar::openMarkerDialog()
{
    for(auto &marker: markers_) renderer_->RemoveActor(marker.actor());

    MarkerDialog md(markers_,this);
    auto result = md.exec();
    if(result == QDialog::Rejected) return;
    markers_ = md.getMarkers();

    showMarkers();
}



void ButtonBar::openCutCellDialog()
{
    ui->buttonCutCell->setChecked(false);  // なぜか知らないがボタンが凹んだまま戻らないバグ?対策

    if(cellCutter_->enabled()) for(auto &actor: cellCutter_->planeActors()) if(actor) renderer_->RemoveActor(actor);

    // ここダイアログを出す。
    CutCellsDialog cd(*cellCutter_, geom::BoundingBox(geomSettings_->region()), this);
    if(cd.exec() == QDialog::Rejected) {
        if(cellCutter_) ui->buttonCutCell->setChecked(cellCutter_->enabled());
        return;
    }


    auto oldCutter = *cellCutter_;
    *cellCutter_ = cd.getCellCutter();
    // セルカット設定が異なる場合はポリゴン再構築を要求する
    if(!cellCutter_->isSameCutting(oldCutter)) emit requestUpdateView(true);

    ui->buttonCutCell->setChecked(cellCutter_->enabled());
    // 補助平面の表示は大したコストではないので毎回描画する
    for(auto &actor: cellCutter_->planeActors()) if(actor) renderer_->AddActor(actor);
    updateQVTKView();

    return;
}

void ButtonBar::checkOverlapCells()
{
    if(!*simulation_ || (*simulation_)->inputFileName().empty()) return;

    std::array<double, 6> currentDisplayedRange;
    settingPane_->getRenderingRangeInput(true, &currentDisplayedRange);
    auto results = OverlapDialog::checkOverlapCells(currentDisplayedRange,
                                                    cellObjMap_,
                                                    (*simulation_)->getGeometry()->cells(),
                                                    guiConfig_,
                                                    (*simulation_)->getGeometry()->surfaceMap(),
                                                    *geomSettings_,
                                                    this);
    if(!results.accepted) return;

    // od.execがacceptされたら既存の検出済み二重定義/未定義領域はセルペイン及びQVTKWidgetから削除して更新
    cellPane_->clearInvalidCellData();
    clearInvalidPoints();
    // まずcellObjMapから過去の古い検出済み不正領域を削除
    for(auto it = cellObjMap_->begin(); it != cellObjMap_->end();) {
        if(geom::isInvalidRegionName(it->first)) {
            renderer_->RemoveActor(it->second.actor_);
            it = cellObjMap_->erase(it);
        } else {
            ++it;
        }
    }
    // 次に新しい検出済みデータを登録
    if(!results.ddefCellObjs.empty()) {
        std::vector<std::shared_ptr<const geom::Cell>> overlapCells;
        for(const auto &obj: results.ddefCellObjs) {
            overlapCells.emplace_back(obj->cell());
            this->cellObjMap_->emplace(obj->cell()->cellName(), std::move(*obj.get()));
        }
        this->cellPane_->appendToplevelItems(overlapCells);
    }
    if(results.undefCellObj) {
        cellPane_->appendToplevelItems({results.undefCellObj->cell()});
        this->cellObjMap_->emplace(results.undefCellObj->cell()->cellName(), std::move(*results.undefCellObj.get()));
    }


    double R = results.regionSize*0.01;

    auto udefCol = std::make_shared<QColor>(QString::fromStdString(std::string(res::UNDEF_COLSTR).substr(0, 7)));
    auto ddefCol = std::make_shared<QColor>(res::DOUBLE_COLSTR);
    for(const auto &pts: results.invalidCellsData.undefPoints) {
        undefPointMarkers_.emplace_back("", pts.x(), pts.y(), pts.z(), R, true, udefCol, 3);
//        renderer_->AddActor(undefPointMarkers_.back().actor());
    }
    for(const auto &tup: results.invalidCellsData.ddefPointoAndCells) {
        math::Point pts = std::get<2>(tup);
        ddefPointMarkers_.emplace_back("", pts.x(), pts.y(), pts.z(), R, true, ddefCol, 3);
//        renderer_->AddActor(ddefPointMarkers_.back().actor());
    }
    showInvalidPoints();
    emit requestUpdateView(false);
}

void ButtonBar::clearInvalidPoints()
{
    bool isChanged = !undefPointMarkers_.empty() || !ddefPointMarkers_.empty();
    for(const auto &marker: undefPointMarkers_) renderer_->RemoveActor(marker.actor());
    for(const auto &marker: ddefPointMarkers_) renderer_->RemoveActor(marker.actor());
    undefPointMarkers_.clear();
    ddefPointMarkers_.clear();
    if(isChanged) {
        updateQVTKView();
    }
}
