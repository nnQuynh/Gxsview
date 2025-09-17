/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "tcpcommunicator.hpp"

#include <QByteArray>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTextStream>
#include <QTimer>


#include "core/utils/message.hpp"
#include "core/utils/string_utils.hpp"
#include "gui/io/commandclass.hpp"

namespace {
    constexpr int MAX_LEN = 100;
    constexpr int MAX_QUEUE = 100;
}



TcpCommunicator::TcpCommunicator(int port, QStringList allowedIpList)
    : QObject(nullptr), server_(nullptr), socket_(nullptr), port_(port),
      allowedHosts_(std::vector<QHostAddress>{QHostAddress("127.0.0.1")})
{
    qRegisterMetaType<QString>("QString");
    qRegisterMetaType<QTcpSocket*>("QTcpSocket*");
    for(const auto &str: allowedIpList) allowedHosts_.emplace_back(QHostAddress(str));
    server_ = new QTcpServer(this);
    connect(server_, &QTcpServer::newConnection, this, &TcpCommunicator::establishConnection);
}


void TcpCommunicator::startListen()
{
    if(!server_ || port_ < 0) return;
    mDebug() << "Start TCP server, port =" << port_;
    auto flag = server_->listen(QHostAddress::Any, port_);
    if(!flag) throw std::runtime_error("Failed to start TCP port listen");
}


void TcpCommunicator::handleCommandResult(QTcpSocket *socket, QString result)
{
    if(socket_ != socket || !socket_) return;
    writeToSocket(result);
}

bool TcpCommunicator::isAllowedHost(const QHostAddress &address)
{
    for(const QHostAddress &allowed: allowedHosts_) {
        if(allowed.isEqual(address, QHostAddress::TolerantConversion)) return true;
    }
    mWarning() << "TCP connection from denied host =" << address.toString();
    return false;
}

void TcpCommunicator::writeToSocket(const QString &str)
{
    if(socket_) {
        if(socket_->isOpen()) {
            QTextStream out(socket_);
            out << str;
            out.flush();
        }
    }
}


void TcpCommunicator::establishConnection()
{
    QTcpSocket *tmpSocket = server_->nextPendingConnection();
    if(!isAllowedHost(tmpSocket->peerAddress())) return;
    if(!socket_) {
        socket_ = tmpSocket;
        mDebug() << "New TCP request from " << socket_->peerAddress().toString();
        connect(socket_, &QTcpSocket::disconnected, socket_, &QTcpSocket::deleteLater);
        connect(socket_, &QTcpSocket::disconnected, this, &TcpCommunicator::clearConnection);
        connect(socket_, &QTcpSocket::readyRead, this, &TcpCommunicator::readFromSocket);

        mDebug() << "Connection established";
        writeToSocket("Gxsview tcp server\n");
    } else {

        if(tmpSocket) {
            connect(tmpSocket, &QTcpSocket::disconnected, tmpSocket, &QTcpSocket::deleteLater);
            mWarning() << "New TCP connection from " << tmpSocket->peerAddress().toString()
                       << " but already connected to " << socket_->peerAddress().toString();
            QDataStream out(tmpSocket);
            out << "TCP socket busy (aleady connected to ." << socket_->peerAddress().toString() << ")";
        }
    }
}


void TcpCommunicator::readFromSocket()
{
    QByteArray data = socket_->readAll();
    auto dataString = QString::fromUtf8(data);
    QStringList inputs = dataString.split("\n", Qt::SkipEmptyParts);
    if(!inputs.empty()){
        for(int i = 0; i < inputs.size(); ++i) {
            const QString &input = inputs.at(i);
            QString errorMessage = "";
            if(input.isEmpty()) {
                continue;
            } else if(i >= MAX_QUEUE) {
                errorMessage = QString("Command queue is full. Following is ignored.");
                mWarning() << errorMessage;
                writeToSocket(CommandClass::NG() + errorMessage);
                break;
            } else if(input.size() > MAX_LEN) {
                errorMessage = QString("Too long command. Command = ") + inputs.at(i);
                mWarning() << errorMessage;
                writeToSocket(CommandClass::NG() + errorMessage);
                continue;
            }

            // ここでコマンドとパラメータを分ける。
            QString command;
            QStringList params;
            auto eqPos = input.indexOf('=');
            if(eqPos < 0) {
                command = input;
            } else {
                command = input.mid(0, eqPos);
                auto paramStr = input.mid(eqPos+1);
                if (!paramStr.isEmpty()) params = paramStr.split(',', Qt::KeepEmptyParts);
            }

            // ここまででコマンドとパラメータが分けられたのでパラメータは引用符を外す
            for(QString & str: params) {
                str = QString::fromStdString(utils::dequote(str.toStdString(), true));
            }
            emit dataReceived(socket_, command, params);
        }
    }
}

void TcpCommunicator::clearConnection()
{
    // socket_自体の開放はdeleteLaterで実施するのでここではnull埋めするだけ。
    // socketDeleteシグナルにコネクトされている他のslotに遅れて実施するためQtimerを使う
    mDebug() << "Disconnected.";
    QTimer::singleShot(10, [=](){socket_ = nullptr;});
}
