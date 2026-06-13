#ifndef WEBSOCKET_SERVER_H
#define WEBSOCKET_SERVER_H

#pragma once

#include <QObject>
#include <QList>
#include <QStringList>

class QWebSocketServer;
class QWebSocket;
class QUdpSocket;
class QTimer;

class WebSocketServer : public QObject {
    Q_OBJECT
public:
    explicit WebSocketServer(quint16 port, QObject *parent = nullptr);
    ~WebSocketServer();

    bool startServer();
    void stopServer();

signals:
    void clientConnected(const QString& ipAddress);
    void clientDisconnected(const QString& ipAddress);
    void incomingCallReceived(const QString& name, const QString& number);
    void callEnded();
    void batteryUpdated(int level, bool isCharging);
    void statusMessageChanged(const QString& message);

public slots:
    void acceptCall();
    void rejectCall();

private slots:
    void onNewConnection();
    void processTextMessage(const QString& message);
    void socketDisconnected();
    void broadcastPresence();

private:
    void sendMessage(const QString& message);
    QString getLocalIPAddress() const;

    quint16 m_port;
    QWebSocketServer *m_server;
    QList<QWebSocket *> m_clients;
    
    // Auto-Discovery UDP Broadcaster
    QUdpSocket *m_udpSocket;
    QTimer *m_broadcastTimer;
};

#endif // WEBSOCKET_SERVER_H
