/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "settings.hpp"

#include <memory>
#include <unordered_map>
#include <QLocale>
#include <QSettings>
#include <QString>

#include "core/utils/message.hpp"

namespace {

constexpr char KEY_DIR[] = "dir";
constexpr char KEY_UI_FONT[] = "ui_font";
constexpr char KEY_EDITOR_FONT[] = "editor_font";
constexpr char KEY_GCONFDIALOG_SIZE[] = "gconfdialog_size";
constexpr char KEY_GCONFDIALOG_INDEX[] = "gconfdialog_index";

std::shared_ptr<QFont> currentUiFont;
std::shared_ptr<QFont> currentEditorFont;

void saveFont(const char key[], const QFont &font)
{
    QSettings().setValue(key, font.toString());
}
QFont loadFont(const char key[])
{
    QSettings settings;
    if(settings.contains(key))  {
        QFont font;
        font.fromString(settings.value(key).toString());
        return font;
    } else {
        return QFont();
    }

}

// returns language name in short form like "ja", "en", etc.
QString getShortLangName()
{
    QString systemLocaleName = QLocale::system().name();		// "ja_JP"
    systemLocaleName.truncate(systemLocaleName.lastIndexOf('_')); // "ja"
    return systemLocaleName;
}

std::unordered_map<QString, QFont> createDefaultUiFontMap()
{
    return std::unordered_map<QString, QFont> {
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
        {"ja", QFont("Meiryo UI", 10, QFont::Normal, false)}
#elif defined(__APPLE__)
        // QFont() は .AppleSystemUIFont が指定されるがコイツはblack squareが描画できない
//        std::make_pair("ja", QFont("Hiragino Sans", 11, QFont().weight(), false))
        {"ja", QFont("Apple SD Gothic Neo", 11, QFont::Normal, false)}
#else
        {"ja", QFont("VL ゴシック", 11, QFont::Normal, false)}
#endif
    };
}

}  // end anonymous namespace


void settings::clearSettings() {QSettings().clear();}

// Dir name
QString settings::loadLastOpenedFolderName()
{
    QString dirName;
    QSettings settings;
    if(settings.contains(KEY_DIR)) dirName = settings.value(KEY_DIR).toString();
    return dirName;
}

void settings::saveLastOpenedFolderName(const QString &folderName)
{
    QSettings().setValue(KEY_DIR, folderName);
}


void settings::saveGuiconfigDialogState(int currentIndex, const QSize &sz)
{
    QSettings().setValue(KEY_GCONFDIALOG_SIZE, sz);
    QSettings().setValue(KEY_GCONFDIALOG_INDEX, currentIndex);
}
std::pair<int, QSize> settings::loadGuiconfigDialogState()
{
    QSize sz(0,0);
    int index = 1;
    QSettings settings;
    if(settings.contains(KEY_GCONFDIALOG_SIZE)) sz = settings.value(KEY_GCONFDIALOG_SIZE).toSize();
    if(settings.contains(KEY_GCONFDIALOG_INDEX)) index = settings.value(KEY_GCONFDIALOG_INDEX).toInt();
    return std::make_pair(std::move(index), std::move(sz));
}




// Fonts
void settings::saveUiFont(const QFont &font)
{
    saveFont(KEY_UI_FONT, font);
    *currentUiFont.get() = font;
}

QFont settings::loadUiFont()
{
    if(!currentUiFont) currentUiFont = std::make_shared<QFont>(loadFont(KEY_UI_FONT));
    return *currentUiFont.get();
}

void settings::saveEditorFont(const QFont &font)
{
    saveFont(KEY_EDITOR_FONT, font);
    *currentEditorFont = font;
}

QFont settings::loadEditorFont()
{
    if(!currentEditorFont) currentEditorFont = std::make_shared<QFont>(loadFont(KEY_EDITOR_FONT));
    return *currentEditorFont.get();
}


QFont settings::defaults::uiFont()
{
    // create map key:Language name, value:QFont
    static const auto fontMap = createDefaultUiFontMap();
    auto it = fontMap.find(getShortLangName());
    return (it == fontMap.end()) ? QFont() : it->second;
}

QFont settings::defaults::editorFont()
{
    return uiFont();
}



