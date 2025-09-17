/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "guiutils.hpp"

#include <regex>
#include <sstream>

#include <QColorDialog>
#include <QPalette>
#include <QFontDialog>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QTimer>

#include "core/utils/string_utils.hpp"
#include "core/utils/message.hpp"

#ifndef ENABLE_GUI
std::ostream &operator <<(std::ostream &os, const QString &qstr)
{
    os << qstr.toStdString();
    return os;
}

#endif

gutils::OpenGLInfo gutils::getOpenGLInfo()
{
	OpenGLInfo glInfo;
	auto context = QOpenGLContext::currentContext();

    std::shared_ptr<QOpenGLContext> tmpContext;
    // contextがnullptrの場合、openGL未対応か単にcontext未生成かわからないので手動生成を試みる。
    if(!context) {
        tmpContext = std::make_shared<QOpenGLContext>(nullptr);
        tmpContext->setFormat(QSurfaceFormat::defaultFormat());
        tmpContext->create();
        tmpContext->makeCurrent(0);

        mWarning() << "context is valid===" << tmpContext->isValid();
        mWarning() << "context is null ===" << (tmpContext.get() == nullptr);
        mWarning() << "current context pointer ===" << tmpContext.get();

        mDebug() << "vendor tmpContext ===" << tmpContext->functions()->glGetString(GL_VENDOR);
//        context = tmpContext.get();
        context = QOpenGLContext::currentContext();
        if(!context) {
            mWarning() << "Context not exists";
        } else {
            mWarning() << "Context exists";
        }
        mWarning() << "current context pointer2 ===" << context;
//        auto funcs = tmpContext->functions();
//        auto vend = reinterpret_cast<const char*>(funcs->glGetString(GL_VENDOR));
//        mDebug() << vend;
    }

    if(!context) {
		mWarning() << "OpenGL version detection failed(no context).";
	} else {
		auto functions = context->functions();
		glInfo.vendor = reinterpret_cast<const char*>(functions->glGetString(GL_VENDOR));
		glInfo.renderer = reinterpret_cast<const char*>(functions->glGetString(GL_RENDERER));
		glInfo.versionStr = reinterpret_cast<const char*>(functions->glGetString(GL_VERSION));
		utils::trim(&glInfo.versionStr);
		glInfo.isMesa = std::regex_search(glInfo.versionStr, std::regex("mesa", std::regex_constants::icase));

		// stodは文字列の数値化に失敗した場合例外が出るのでtry-catchする。
		try {
			auto versionNumberStr = utils::splitString(" (-:", glInfo.versionStr).front();
			double versionValue = std::stod(versionNumberStr);
			glInfo.version = versionValue;
		} catch (std::exception &e) {
            (void)e;
			glInfo.version = -1;
		}
	}

//    if(tmpContext) tmpContext.reset();
	return glInfo;
}

std::string gutils::OpenGLInfo::toString() const
{
	std::stringstream ss;
	ss << "OpenGL vendor: " << vendor << " "
	   << "renderer: " << renderer << " "
	   << "version: " << versionStr;
	return ss.str();
}


void gutils::chooseAndSetFont(QWidget *parent, QFont *font, QPushButton *button)
{
	QFontDialog qfd(*font, parent);

	//qfd.resize(->width(), this->height());
	auto result = qfd.exec();
	if(result == QDialog::Accepted) {
		*font = qfd.selectedFont();
		button->setText(simpleFontString(font->toString()));
	}
}

QString gutils::simpleFontString(const QString &fontString)
{
	auto params = fontString.split(',');
	// フォント文字列の0,1, 10を残す
	assert(params.size() >= 2);
	if(params.size() >= 11) {
		return params.at(0) + " " + params.at(1) + " " + params.at(10);
	} else {
		return params.at(0) + " " + params.at(1);
	}
}

void gutils::setWidgetColor(const QColor &color, QWidget *widget)
{
	// ※ CSS設定はpaletteに優先するので、テーマで指定されている場合はpaletteによる変更が効かない。
	QPalette palette = widget->palette();
	palette.setColor(QPalette::Window, color);
	widget->setPalette(palette);
	widget->setStyleSheet("background:" + color.name() + ";");
}

#include <regex>
QColor gutils::getWidgetColor(const QWidget *widget)
{
	std::smatch sm;
	std::string cssStr = widget->styleSheet().toStdString();
	if(std::regex_search(cssStr, sm, std::regex("background *: *(#[0-9a-fA-F]+) *;"))) {
		std::string colName = sm.str(1);
		if(!colName.empty()) return QColor(QString::fromStdString(utils::trimmed(colName)));
	}
	return QColor(Qt::white);
}

