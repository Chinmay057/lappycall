#include "websocket_server.h"
#include "json_parser.h"

#include <QWebSocketServer>
#include <QWebSocket>
#include <QNetworkInterface>
#include <QHostAddress>
#include <QUdpSocket>
#include <QTimer>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include <utility>

WebSocketServer::WebSocketServer(quint16 port, QObject *parent)
    : QObject(parent), m_port(port), m_server(nullptr), m_udpSocket(nullptr), m_broadcastTimer(nullptr) {
}

WebSocketServer::~WebSocketServer() {
    stopServer();
}

bool WebSocketServer::startServer() {
    if (m_server)
        return true;

    // Start WebSocket Server
    m_server = new QWebSocketServer(QStringLiteral("Lappycall Server"), QWebSocketServer::NonSecureMode, this);
    if (!m_server->listen(QHostAddress::Any, m_port)) {
        qWarning() << "WebSocket Server failed to listen on port" << m_port;
        emit statusMessageChanged("Error starting server");
        return false;
    }

    connect(m_server, &QWebSocketServer::newConnection, this, &WebSocketServer::onNewConnection);
    qDebug() << "WebSocket Server listening on port" << m_port;
    
    emit statusMessageChanged("Waiting for Auto-Discovery connection...");

    // Setup UDP Broadcaster for Auto-Discovery
    m_udpSocket = new QUdpSocket(this);
    m_broadcastTimer = new QTimer(this);
    connect(m_broadcastTimer, &QTimer::timeout, this, &WebSocketServer::broadcastPresence);
    m_broadcastTimer->start(2000); // Broadcast every 2 seconds

    return true;
}

void WebSocketServer::stopServer() {
    if (m_broadcastTimer) {
        m_broadcastTimer->stop();
        m_broadcastTimer->deleteLater();
        m_broadcastTimer = nullptr;
    }
    if (m_udpSocket) {
        m_udpSocket->deleteLater();
        m_udpSocket = nullptr;
    }

    if (m_server) {
        m_server->close();
        qDeleteAll(m_clients.begin(), m_clients.end());
        m_clients.clear();
        m_server->deleteLater();
        m_server = nullptr;
    }
}

void WebSocketServer::broadcastPresence() {
    QString localIp = getLocalIPAddress();
    if (localIp.isEmpty()) return;

    QString message = QString("LAPPYCALL_SERVER:%1:%2").arg(localIp).arg(m_port);
    QByteArray datagram = message.toUtf8();
    
    // Broadcast on port 12346 on all available interfaces
    for (const QNetworkInterface &interface : QNetworkInterface::allInterfaces()) {
        if ((interface.flags() & QNetworkInterface::CanBroadcast) &&
            (interface.flags() & QNetworkInterface::IsUp)) {
            for (const QNetworkAddressEntry &entry : interface.addressEntries()) {
                if (!entry.broadcast().isNull() && entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                    m_udpSocket->writeDatagram(datagram, entry.broadcast(), 12346);
                }
            }
        }
    }
}

QString WebSocketServer::getLocalIPAddress() const {
    const QHostAddress &localhost = QHostAddress(QHostAddress::LocalHost);
    for (const QHostAddress &address : QNetworkInterface::allAddresses()) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol && address != localhost) {
            return address.toString();
        }
    }
    return QString();
}

void WebSocketServer::onNewConnection() {
    QWebSocket *pSocket = m_server->nextPendingConnection();
    if (!pSocket) return;

    connect(pSocket, &QWebSocket::textMessageReceived, this, &WebSocketServer::processTextMessage);
    connect(pSocket, &QWebSocket::disconnected, this, &WebSocketServer::socketDisconnected);

    m_clients << pSocket;
    
    QString clientIp = pSocket->peerAddress().toString();
    // Strip IPv6 mapping if present
    if (clientIp.startsWith("::ffff:")) {
        clientIp = clientIp.mid(7);
    }
    
    qDebug() << "Client connected:" << clientIp;
    
    // Stop broadcasting since we have a connection
    if (m_broadcastTimer) {
        m_broadcastTimer->stop();
    }
    
    emit clientConnected(clientIp);
    emit statusMessageChanged(QString("Connected to %1").arg(clientIp));
}

void WebSocketServer::socketDisconnected() {
    QWebSocket *pClient = qobject_cast<QWebSocket *>(sender());
    if (pClient) {
        m_clients.removeAll(pClient);
        pClient->deleteLater();
        
        qDebug() << "Client disconnected.";
        
        if (m_clients.isEmpty()) {
            emit clientDisconnected("");
            emit statusMessageChanged("Waiting for Auto-Discovery connection...");
            // Resume broadcasting
            if (m_broadcastTimer) {
                m_broadcastTimer->start(2000);
            }
        }
    }
}

void WebSocketServer::processTextMessage(const QString& message) {
    using namespace JsonParser;
    MessageType type = getMessageType(message);

    if (type == MessageType::CallEvent) {
        CallEvent event = parseCallEvent(message);
        if (event.state == "RINGING") {
            emit incomingCallReceived(event.name, event.number);
        } else if (event.state == "IDLE" || event.state == "OFFHOOK") {
            emit callEnded();
        }
    } else if (type == MessageType::BatteryEvent) {
        BatteryEvent event = parseBatteryEvent(message);
        emit batteryUpdated(event.level, event.isCharging);
    }
}

void WebSocketServer::sendMessage(const QString& message) {
    for (QWebSocket *pClient : std::as_const(m_clients)) {
        pClient->sendTextMessage(message);
    }
}

void WebSocketServer::acceptCall() {
    QString msg = JsonParser::createActionMessage("ACCEPT");
    sendMessage(msg);
}

void WebSocketServer::rejectCall() {
    QString msg = JsonParser::createActionMessage("REJECT");
    sendMessage(msg);
}
