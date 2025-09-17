/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TCPCOMMUNICATOR_HPP
#define TCPCOMMUNICATOR_HPP

#include <deque>
#include <vector>
#include <QHostAddress>
#include <QObject>
#include <QString>
#include <QStringList>


class QTcpServer;
class QTcpSocket;

class TcpCommunicator : public QObject
{
    Q_OBJECT
public:
    explicit TcpCommunicator(int port, QStringList allowedIpList);

public slots:
    void startListen();
    void handleCommandResult(QTcpSocket* socket, QString result);

signals:
    void stopReady();
    void dataReceived(QTcpSocket*, QString, QStringList);

private:
    QTcpServer *server_;
    QTcpSocket *socket_;
    int port_;
    std::vector<QHostAddress> allowedHosts_;
    bool isAllowedHost(const QHostAddress &address);
    void writeToSocket(const QString &str);
private slots:
    void establishConnection();
    void readFromSocket();
    void clearConnection();

};

#endif // TCPCOMMUNICATOR_HPP
