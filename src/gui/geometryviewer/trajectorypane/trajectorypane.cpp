/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "trajectorypane.hpp"
#include "ui_trajectorypane.h"

#include <cmath>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <set>
#include <thread>

#include <QColor>
#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QIcon>
#include <QProgressDialog>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QSpacerItem>
#include <QTimer>

#include <vtkCellArray.h>
#include <vtkLine.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkSmartPointer.h>
#include <vtkQImageToImageSource.h>
#include <vtkOggTheoraWriter.h>
#include <vtkWindowToImageFilter.h>
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
#include <vtkAVIWriter.h>
#include <vtkMP4Writer.h>
#endif


#include "core/io/input/cgview/cgviewdata.hpp"
#include "core/utils/message.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/time_utils.hpp"
#include "gui/settings.hpp"
#include "gui/geometryviewer/customqvtkwidget.hpp"
#include "gui/geometryviewer/trajectorypane/particleconfig.hpp"
#include "gui/subdialog/messagebox.hpp"
#include "gui/geometryviewer/trajectorypane/recordingdialog.hpp"
#include "gui/io/fileconverter.hpp"
#include "gui/geometryviewer/trajectorypane/trajectorycreatingworker.hpp"
#include "gui/geometryviewer/lightinfo.hpp"
#include "gui/config/guiconfig.hpp"