QColor gutils::chooseAndSetColor(QWidget *parent, const QColor &col, QWidget *widget)
{
    QColor initial = (col.isValid()) ?  col : QColor(Qt::white);
	// parentを設定するとmodalityなど適当にやってくれるので都合が良い。
    auto tmpColor = QColorDialog::getColor(initial, parent, QString(), QColorDialog::ShowAlphaChannel);
	if(tmpColor.isValid()) {
        setWidgetColor(tmpColor, widget);
        return tmpColor;
    } else {
        return col;
    }
}



#include <QMessageBox>
void gutils::checkOpenGLEnv(bool verbose)
{
    // QVTKOpenGLWidgetが可視状態になるまではQOpenGLContext::currentContextはnullptr
    // なのでイベントループに入ってからチェックを実行する。
    // イベントループ内でのwidgetのshowとopenGLチェックの実行順序は不定なので
    // 再度イベントループに入ってから実行するようにQTimer::singleShotは入れ子にする。
    QTimer::singleShot(100, [=](){
        QTimer::singleShot(100, [=](){
            constexpr double REQUIRED_OPENGL_VERSION = 2.0;
            constexpr double REQUIRED_MESA_VERSION = 3.2;

            //            std::cout << "Start OpenGL check!!!!!!";
            auto glinfo = gutils::getOpenGLInfo();
            if((glinfo.isMesa && glinfo.version < REQUIRED_MESA_VERSION)||(glinfo.version < REQUIRED_OPENGL_VERSION)) {
                QString message = QObject::tr("OpenGL version");
                message += (glinfo.version < 0) ? "(Not found) " :  "(=" + QString::number(glinfo.version) + ") ";
                message += QObject::tr("does not meet the requirement.");
                message += "<ul>";
                message += "<li> > " + QString::number(REQUIRED_OPENGL_VERSION, 'f', 1) + " for hardware or</li>"
                    +  "<li> > " + QString::number(REQUIRED_MESA_VERSION, 'f', 1) + " for mesa.</li>";
                message += "</ul>";
                message += QObject::tr("3D geometry and xs viewer may not work precisely.<br><br>");
                message += QString("System OpenGL info:<br>");
                if(glinfo.version < 0) {
                    message += "Not available.";
                } else {
                    message += " vendor = "   + QString::fromStdString(glinfo.vendor) + "<br>"
                        + " renderer = " + QString::fromStdString(glinfo.renderer) + "<br>"
                        + " version = "  + QString::fromStdString(glinfo.versionStr);
                }
                QMessageBox::warning(Q_NULLPTR, QObject::tr("warning"), message);
            } else {
                if(verbose) {
                    mDebug() << "OpenGL version " << (glinfo.version < 0 ? "(Not found) " : QString::number(glinfo.version));
                    if(glinfo.version < 0) {
                        mDebug() << "OpenGL info: Not available.";
                    } else {
                        mDebug() << "OpenGL info: \n"
                                 << " vendor = "   + QString::fromStdString(glinfo.vendor) << "\n"
                                 << " renderer = " + QString::fromStdString(glinfo.renderer) << "\n"
                                 << " version = "  + QString::fromStdString(glinfo.versionStr);
                    }
                }
            }
        });
    });
}


#include "gui/guiglobals.hpp"
#include <QFileInfo>
QString gutils::stateFileName(const QString &inputFileName)
{
    return inputFileName + "." + global::STATEFILE_SUFFIX;
//    QString baseNameString = QFileInfo(inputFileName).completeBaseName();
//    return  baseNameString.isEmpty() ? "" : baseNameString + "." + global::STATEFILE_SUFFIX;

}

bool gutils::isStateFileName(const QString &fileName)
{
    std::string suffix = QFileInfo(fileName).suffix().toStdString();
    return  suffix == global::STATEFILE_SUFFIX || suffix == global::STATEFILE_SUFFIX2;
}

QString gutils::inputFileName(const QString &stateFileName)
{
    // stateファイルかどうかチェックする
    if(isStateFileName(stateFileName)) {
        int lastPoint = stateFileName.lastIndexOf(".");
        return stateFileName.left(lastPoint);
    } else {
        throw std::invalid_argument(stateFileName.toStdString() + " is not a state file.");
    }
}
