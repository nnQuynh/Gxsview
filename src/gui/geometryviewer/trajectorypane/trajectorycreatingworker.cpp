/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "trajectorycreatingworker.hpp"

#include <vtkCellData.h>  // for coloring

#include "core/image/color.hpp"

namespace {

// [source.first, source.second]間のvalueを [target.first, target.second]間の値に変換する
double GetEquivalentTargetValue(const std::pair<double, double> &sourceRange,
                     const std::pair<double, double> &targetRange,
                     double value, bool useLog = false)
{
    if(sourceRange.first >= sourceRange.second || targetRange.first >= targetRange.second) return 1;
    if(!useLog) {
        return targetRange.first + (value - sourceRange.first)
                *(targetRange.second - targetRange.first)/(sourceRange.second - sourceRange.first);
    } else {
        return targetRange.first + (std::log(value) - std::log(sourceRange.first))
                *(targetRange.second - targetRange.first)/(std::log(sourceRange.second) - std::log(sourceRange.first));
    }
}

}  // end anonymous namespace


OperationInfo TrajectoryCreatingWorker::info()
{
    std::string title = QObject::tr("Progress").toStdString();
    std::string operatingText = QObject::tr("Creating trajectories ").toStdString();
    std::string cancelingText = QObject::tr("Waiting for the subthreads to finish ").toStdString();
    std::string cbuttonLabel = QObject::tr("Cancel").toStdString();
    return OperationInfo(title, operatingText, cancelingText, cbuttonLabel);
}