namespace {

constexpr int PREC = 2;
constexpr int MARGIN = 50;
constexpr char IMAGE_PREFIX[] = "image.";
constexpr int MAX_TRYING_OPENFILE = 10;


// 粒子飛跡のデフォルト色設定
//QColor getDefaultColor(phys::ParticleType ptype)
//{
//    typedef phys::ParticleType PT;
//    static const std::unordered_map<phys::ParticleType, QColor> defaultColorMap{
//        {PT::PHOTON,   QColor("#ffd700")},  // 暗黄色
//        {PT::ELECTRON, QColor("#dc143c")},  // 暗赤色
//        {PT::POSITRON, QColor("#20b2aa")},  // 暗青緑色
//        {PT::NEUTRON,  QColor("#191970")},  // 暗青色
//        {PT::PROTON,   QColor("#90ee90")},  // 黄緑
//        {PT::DEUTERON, QColor("#00ff00")},  // 緑
//        {PT::TRITON,   QColor("#556b2f")},  // 暗緑色
//        {PT::HELION,   QColor("#ff8c00")},  // オレンジ
//        {PT::ALPHA,    QColor("#fa8072")},  // salmon
//    };
//    auto it = defaultColorMap.find(ptype);
//    if(it == defaultColorMap.cend()) {
//        std::stringstream ss;
//        ss << "No color found for particle = " << phys::particleTypeTostr(ptype);
//        throw std::out_of_range(ss.str());
//    } else {
//        return it->second;
//    }
//}

QColor getDefaultColor(int i)
{
    static const std::vector<QColor> defaultColorMap{
        QColor("#ffd700"),  // 暗黄色
        QColor("#dc143c"),  // 暗赤色
        QColor("#20b2aa"),  // 暗青緑色
        QColor("#191970"),  // 暗青色
        QColor("#90ee90"),  // 黄緑
        QColor("#00ff00"),  // 緑
        QColor("#556b2f"),  // 暗緑色
        QColor("#ff8c00"),  // オレンジ
        QColor("#fa8072"),  // salmon
    };
    return defaultColorMap.at(i%defaultColorMap.size());
}

/*
 * ターゲットにする粒子ヒストリの範囲を文字列から取得する
 * "1-100, 200, 300-500"
 * のような文字列から{1,100}{200,200}{300,500}を生成する。
 * ・コンマ区切りで複数の範囲を列挙
 * ・'-'で範囲指定
 */
std::vector<std::pair<long, long>> GetHistoryRanges(QString srcStr)
{
    QStringList rangeList = srcStr.remove(' ').split(',', Qt::SkipEmptyParts);
    std::vector<std::pair<long, long>> ranges;
    bool ok;
    for(QString rangeStr: rangeList) {
        // 負のヒストリ番号は存在しないのでエラー
        if(rangeStr.startsWith('-')) throw std::runtime_error(rangeStr.toStdString() + " is not valid history number");
        // '-'で範囲指定
        QStringList list = rangeStr.split('-');
        if(list.size() == 1) {
            int val = list.front().toInt(&ok);
            if(!ok) throw std::runtime_error(list.front().toStdString() + " is not a valid integer");
            ranges.emplace_back(val, val);
        } else if (list.size() == 2) {
            int val1 = list.at(0).toInt(&ok);
            if(!ok) throw std::runtime_error(list.at(0).toStdString() + " is not a valid integer");
            int val2 = list.at(1).toInt(&ok);
            if(!ok) throw std::runtime_error(list.at(1).toStdString() + " is not a valid integer");
            if(val1 > val2) throw std::runtime_error(std::to_string(val1) + " is larger than " + std::to_string(val2));
            ranges.emplace_back(val1, val2);
        } else {
            throw std::runtime_error(rangeStr.toStdString() + " is not avalid history number");
        }
    }
    return ranges;
}

/*
 * lamda式をサブスレッド実行する。
 * stopFlag: trueならlambda停止
 * currentValue: 現在の進捗値,
 * maxValue: 終了値
 * これらの値を有効にするにはlambdaの方でキャプチャーして、lambda内部で適切に更新すること。
 *
 */
template <typename Lambda, typename VTYPE>
void RunInSubThread(QWidget *parent,
                    const QString &message,
                    std::shared_ptr<std::atomic_bool> stopFlag,
                    std::shared_ptr<std::atomic<VTYPE>> currentValue,
                    VTYPE maxValue,
                    Lambda lambda
                    )
{

    constexpr int waitMsec = 300;
    constexpr int minDurationMsec = 300;
    std::exception_ptr ep;
    std::thread th([&](){
        try {
            lambda();
        } catch (std::exception &e) {
            (void) e;
            ep = std::current_exception();
            // progressDialogを強制終了するようにmaxValueを適用する。
            currentValue->store(maxValue);
        }
    });
    const int MAX_PROGRESS_VALUE = 100;
    auto progress = QProgressDialog(message, QObject::tr("cancel"), 0, MAX_PROGRESS_VALUE, parent);
    progress.setMinimumDuration(minDurationMsec);
    progress.show();
    while(currentValue->load() != maxValue) {
        if(progress.wasCanceled()) {
            stopFlag->store(true);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(waitMsec));
        progress.setValue(100*currentValue->load()/maxValue);
        QApplication::processEvents();
    }
    th.join();
    if(ep) std::rethrow_exception(ep);

    // キャンセルした場合は例外にする
    if(stopFlag->load()) {
        std::stringstream ss;
        ss << "Operation canceled. operation = " << message.toStdString();
        throw std::runtime_error(ss.str());
    }
}


template <class WRITER>
void RecordWithProgress(WRITER writer,
                        const tjp::RecordingSetting &setting,
                        vtkRenderWindow* window,
                        std::function<void(int)> updateFunc)
{
    writer->SetFileName(setting.output_.absoluteFilePath().toStdString().c_str());
    writer->SetRate(setting.fps_);
    auto w2i = vtkSmartPointer<vtkWindowToImageFilter>::New();
    w2i->SetInput(window);
    writer->SetInputConnection(w2i->GetOutputPort());
    writer->Start();
    // ビデオファイル書き出しの場合、並列化できる部分は無い。
    // プログレスとキャンセル用のdialogを出しておく
    bool stopFlag = false;
    QProgressDialog pd(QObject::tr("Capturing pictures"), QObject::tr("cancel"), 0, setting.endFrame_ - setting.startFrame_ + 1);
    pd.show();
    for(int i = setting.startFrame_; i <= setting.endFrame_; ++i) {
        if(stopFlag) break;
        QApplication::processEvents();
        updateFunc(i);
//        ui->horizontalSliderTime->setValue(i);
//        draw(i);
        QApplication::processEvents();
        w2i->Modified();
        writer->Write();
        QApplication::processEvents();
        pd.setValue(i);
        if(pd.wasCanceled()) stopFlag = true;
    }
    if(!stopFlag) writer->End();
    pd.close();
}


}  // end anonymous namespace





