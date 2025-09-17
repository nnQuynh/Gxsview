/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "checkglmessagecatalogue.hpp"


MessageCatalogue::MessageCatalogue() {}

void MessageCatalogue::updateMessages(const QString &langName)
{
    auto it = messages_.find(langName);
    if(it != messages_.end()) return;
    messages_[langName] = createMessageMap();
}

QString MessageCatalogue::getMessage(const QString &langName, OGL result)
{
    if(messages_.find(langName) == messages_.end()) updateMessages(langName);
    return messages_.at(langName).at(result);
}

std::map<OGL, QString> MessageCatalogue::createMessageMap()
{
#ifdef CREATE_PHITSVIEW
    QString exeName = "phig3d";
#else
    QString exeName = "gxsview";
#endif

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    exeName += ".exe";
#endif

    QString OK_MESSAGE = tr("OK. Nothing to do.");
    QString NOT_FOUND = tr("OpenGL library not found.");
    QString COPY_DLL = tr("Copy \"mesa\\opengl32.dll\" to the same folder as ") + exeName;
    QString SET_MESA_GL_VERSION = tr("Set the environment variable MESA_GL_VERSION_OVERRIDE to 3.2");
    QString MESA_VERSION_INVALID = tr("Mesa3D version does not meet the requirements");
    QString OPENGL_VERSION_INVALID = tr("OpenGL version does not meet the requirements");
    QString INSTALL_MESA_LINUX = tr("Install mesa library package. Ex. \"sudo apt install libegl1-mesa\" for ubuntu linux. ");
    QString SET_LIBGL_ALWAYS_SOFTWARE = tr("Set the environment variable LIBGL_ALWAYS_SOFTWARE=1.");
    QString ENABLE_ENVS = tr("Logout or reboot to enable the environment variable");

#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
	Q_UNUSED(INSTALL_MESA_LINUX);
	Q_UNUSED(SET_LIBGL_ALWAYS_SOFTWARE);
    std::map<OGL, QString> messageMap {
        {OGL::OK, OK_MESSAGE},
        {OGL::OPENGL_NOT_FOUND,     NOT_FOUND              + "\n 1. " + COPY_DLL + "\n 2. " + SET_MESA_GL_VERSION + "\n 3. " + ENABLE_ENVS},
        {OGL::INVALID_VERSION,      OPENGL_VERSION_INVALID + "\n 1. " + COPY_DLL + "\n 2. " + SET_MESA_GL_VERSION + "\n 3. " + ENABLE_ENVS},
        {OGL::INVALID_VERSION_MESA, MESA_VERSION_INVALID   + "\n 1. " + COPY_DLL + "\n 2. " + SET_MESA_GL_VERSION + "\n 3. " + ENABLE_ENVS}
    };
#elif defined(__APPLE__)
    std::map<OGL, QString> messageMap {
        {OGL::OK, OK_MESSAGE},
        {OGL::OPENGL_NOT_FOUND,tr("Not implemented yet.")},
        {OGL::INVALID_VERSION,tr("Not implemented yet.")},
        {OGL::INVALID_VERSION_MESA,tr("Not implemented yet.")}
    };
#else
    Q_UNUSED(COPY_DLL);
    Q_UNUSED(SET_MESA_GL_VERSION);
    Q_UNUSED(ENABLE_ENVS);
    std::map<OGL, QString> messageMap {
        {OGL::OK, OK_MESSAGE},
        {OGL::OPENGL_NOT_FOUND, NOT_FOUND + "\n 1. " + INSTALL_MESA_LINUX + "\n 2." + SET_LIBGL_ALWAYS_SOFTWARE},
        {OGL::INVALID_VERSION, OPENGL_VERSION_INVALID + "\n 1. " + INSTALL_MESA_LINUX + "\n 2. " + SET_LIBGL_ALWAYS_SOFTWARE},
        {OGL::INVALID_VERSION_MESA, MESA_VERSION_INVALID + "\n " + SET_LIBGL_ALWAYS_SOFTWARE}
    };
#endif

    return messageMap;
}
