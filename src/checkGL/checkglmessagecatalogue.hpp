/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MESSAGECATALOGUE_HPP
#define MESSAGECATALOGUE_HPP

#include <map>
#include <QObject>
#include <QString>

enum class OGL {OK, OPENGL_NOT_FOUND, INVALID_VERSION, INVALID_VERSION_MESA};

class MessageCatalogue : QObject
{
    Q_OBJECT
public:
    MessageCatalogue();

    void updateMessages(const QString &langName);
    QString getMessage(const QString &langName, OGL result);

private:
    /*
 * メッセージカタログコンテナがキーとすべき値
 * ・言語名 (動的生成)
 * ・診断結果(enum::OGL)
 * 値
 * ・診断結果をうけたメッセージ
 */
    std::map<OGL, QString> createMessageMap();
    std::map<QString, std::map<OGL, QString>> messages_;
};

#endif // MESSAGECATALOGUE_HPP