// 時刻tmin_からtmax_の間の飛跡actorを作る。
void TrajectoryCreatingWorker::impl_operation(size_t index, int threadNumber, TrajectoryCreatingWorker::result_type *results)
{
    (void) threadNumber;
    // trajectories_のi番目要素に対してactorを作成する。
    auto points = vtkSmartPointer<vtkPoints>::New() ;
    auto lines = vtkSmartPointer<vtkCellArray>::New();
    const std::vector<cgv::TrackSegment> &segments = trajectories_.at(index).trackSegments_;


    auto colors = vtkSmartPointer<vtkUnsignedCharArray>::New();
    colors->SetNumberOfComponents(4);

    // segment端点が１個なら線を作れないので飛ばす。
    if(segments.size() == 1) return;   

    for(size_t i = 0; i < segments.size(); ++i) {
        auto pointsCount = points->GetNumberOfPoints();
        const cgv::TrackSegment &segment = segments.at(i);
//        mDebug() << "current segment time ===" << segment.time_;
        if(segment.energy_ < particleSetting_.energyFilter_.first
                || segment.energy_ > particleSetting_.energyFilter_.second
                || segment.weight_ < particleSetting_.weightFilter_.first
                || segment.weight_ > particleSetting_.weightFilter_.second) continue;

        if(segments.at(i).time_ >= phys::MAX_TIME) {
            // 時間情報なし
            points->InsertNextPoint(segments.at(i).pos_.x(), segments.at(i).pos_.y(), segments.at(i).pos_.z());
        } else if(i != 0 && segments.at(i-1).time_ >= segments.at(i).time_) {
            // 時間が同じか逆行している場合その点は追加しない
            continue;
        } else if(i != segments.size()-1 && segments.at(i).time_ <= tmin_ && tmin_ < segments.at(i+1).time_) {
            // １．segments(i)が時間窓下限未満でかつ次のsegmentが時間窓に入る場合
            //   setments(i)が (-∞, tmin] でsegments(i+1)が (tmin,)の場合、
            //   segments(i)ではなく、時刻tminに補間した位置を適用する。
            double w1 = (segments.at(i+1).time_ - tmin_)/(segments.at(i+1).time_ - segments.at(i).time_);
            math::Point pt = w1*segments.at(i).pos_ + (1-w1)*segments.at(i+1).pos_;
            points->InsertNextPoint(pt.x(), pt.y(), pt.z());




        } else if (tmin_ < segments.at(i).time_ && segments.at(i).time_ < tmax_) {
            // ２．setmengs(i)が時間窓(tmin, tmax)に入る場合
            //   そのまま位置を追加する。
            points->InsertNextPoint(segments.at(i).pos_.x(), segments.at(i).pos_.y(), segments.at(i).pos_.z());
        } else if(i != 0 && segments.at(i-1).time_ <tmax_ && segments.at(i).time_ >= tmax_) {
            // ３．segments(i)が時間窓上限(tmax)を越える場合
            //   segments(i-1)が(,tmax)で、segments(i)が(tmax,)での場合、
            //   時刻tmaxに補間した位置を適用する。

            double w1 = (segments.at(i).time_ - tmax_)/(segments.at(i).time_ - segments.at(i-1).time_);
            math::Point pt = w1*segments.at(i-1).pos_ + (1-w1)*segments.at(i).pos_;
            points->InsertNextPoint(pt.x(), pt.y(), pt.z());
        }

        // 線要素が追加された場合色データも追加する。
        if(particleSetting_.colorSource_ != tjp::ParticleSetting::COLOR_SOURCE::NONE && pointsCount != points->GetNumberOfPoints()) {

            double factor = 255;
            if(particleSetting_.colorSource_ == tjp::ParticleSetting::COLOR_SOURCE::WEIGHT) {
                factor = GetEquivalentTargetValue(particleSetting_.colorSourceRange_, particleSetting_.colorTargetRange_, segments.at(i).weight_, true);
            } else if(particleSetting_.colorSource_ == tjp::ParticleSetting::COLOR_SOURCE::ENERGY) {
                factor = GetEquivalentTargetValue(particleSetting_.colorSourceRange_, particleSetting_.colorTargetRange_, segments.at(i).energy_, false);
            }
            factor /= 255.0;

            if(particleSetting_.colorTarget_ == tjp::ParticleSetting::COLOR_TARGET::BRIGHTNESS) {
                // 明度を対数尺で設定する。
                colors->InsertNextTuple4( factor*particleSetting_.color_.red(),
                                          factor*particleSetting_.color_.green(),
                                          factor*particleSetting_.color_.blue(), 255);
            } if(particleSetting_.colorTarget_ == tjp::ParticleSetting::COLOR_TARGET::SATURATION) {
                // 彩度を変化
                std::array<double,3> hsvF = img::Color::rgbFTohsvF(particleSetting_.color_.redF(), particleSetting_.color_.greenF(), particleSetting_.color_.blueF());
                hsvF[1] *= factor;
                std::array<double, 3> rgbF = img::Color::hsvFToRgbF(hsvF[0], hsvF[1], hsvF[2]);
                colors->InsertNextTuple4(rgbF[0]*255, rgbF[1]*255, rgbF[2]*255, 255);
            } else if (particleSetting_.colorTarget_ == tjp::ParticleSetting::COLOR_TARGET::OPACITY) {
                // 透明度を変化
                colors->InsertNextTuple4( particleSetting_.color_.red(),
                                          particleSetting_.color_.green(),
                                          particleSetting_.color_.blue(), 255*factor);
            }
        }


    }

    // 有効点数が２未満なら線を作れないので飛ばす
    if(points->GetNumberOfPoints() < 2) return;

    for (unsigned int i = 0; i < points->GetNumberOfPoints()-1; i++) {
        auto line = vtkSmartPointer<vtkLine>::New();
        // setIDの第一引数０が始点、１が終点で、
        // 第二引数が対応する点のindex番号
        line->GetPointIds()->SetId(0, i);
        line->GetPointIds()->SetId(1, i + 1);
        lines->InsertNextCell(line);
    }
    // Create a polydata to store everything in
    auto linesPolyData = vtkSmartPointer<vtkPolyData>::New();

    // Add the points to the dataset
    linesPolyData->SetPoints(points);
    linesPolyData->SetLines(lines);
    if(particleSetting_.colorSource_ != tjp::ParticleSetting::COLOR_SOURCE::NONE) {
        linesPolyData->GetCellData()->SetScalars(colors);
    }
    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();;
    mapper->SetInputData(linesPolyData);
    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetLineWidth(particleSetting_.lineWidth_);

    // 色セット（ウェイト、エネルギーを使用しない場合）
    if(particleSetting_.colorSource_ == tjp::ParticleSetting::COLOR_SOURCE::NONE) {
        actor->GetProperty()->SetColor(particleSetting_.color_.redF(),
                                       particleSetting_.color_.greenF(),
                                       particleSetting_.color_.blueF());
    }
    results->emplace_back(actor);
}