tjp::TrajectoryPane::TrajectoryPane(QWidget *parent, vtkSmartPointer<vtkRenderer> renderer, CustomQVTKWidget *qvtkWidget, const gconf::GuiConfig *gconf) :
    QWidget(parent),
    ui(new Ui::TrajectoryPane),
    guiConfig_(gconf),
    renderer_(renderer),
    qvtkWidget_(qvtkWidget),
    numColumn_(1),hasCameraInitialized_(false),
    tStart_(ParticleSetting::T_MIN), tEnd_(ParticleSetting::T_MAX), tCurrent_(0), dt_(0)
{
    ui->setupUi(this);
    for(const auto &v: inp::ptrack::formatStringList()) ui->comboBoxFormat->addItem(QString::fromStdString(v));
    uiWidgets_ = std::vector<QWidget*>{
        this, ui->pushButtonSelectFile, ui->pushButtonClear, ui->label, ui->labelColon, ui->labelFileName,
        ui->labelForSlider, ui->labelNoFrames, ui->labelTargetHistries, ui->labelTcurrent,
        ui->labelTend, ui->labelTstart, ui->label_2, ui->comboBoxFormat, ui->checkBoxParallel,
        ui->checkBoxExtendTracks, ui->labelIndex
    };
    edWidgets_ = std::vector<QWidget*>{
        ui->spinBoxMaxHistory, ui->spinBoxNumFrames,
        ui->lineEditTargetHistries, ui->lineEditTend, ui->lineEditTstart,
    };

    timeConfWidgtes_ = std::vector<QWidget*>{
            ui->labelTstart, ui->labelTend, ui->labelTcurrent, ui->labelForSlider, ui->labelNoFrames, ui->labelColon,
            ui->lineEditTstart, ui->lineEditTend,
            ui->spinBoxNumFrames, ui->horizontalSliderTime,
            ui->toolButtonRecord
    };
    enableConfigWidgets(false);
    ui->stackedWidget->setContentsMargins(0,0,0,0);

    // icons
    auto st = QApplication::style();
    ui->toolButtonImageSkipBackward->setIcon(st->standardIcon( QStyle::SP_MediaSkipBackward));
    ui->toolButtonImageSkipForward->setIcon(st->standardIcon(QStyle::SP_MediaSkipForward));
    ui->toolButtonImageBackward->setIcon(st->standardIcon(QStyle::SP_MediaSeekBackward));
    ui->toolButtonImageForward->setIcon(st->standardIcon(QStyle::SP_MediaSeekForward));

    // 粒子ファイルを開く
    connect(ui->pushButtonSelectFile, &QPushButton::clicked, this, &TrajectoryPane::selectAndOpenFile);
    connect(ui->pushButtonClear, &QPushButton::clicked, this, &TrajectoryPane::clear);

    connect(ui->spinBoxNumFrames, QOverload<int>::of(&QSpinBox::valueChanged), this, &TrajectoryPane::updateDt);
    connect(ui->lineEditTstart, &QLineEdit::editingFinished, this, &TrajectoryPane::updateStartTime);
    connect(ui->lineEditTend, &QLineEdit::editingFinished, this, &TrajectoryPane::updateEndTime);
    connect(ui->horizontalSliderTime, &QSlider::valueChanged, this, &TrajectoryPane::updateCurrentTime);

    // ヒストリフィルタは描画時に一々チェックするのが面倒なのでeditFinish時にチェックする
    connect(ui->lineEditTargetHistries, &QLineEdit::editingFinished, this, [=](){
        try {
            targetRanges_ = GetHistoryRanges(ui->lineEditTargetHistries->text());
            if(targetRanges_.empty()) targetRanges_.emplace_back(0, std::numeric_limits<long>::max());
        } catch (std::exception &e) {
            GMessageBox::critical(this, QString("Target history string is invalid. reason: ") + e.what());
        }
    });

    // Still Image buttons
    connect(ui->toolButtonImageForward, &QToolButton::clicked, this, [=](){
        ui->horizontalSliderTime->setValue(ui->horizontalSliderTime->value()+1);
        this->drawAll();
    });
    connect(ui->toolButtonImageBackward, &QToolButton::clicked, this, [=](){
        ui->horizontalSliderTime->setValue(ui->horizontalSliderTime->value()-1);
        this->drawAll();
    });
    connect(ui->toolButtonImageSkipForward, &QToolButton::clicked, this, [=](){
        ui->horizontalSliderTime->setValue(ui->horizontalSliderTime->maximum());
        this->drawAll();
    });
    connect(ui->toolButtonImageSkipBackward, &QToolButton::clicked, this, [=](){
        ui->horizontalSliderTime->setValue(ui->horizontalSliderTime->minimum());
        this->drawAll();
    });
    connect(ui->toolButtonImageDraw, &QToolButton::clicked, this, &TrajectoryPane::drawAll);

    connect(ui->toolButtonRecord, &QToolButton::clicked, this, &TrajectoryPane::exportFrames);

    ui->labelTcurrent->setText(QString::number(tCurrent_, 'e', PREC));
    connect(ui->spinBoxNumFrames, QOverload<int>::of(&QSpinBox::valueChanged), [=](int nf) {
        ui->horizontalSliderTime->setMaximum(nf);
        updateCurrentTime();
    });

    // stackedWidgetのcurrentIndex == countなら　nextButtonをdisable,
    // currentIncex == 0 ならPrevButtonをdisable
    connect(ui->stackedWidget, &QStackedWidget::currentChanged, this,
            [=](int index){
                (void) index;
                updatePrevNextButtons();
            }
    );
    // <>ボタンでStackedWidgetのページ送り
    connect(ui->toolButtonPrevParticle, &QToolButton::clicked, this,
            [=](){
                int index = ui->stackedWidget->currentIndex();
                if(index != 0) ui->stackedWidget->setCurrentIndex(--index);
            }
    );
    connect(ui->toolButtonNextParticle, &QToolButton::clicked, this,
            [=](){
                int index = ui->stackedWidget->currentIndex();
                if(index != ui->stackedWidget->count() - 1) ui->stackedWidget->setCurrentIndex(++index);
            }
    );


}

