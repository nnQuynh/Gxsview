/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CUSTOMOPENGLWIDGET_HPP
#define CUSTOMOPENGLWIDGET_HPP

#include <QMouseEvent>
#include <QMatrix4x4>
#include <QOpenGLWidget>
#include <QTimer>
class CustomOpenGLWidget : public QOpenGLWidget
{
    Q_OBJECT
public:
    explicit CustomOpenGLWidget(QWidget *parent = nullptr);

    QSize minimumSizeHint() const override;
    QSize sizeHint() const override;
    void startTimer(int msec) {timerInt_ = msec; timer_->start(timerInt_);}
    void stopTimer() {timer_->stop();}

protected:
    void initializeGL() override final;
    void resizeGL(int w, int h) override final;
    void paintGL() override final;

private:
    double angle_; // (degrees)
    QTimer *timer_;
    int timerInt_; // timer interval (msec)
};

#endif // CUSTOMOPENGLWIDGET_HPP
