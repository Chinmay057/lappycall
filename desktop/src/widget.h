#ifndef WIDGET_H
#define WIDGET_H

#pragma once

#include <QWidget>
#include <QPoint>
#include <QSystemTrayIcon>

class WebSocketServer;
class QLabel;
class QPushButton;
class QStackedWidget;
class QMenu;

class Widget : public QWidget {
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onStatusMessageChanged(const QString& message);
    void onCallEnded();
    void onIncomingCallReceived(const QString& name, const QString& number);
    void onBatteryUpdated(int level, bool charging);

    // Call Actions
    void acceptCall();
    void rejectCall();
    void dismissCallPopup();

    // Tray management
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);

private:
    void setupUI();
    void createTrayIcon();
    void applyStyle();
    void positionWidget();
    WebSocketServer *m_server;

    // Dragging helper variables
    bool m_dragging;
    QPoint m_dragPosition;

    // System Tray
    QSystemTrayIcon *m_trayIcon;
    QMenu *m_trayMenu;

    // Header UI
    QLabel *m_titleLabel;
    QLabel *m_statusLabel;
    QLabel *m_batteryLabel;
    
    // Content layout
    QStackedWidget *m_contentStack;
    
    // Page 1: Waiting/No Call View
    QWidget *m_idleView;
    QLabel *m_idleMessageLabel;

    // Page 2: Incoming Call View
    QWidget *m_callView;
    QLabel *m_callerIconLabel;
    QLabel *m_callerNameLabel;
    QLabel *m_callerNumberLabel;
    QPushButton *m_acceptButton;
    QPushButton *m_rejectButton;
};

#endif // WIDGET_H