tjp::TrajectoryPane::~TrajectoryPane() {delete ui;}

void tjp::TrajectoryPane::retranslate()
{
    ui->retranslateUi(this);
}



void tjp::TrajectoryPane::updateSettingWidgets()
{
    // 現在のwidgetのデータをparticleSettingMap_へ保存
    // ただし選択されなかった粒子(=paritcleSettingMap_にkeyが無い粒子)が無視
    for(const auto &pconfWidget: pconfWidgets_) {
        auto pconf = pconfWidget->particleSetting();
        auto ptype = pconf.name_;
        if(particleSettingMap_.find(ptype) != particleSettingMap_.cend()) {
            particleSettingMap_[ptype] = pconf;
        }
    }

    const QFont &uiFont = settings::loadUiFont();
    const QFont &edFont = settings::loadEditorFont();

    // widgetはとりあえず一旦全削除
    pconfWidgets_.clear();


    // widgetに追加していく
    // pconfWidgetsはwidgetのownershipは取らない
    for(const auto &p: particleSettingMap_) {
        const ParticleSetting &psettings = p.second;
        auto pconfWid = new ParticleConfigWidget(psettings, this);
        pconfWid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        pconfWidgets_.emplace_back(pconfWid);
        pconfWid->setContentsMargins(0,0,0,0);
        pconfWid->updateFont(uiFont, edFont);
        ui->stackedWidget->addWidget(pconfWid);
        connect(pconfWid, &ParticleConfigWidget::requestDrawing, this, [=](){
            // Shadowが有効化されていたら警告を出して何もせずにreturn. 線の影を計算しようとしてsegvするから。
            if(!renderer_ || LightInfo::fromRenderer(renderer_).shadowEnabled()) {
                GMessageBox::warning(this, tr("The particle trajectories are not drawn because the shadowing are enabled."));
                return;
            }
            draw(pconfWid->particleType());
            updateQVTKWidget(true);
        });
    }
    // stackedwidgetに追加した後はnextボタンの有効/無効を手動設定しなければならない。
    updatePrevNextButtons();
}

void tjp::TrajectoryPane::enableConfigWidgets(bool flag)
{
    enableTimeWidgets(flag);
//    ui->layoutParticleConfig->setEnabled(flag);
    ui->labelTargetHistries->setEnabled(flag);
    ui->lineEditTargetHistries->setEnabled(flag);
    ui->widgetController->setEnabled(flag);
    // おそらくwidgetのenabledはイベントループに落ちないと反映されない。

    ui->labelParticles->setEnabled(flag);
    ui->checkBoxExtendTracks->setEnabled(flag);
    ui->checkBoxParallel->setEnabled(flag);
    ui->toolButtonNextParticle->setEnabled(flag);
    ui->toolButtonPrevParticle->setEnabled(flag);
//    ui->frame->setHidden(!flag);
}

void tjp::TrajectoryPane::enableTimeWidgets(bool flag)
{
    for(auto &w: timeConfWidgtes_) w->setEnabled(flag);
}

void tjp::TrajectoryPane::updateQVTKWidget(bool doResetCamera)
{

//    if(doResetCamera && renderer_) renderer_->ResetCamera();
    if(doResetCamera && renderer_) renderer_->ResetCameraClippingRange();

    if(qvtkWidget_)qvtkWidget_->customRender();
}

void tjp::TrajectoryPane::clearTrajectoryLines()
{
    mDebug() << "Enter clearTrajectoryLines!!!!!!!!!!!!!!!";
    // 表示中のラインを消す処理はt=0にして最初のフレームに戻して描画すれば良い
    ui->horizontalSliderTime->setValue(0);
    updateCurrentTime();
    drawAll();
}

