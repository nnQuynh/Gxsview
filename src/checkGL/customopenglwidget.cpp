/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "customopenglwidget.hpp"

#include <array>
#include <cmath>
#include <vector>
//#if defined(__APPLE__)
//    #include <OpenGL/glu.h>
//#else
//    #include <GL/glu.h>
//#endif
#include <QDebug>


namespace {
constexpr double PI_F = 3.14159265359;
constexpr int dTheta = 3;

constexpr double outerRadius = 0.6, innerRadius = 0.35;
constexpr int DIV = 32;

constexpr double XOFFSET = 0.4*outerRadius;

//double radians(int deg) {return deg/180.0*PI_F;}
int normalizedAngle(int angle)
{
    if(std::abs(angle) > 360) angle = angle%360;
    if(angle < 0) angle += 360;
    return angle;
//    while (angle < 0) angle += 360 * 16;
//    while (angle > 360 * 16) angle -= 360 * 16;
//    return angle;
}
}  // end anonymous namespace


CustomOpenGLWidget::CustomOpenGLWidget(QWidget *parent)
    : QOpenGLWidget(parent), angle_(0), timer_(new QTimer(this)), timerInt_(1000)
{
    connect(timer_, &QTimer::timeout, this,
        [=](){
            if(!this->isHidden()) {
                angle_ += dTheta;
                timer_->stop();
                update();
                timer_->start(timerInt_);
            }
        });
}

QSize CustomOpenGLWidget::minimumSizeHint() const {return QSize(50, 50);}
QSize CustomOpenGLWidget::sizeHint() const {return QSize(400, 400);}

void CustomOpenGLWidget::initializeGL()
{
    glClearColor(0,0,0,1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_COLOR_MATERIAL);
}

void CustomOpenGLWidget::resizeGL(int w, int h)
{
    QOpenGLWidget::resizeGL(w, h);
}

const std::vector<std::array<GLdouble, 3>> & getOcharVertices()
{
    constexpr double dT = 2*PI_F/DIV;
    static std::vector<std::array<GLdouble, 3>> vertices;
    if(vertices.empty()) {
        for(int i = 0; i < DIV; ++i) {
            vertices.emplace_back(std::array<GLdouble, 3>{outerRadius*std::cos(dT*i) - 1.8*XOFFSET, outerRadius*std::sin(dT*i), 0});  // vertex on the outer radius
            vertices.emplace_back(std::array<GLdouble, 3>{innerRadius*std::cos(dT*i) - 1.8*XOFFSET, innerRadius*std::sin(dT*i), 0});  // vertex on the inner radius
        }
        vertices.emplace_back(std::array<GLdouble, 3>{outerRadius*std::cos(0) - 1.8*XOFFSET, outerRadius*std::sin(0), 0});
        vertices.emplace_back(std::array<GLdouble, 3>{innerRadius*std::cos(0) - 1.8*XOFFSET, innerRadius*std::sin(0), 0});
    }
    return vertices;
}


constexpr double CAMERA_DISTANCE = 5.0;

struct Camera
{
    double orientation[3] = {0.1, 0.1, 0.1};
    double position[3] = {0, 0, 3};
} cameraData;


void CustomOpenGLWidget::paintGL()
{
    angle_ = normalizedAngle(angle_);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode( GL_PROJECTION );  //  射影行列
    glLoadIdentity();               //  変換行列を初期化
    glScalef(0.8, 0.8, 1.0);
    glRotatef(angle_, 0, 1, 0);

//    // GLU version
//    gluPerspective(30.0,            //  視野角
//        (double)width() / (double)height(),     //  アスペクト比
//        1.0, 100.0);    //  視錐台（近距離・遠距離）
//    gluLookAt(  CAMERA_DISTANCE*std::sin(radians(angle_)),  0,  CAMERA_DISTANCE*std::cos(radians(angle_)),      //  視点位置
//                0.0, 0.0, 0.0,      //  目標
//                0.0, 1.0, 0.0);     //  up方向


    // OKのO
    auto vertices = getOcharVertices();
    glMatrixMode( GL_MODELVIEW );   //  モデルビュー行列
    glLoadIdentity();               //  変換行列を初期化
    glBegin(GL_TRIANGLE_STRIP);
        glColor3f(0.0, 1.0, 0.0);
        for(int i = 0; i < 2*(DIV+1); ++i) glVertex3dv(vertices.at(i).data());
    glEnd();

    // OKのK
    double width = outerRadius - innerRadius;
    glBegin(GL_QUADS);
        glColor3f(0.0, 1.0, 0.0);
        glVertex3f(XOFFSET, outerRadius, 0);
        glVertex3f(XOFFSET, -outerRadius, 0);
        glVertex3f(XOFFSET+width, -outerRadius, 0);
        glVertex3f(XOFFSET+width,  outerRadius, 0);
    glEnd();

    double width2 = width*1.25;
    glBegin(GL_QUADS);
        glColor3f(0.0, 1.0, 0.0);
        glVertex3f(XOFFSET + 2.5*width, outerRadius, 0);
        glVertex3f(XOFFSET + width,  0.5*width2, 0);
        glVertex3f(XOFFSET + width, -0.5*width2, 0);
        glVertex3f(XOFFSET + 2.5*width+width2, outerRadius, 0);
    glEnd();
    glBegin(GL_QUADS);
        glColor3f(0.0, 1.0, 0.0);
        glVertex3f(XOFFSET + 2.5*width, -outerRadius, 0);
        glVertex3f(XOFFSET + 2.5*width+width2, -outerRadius, 0);
        glVertex3f(XOFFSET + width,  0.5*width2, 0);
        glVertex3f(XOFFSET + width, -0.5*width2, 0);
    glEnd();
    glFlush();

}



