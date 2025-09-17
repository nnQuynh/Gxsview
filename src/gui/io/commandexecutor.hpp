/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef COMMANDEXECUTOR_HPP
#define COMMANDEXECUTOR_HPP
#include <functional>
#include <memory>
#include <map>
#include <QObject>
#include <QStringList>
#include <QStringList>
#include <QTcpSocket>
#include <QThread>
#include "gui/io/tcpcommunicator.hpp"

#include "gui/io/commandclass.hpp"



class TcpCommunicator;
class MainWindow;

class CommandExecutor : public QObject
{
    Q_OBJECT
public:

    explicit CommandExecutor(QObject *parent,
                             int port,
                             const QStringList &allowedList,
                             MainWindow *mainWindow);
    ~CommandExecutor();

public slots:
    void startTcpServer();


signals:
    void stopReady();
    void returnCommandResult(QTcpSocket* socket, QString result);

private:
    std::unique_ptr<TcpCommunicator> tcpCom_;
    std::map<QString, CommandClass> commandFuncMap_;
    std::map<QString, CommandClass> createCommandFuncs(MainWindow *mainWindow);
    void executeCommand(QTcpSocket *socket, const QString &command, const QStringList &params);

};

#endif // COMMANDEXECUTOR_HPP