void tjp::TrajectoryPane::clear()
{
    // uiの初期化
    ui->labelFileName->setText("");
    ui->spinBoxMaxHistory->setValue(0);
    ui->lineEditTargetHistries->clear();
    ui->lineEditTend->clear();
    ui->lineEditTstart->clear();
    ui->spinBoxNumFrames->setValue(1);
    ui->horizontalSliderTime->setMaximum(1);
    ui->horizontalSliderTime->setValue(1);
    int count = ui->stackedWidget->count();
    for(int i = 0; i < count; ++i) {
        ui->stackedWidget->removeWidget(ui->stackedWidget->widget(0));
    }
    enableConfigWidgets(false);

    // メンバ変数初期化
    hasCameraInitialized_ = false;
    trajectoryFile_ = QFileInfo();
    cgviewDataFile_ = cgv::CgViewData();
    targetRanges_.clear();
    particleSettingMap_.clear();

    // actor削除
    for(auto &p: trajectoryActorMap_) {
        for(auto &actor: p.second) renderer_->RemoveActor(actor);
    }
    trajectoryActorMap_.clear();

    // 粒子設定widgetをメンバ変数に同期させる
    updateSettingWidgets();

    // 描画更新
    updateQVTKWidget(true);
}

void tjp::TrajectoryPane::updateFont(const QFont &uiFont, const QFont &edFont)
{
    for(auto &wid: uiWidgets_) wid->setFont(uiFont);
    for(auto &wid: edWidgets_) wid->setFont(edFont);
    for(auto &wid: pconfWidgets_) wid->updateFont(uiFont, edFont);
    ui->spinBoxMaxHistory->update();
    ui->spinBoxMaxHistory->hide();
    ui->spinBoxMaxHistory->show();

}


void tjp::TrajectoryPane::openFile(inp::ptrack::FORMAT format, const std::string &fileName)
{
//    mDebug() << "################# ENTER openFile ===" << fileName;
    if(format != inp::ptrack::FORMAT::PICT) {
        mWarning() << "Only PICT track file is supported!";
        return;
    }

    /*
     * ※注意！trajectoryPane_自体がdisabledだと当然あらゆるwidgetは
     * disabledされて操作できなくなるので、読み込み後の描画もできなくなる。
     * PICTファイルを入力ファイルとして読み込んだ場合、前半のジオメトリを読み込んだ後
     * そのまま後半の飛跡データを読みに行くので、ペイン類がenableされる前に
     * このルーチンが呼ばれることがある。その場合は遅延実行する。
     */
    static int numTrying = 0;
    if(!this->isEnabled()) {
        if(++numTrying > MAX_TRYING_OPENFILE) {
            throw std::runtime_error("PROGRAM_ERROR: Trajectory pane cannot be enabled.");
        }
        mWarning() << "TrajectoryPane::OpenFile failed because TrajectoryPane is disabled. Trying to do it in the eventloop";
        QTimer::singleShot(1000, [=](){this->openFile(format, fileName);});
        return;
    }
    numTrying = 0;
    // ファイルが選択されたら、まず今のデータをクリア
    this->clear();
    enableConfigWidgets(true);

    trajectoryFile_ = QFileInfo(QString::fromStdString(fileName));
    ui->labelFileName->setText(trajectoryFile_.fileName());
    long maxHistory = ui->spinBoxMaxHistory->value();
    if(maxHistory == 0) maxHistory= std::numeric_limits<long>::max();

    // GUIのフリーズを防ぐためファイル読み込みはサブスレッドで実行する。
    auto dataSize = std::make_shared<std::atomic_int64_t>(0);
    auto stopFlag = std::make_shared<std::atomic_bool>(false);
    int64_t maxDataSize = static_cast<uint64_t>(trajectoryFile_.size());

#ifndef FATAL_ABORT
    try {
#endif
        if(guiConfig_->cuiConfig.numThread == 0) {
            cgviewDataFile_.read(trajectoryFile_.absoluteFilePath().toStdString(),
                                 maxHistory, maxDataSize, dataSize.get(), stopFlag.get());
        } else {
            // RunInSubThread自体は同期関数だからここではjoinは必要ない(RunInSubThread関数内でjoinしている)
            RunInSubThread(this, tr("Reading cgview pic file."), stopFlag, dataSize, maxDataSize, [=](){
                cgviewDataFile_.read(trajectoryFile_.absoluteFilePath().toStdString(),
                                     maxHistory, maxDataSize, dataSize.get(), stopFlag.get());
                }
            );
        }
#ifndef FATAL_ABORT
    } catch (std::exception &e) {

        this->clear();
        GMessageBox::info(this, QString::fromStdString(e.what()));
        return;
    }
#endif

    // 時間データなし(t>=phys::MAX_TIME)なら時間は表示しない
    // 時間関係widgetもdisableする。
    if(cgviewDataFile_.maxTime() < phys::MAX_TIME) {
        enableTimeWidgets(true);
        ui->lineEditTstart->setText(QString::number(0));
        ui->lineEditTend->setText(QString::number(cgviewDataFile_.maxTime(), 'e', PREC));
        ui->horizontalSliderTime->setMaximum(ui->spinBoxNumFrames->value());
        ui->horizontalSliderTime->setValue(ui->horizontalSliderTime->maximum());
    } else {
        enableTimeWidgets(false);
        ui->horizontalSliderTime->setValue(ui->horizontalSliderTime->maximum());
    }


    updateStartTime();
    updateEndTime();
    updateCurrentTime();
    /*
     * 出現した粒子のリストcgviewDataFile.particleSet()に従って
     * particleSettingMap_を変更し、updateSettingWidgets()を呼ぶ
     */
    if(cgviewDataFile_.particleSet().empty()) {
        GMessageBox::critical(this, "Particle data is empty.");
        trajectoryFile_ = QFileInfo();
        ui->labelFileName->clear();
        return;
    }

    particleSettingMap_.clear();
    int i = 0;
    for(const auto &particleType: cgviewDataFile_.particleSet()) {
        ParticleSetting ps;
        ps.enabled_ = true;
        ps.name_ = particleType;
//        utils::toupper(&ps.name_);
//        ps.color_ = getDefaultColor(particleType);
        ps.color_ = getDefaultColor(i++);
        ps.energyFilter_ = cgviewDataFile_.energyRange(particleType);
        ps.weightFilter_ = cgviewDataFile_.weightRange(particleType);
        particleSettingMap_.emplace(particleType, std::move(ps));
    }
    updateSettingWidgets();
}


void tjp::TrajectoryPane::selectAndOpenFile()
{
    // カレントディレクトリは入力ファイルのフォルダになっているはず
    auto fileName = QFileDialog::getOpenFileName(this, QDir().absolutePath());
    if(fileName.isEmpty()) return;
    inp::ptrack::FORMAT format = inp::ptrack::stringToFormat(ui->comboBoxFormat->currentText().toStdString());
    openFile(format, fileName.toStdString());
}

void tjp::TrajectoryPane::updatePrevNextButtons()
{
    int index = ui->stackedWidget->currentIndex();
    bool isEmpty = ui->stackedWidget->count() == 0;
    ui->labelIndex->setText(QString::number(index+1) + "/" + QString::number(ui->stackedWidget->count()));
    ui->labelIndex->setDisabled(isEmpty);
    ui->toolButtonPrevParticle->setDisabled(index == 0 || isEmpty);
    ui->toolButtonNextParticle->setDisabled(index == ui->stackedWidget->count() - 1 || isEmpty);
}



void tjp::TrajectoryPane::updateStartTime()
{
    bool ok;
    auto text = ui->lineEditTstart->text();
    if(text.isEmpty()) {
        tStart_ = 0;
    } else {
        auto value = text.toDouble(&ok);
        if(!ok) {
            GMessageBox::warning(this, QString("Start-time input is invalid.\n input =") + text);
            ui->lineEditTstart->clear();
            return;
        } else if(value > tEnd_) {
            GMessageBox::warning(this, QString("Start-time is later (or equal) than end-time.\n start, end =")
                                 + text + ", " + QString::number(tEnd_, 'e', PREC));
            ui->lineEditTstart->clear();
            return;
        }
        tStart_ = value;
    }
    updateCurrentTime();
}

void tjp::TrajectoryPane::updateEndTime()
{
    bool ok;
    auto text = ui->lineEditTend->text();
    auto value = text.toDouble(&ok);
    if(text.isEmpty()) {
        tEnd_ = ParticleSetting::T_MAX;
    } else {
        if(!ok) {
            GMessageBox::warning(this, QString("End-time input is invalid.\n input =") + text);
            ui->lineEditTend->clear();
            return;
        } else if(value < tStart_) {
            // startがendより後なら警告する。時間データ省略ファイルの場合start==endなのでこの場合は警告しない
            GMessageBox::warning(this, QString("End-time is earlier than start-time.\n start, end =")
                                 + QString::number(tStart_, 'e', PREC) + ", " + text);
            ui->lineEditTend->clear();
            return;
        }
    }
    tEnd_ = value;
    updateCurrentTime();
}

void tjp::TrajectoryPane::updateDt()
{
    if(tStart_ > ParticleSetting::T_MIN && tEnd_ < ParticleSetting::T_MAX) {
        dt_ = (tEnd_ - tStart_)/ui->spinBoxNumFrames->value();
    } else {
        dt_ = 0;
    }
}

void tjp::TrajectoryPane::updateCurrentTime()
{
    updateDt();
    tCurrent_ = tStart_ + ui->horizontalSliderTime->value()*dt_;
    ui->labelTcurrent->setText(QString::number(tCurrent_, 'e', PREC));
}


void tjp::TrajectoryPane::exportFrames()
{
    tjp::RecordingDialog rec(this, 0, ui->spinBoxNumFrames->value(), ui->spinBoxNumFrames->value());
    auto result = rec.exec();
    if(result != tjp::RecordingDialog::Accepted) return;
    auto setting = rec.setting();
    if(setting.startFrame_ > setting.endFrame_) {
        GMessageBox::warning(this, tr("Start-frame is later than end-frame"));
        return;
    }

    if(setting.format_ == ff::FORMAT2D::PNG) {
        // ファイル書き込みだけを並列化したところで、キューにデータが溜まりすぎるだけで意味がないので
        // メインスレッドで実行する。
        QDir dir(setting.output_.absoluteFilePath());
        int width = static_cast<int>(std::log10(setting.endFrame_)) + 1;
        auto progress = QProgressDialog(tr("Exporting to png files"), QObject::tr("cancel"), 0, 100, this);
        progress.setMinimumDuration(300);
        progress.show();
        for(int i = setting.startFrame_; i <= setting.endFrame_; ++i) {
            QApplication::processEvents();
            QString numStr = QString("%1").arg(i, width, 10, QChar('0'));
            QString ofname = QString("image.") + numStr + "." + QString::fromStdString(ff::format2DToStr(setting.format_));
            // ここから順次出力する。
            // 要するに描画と2Dエクスポートを繰り返せば良い。
            ui->horizontalSliderTime->setValue(i);
            drawAll();
            progress.setValue(100*i/(setting.endFrame_ - setting.startFrame_ + 1));
            QApplication::processEvents();
            ff::exportFile2D(setting.format_, dir.filePath(ofname).toStdString(), qvtkWidget_->customGetRenderWindow());
        }
        progress.close();
    // PNGエクスポート終わり




    } else if (setting.format_ == ff::FORMAT2D::OGV) {
        auto writer = vtkSmartPointer<vtkOggTheoraWriter>::New();
        writer->SubsamplingOn();
        writer->SetQuality(2);
        RecordWithProgress(writer, setting, qvtkWidget_->customGetRenderWindow(),
                           [=](int i){
                                ui->horizontalSliderTime->setValue(i);
                                drawAll();
                            }
        );

//        writer->SetFileName(setting.output_.absoluteFilePath().toStdString().c_str());
//        writer->SetRate(setting.fps_);
//        writer->SetQuality(2);
//        auto w2i = vtkSmartPointer<vtkWindowToImageFilter>::New();
//        w2i->SetInput(qvtkWidget_->customGetRenderWindow());
//        writer->SetInputConnection(w2i->GetOutputPort());
//        writer->Start();
//        // ビデオファイル書き出しの場合、並列化できる部分は無い。
//        // プログレスとキャンセル用のdialogを出しておく
//        bool stopFlag = false;
//        QProgressDialog pd(tr("Capturing pictures"), tr("cancel"), 0, setting.endFrame_ - setting.startFrame_ + 1);
//        pd.show();
//        for(int i = setting.startFrame_; i <= setting.endFrame_; ++i) {
//            if(stopFlag) break;
//            ui->horizontalSliderTime->setValue(i);
//            QApplication::processEvents();
//            draw();
//            QApplication::processEvents();
//            w2i->Modified();
//            writer->Write();
//            QApplication::processEvents();
//            pd.setValue(i);
//            if(pd.wasCanceled()) stopFlag = true;
//        }
//        if(!stopFlag) writer->End();
//        pd.close();


#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    } else if (setting.format_ == ff::FORMAT2D::AVI) {
        auto writer = vtkSmartPointer<vtkAVIWriter>::New();
        writer->SetQuality(2);
        RecordWithProgress(writer, setting, qvtkWidget_->customGetRenderWindow(), [=](int i){
            ui->horizontalSliderTime->setValue(i);
			drawAll();
        });
        return;
    } else if (setting.format_ == ff::FORMAT2D::MP4) {
        auto writer = vtkSmartPointer<vtkMP4Writer>::New();
        RecordWithProgress(writer, setting, qvtkWidget_->customGetRenderWindow(), [=](int i){
            ui->horizontalSliderTime->setValue(i);
			drawAll();
        });
#endif
    } else {
        GMessageBox::warning(this, tr("This picture/movie file format is not supported"));
        return;
    }

    // ここでexportしたファイルのサイズが0なら失敗を警告する
    if(setting.output_.size() <= 0) {
        std::stringstream ss;
        ss << tr("Movie file encoding failed (format = ").toStdString() << ff::format2DToStr(setting.format_)
           << tr("). Try another movie format like OGV.").toStdString();
        GMessageBox::warning(this, QString::fromStdString(ss.str()));
    }

    return;
}



// 現時刻(tCurrent-dt, tCurrent)の飛跡を描画
void tjp::TrajectoryPane::drawAll()
{
    // Shadowが有効化されていたら警告を出して何もせずにreturn. 線の影を計算しようとしてsegvするから。
    if(!renderer_ || LightInfo::fromRenderer(renderer_).shadowEnabled()) {
        GMessageBox::warning(this, tr("The particle trajectories are not drawn because the shadowing are enabled."));
        return;
    }

    for(const auto &pwid: pconfWidgets_) this->draw(pwid->particleType());

    updateQVTKWidget(true);
}

void tjp::TrajectoryPane::draw(const std::string &particle)
{

    // particleSettingを更新する。
    for (const auto &pw: pconfWidgets_) {
        const std::string &ptype = pw->particleType();
        if(ptype != particle) continue;
        auto it = particleSettingMap_.find(ptype);
        assert(it != particleSettingMap_.cend());
        it->second = pw->particleSetting();
    }

    // とりあえずレンダラに存在する現存する対応する粒子種の軌道アクターは全削除
    auto particleActorIt = trajectoryActorMap_.find(particle);
    if(particleActorIt != trajectoryActorMap_.cend()) {
        for(const auto &actor: particleActorIt->second) {
            renderer_->RemoveActor(actor);
        }
        trajectoryActorMap_.erase(particleActorIt);
    }


    // sliderが最小値なら描画なし
    if(ui->horizontalSliderTime->value() == ui->horizontalSliderTime->minimum()) {
        updateQVTKWidget(true);
        return;  // これは異常ではない(正常動作)のでtrueを返す。
    }

    // ここから描画ルーチン
    double tmin = (tCurrent_ - dt_ < 0) ? 0 :tCurrent_ - dt_;
    double tmax = tCurrent_;
    if(tmin >= tmax) {
        if(cgviewDataFile_.hasTimeInfo()) {
            // 時間情報ありなら或る時間１点のみのデータなので警告を出して描画しない
            GMessageBox::warning(this, tr("Tracks cannot be drawn because there is only one time point."));
            return;
        } else {
            // 時間情報なしならtmaxは最大値をセット
            tmax = phys::MAX_TIME;
        }
    }
    // 飛跡を切らずに伸ばす場合はtminを０にすれば良い
    if(ui->checkBoxExtendTracks->isChecked()) tmin = 0;

    // ここからActor作成
    for(auto &historyPair: cgviewDataFile_.histories()) {
        // ヒストリフィルターで除去指定されていないか判定する。
        bool isValidHistory = targetRanges_.empty();  // 本来初期値はfalseだがターゲット指定範囲なしならtrue
        // historyPair.first: ヒストリ番号、　second: ヒストリ構造体
        for(const auto &range: targetRanges_) {
            if(range.first <= historyPair.first && historyPair.first <= range.second) {
                isValidHistory = true;
                break;
            }
        }
        if(!isValidHistory) continue;

        // ここからvtkActor作成. actorはTrajectoryごとに1個作成する。
        cgv::History &history = historyPair.second;

        auto trajectoryIt = history.trajectoryMap_.find(particle);
        if(trajectoryIt == history.trajectoryMap_.cend()) continue;

        auto it = particleSettingMap_.find(particle);
        assert(it != particleSettingMap_.cend());
        const ParticleSetting& ps = it->second;
        if(!ps.enabled_) continue;

        // trajectoryPair.secondがvector<Trajectory>なのでここでTrajectory単位並列化
        auto tinfo = TrajectoryCreatingWorker::info();
        tinfo.numThreads = ui->checkBoxParallel->isChecked() ? guiConfig_->cuiConfig.numThread : 0;
        tinfo.numTargets = trajectoryIt->second.size();
        //            mDebug() << "Num targets ===" << tinfo.numTargets;
        //            utils::SimpleTimer tm;
        //            tm.start();
        tinfo.quiet = true;
        std::vector<vtkSmartPointer<vtkActor>> actorVec
                = ProceedOperation<TrajectoryCreatingWorker>(tinfo, tmin, tmax, ps, trajectoryIt->second);
        //            tm.stop();
        //            mDebug() << "Creating actors done in ===" << tm.musec();

        auto trajectoryItr = trajectoryActorMap_.find(particle);
        if(trajectoryItr == trajectoryActorMap_.cend()) {
            trajectoryActorMap_.emplace(particle, std::move(actorVec));
        } else {
            trajectoryItr->second.insert(trajectoryItr->second.begin(),
                                         std::make_move_iterator(actorVec.begin()),
                                         std::make_move_iterator(actorVec.end()));
        }
    }  // ヒストリループ終わり

    // 追加するのは今回のparticle対応ぶんだけ
    auto actorIt = trajectoryActorMap_.find(particle);
    if(actorIt != trajectoryActorMap_.cend()) {
        for(const auto &actor: actorIt->second) {
            renderer_->AddActor(actor);
        }
    }
}


