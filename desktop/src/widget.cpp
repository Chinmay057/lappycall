#include "widget.h"
#include "websocket_server.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QPainter>
#include <QGuiApplication>
#include <QScreen>
#include <QApplication>
#include <QStyle>
#include <QClipboard>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , m_server(new WebSocketServer(12345, this))
    , m_dragging(false)
{
    // Configure window: frameless, always-on-top, and tool window (no taskbar item)
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(320, 340);

    setupUI();
    createTrayIcon();
    applyStyle();
    positionWidget();

    // Hook server signals
    connect(m_server, &WebSocketServer::statusMessageChanged, this, &Widget::onStatusMessageChanged);
    connect(m_server, &WebSocketServer::callEnded, this, &Widget::onCallEnded);
    connect(m_server, &WebSocketServer::incomingCallReceived, this, &Widget::onIncomingCallReceived);
    connect(m_server, &WebSocketServer::batteryUpdated, this, &Widget::onBatteryUpdated);

    m_server->startServer();

    // Button actions
    connect(m_acceptButton, &QPushButton::clicked, this, &Widget::acceptCall);
    connect(m_rejectButton, &QPushButton::clicked, this, &Widget::rejectCall);
}

Widget::~Widget() {
    m_trayIcon->hide();
}

void Widget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    // --- Header ---
    QHBoxLayout *headerLayout = new QHBoxLayout();
    
    m_titleLabel = new QLabel(QStringLiteral("📱 Lappycall"), this);
    m_titleLabel->setObjectName(QStringLiteral("titleLabel"));

    m_statusLabel = new QLabel(QStringLiteral("Waiting"), this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    m_statusLabel->setAlignment(Qt::AlignCenter);

    m_batteryLabel = new QLabel(this);
    m_batteryLabel->setObjectName(QStringLiteral("batteryLabel"));
    m_batteryLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    headerLayout->addWidget(m_titleLabel);
    headerLayout->addWidget(m_statusLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_batteryLabel);
    mainLayout->addLayout(headerLayout);

    // Separator line
    QFrame *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet(QStringLiteral("color: rgba(255, 255, 255, 0.1);"));
    mainLayout->addWidget(line);

    // --- Content Stack ---
    m_contentStack = new QStackedWidget(this);

    // 1. Idle View
    m_idleView = new QWidget(this);
    QVBoxLayout *idleLayout = new QVBoxLayout(m_idleView);
    idleLayout->setContentsMargins(0, 8, 0, 8);
    idleLayout->setSpacing(10);

    m_idleMessageLabel = new QLabel(QStringLiteral("Waiting for Auto-Discovery connection..."), m_idleView);
    m_idleMessageLabel->setObjectName(QStringLiteral("idleMessageLabel"));
    m_idleMessageLabel->setAlignment(Qt::AlignCenter);

    idleLayout->addWidget(m_idleMessageLabel);
    idleLayout->addStretch();
    m_contentStack->addWidget(m_idleView);

    // 2. Call View
    m_callView = new QWidget(this);
    QVBoxLayout *callLayout = new QVBoxLayout(m_callView);
    callLayout->setContentsMargins(0, 0, 0, 0);
    callLayout->setSpacing(10);

    m_callerIconLabel = new QLabel(QStringLiteral("👤"), m_callView);
    m_callerIconLabel->setObjectName(QStringLiteral("callerIconLabel"));
    m_callerIconLabel->setAlignment(Qt::AlignCenter);

    m_callerNameLabel = new QLabel(QStringLiteral("Incoming Call"), m_callView);
    m_callerNameLabel->setObjectName(QStringLiteral("callerNameLabel"));
    m_callerNameLabel->setAlignment(Qt::AlignCenter);

    m_callerNumberLabel = new QLabel(QStringLiteral("+00 00000 00000"), m_callView);
    m_callerNumberLabel->setObjectName(QStringLiteral("callerNumberLabel"));
    m_callerNumberLabel->setAlignment(Qt::AlignCenter);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(16);

    m_acceptButton = new QPushButton(QStringLiteral("Accept"), m_callView);
    m_acceptButton->setObjectName(QStringLiteral("acceptButton"));
    m_acceptButton->setCursor(Qt::PointingHandCursor);

    m_rejectButton = new QPushButton(QStringLiteral("Reject"), m_callView);
    m_rejectButton->setObjectName(QStringLiteral("rejectButton"));
    m_rejectButton->setCursor(Qt::PointingHandCursor);

    btnLayout->addWidget(m_acceptButton);
    btnLayout->addWidget(m_rejectButton);

    callLayout->addWidget(m_callerIconLabel);
    callLayout->addWidget(m_callerNameLabel);
    callLayout->addWidget(m_callerNumberLabel);
    callLayout->addLayout(btnLayout);
    m_contentStack->addWidget(m_callView);

    mainLayout->addWidget(m_contentStack);

    // --- Footer Controls ---
    QHBoxLayout *footerLayout = new QHBoxLayout();
    footerLayout->addStretch();
    
    QPushButton *hideBtn = new QPushButton(QStringLiteral("Minimize"), this);
    hideBtn->setObjectName(QStringLiteral("hideButton"));
    hideBtn->setCursor(Qt::PointingHandCursor);
    connect(hideBtn, &QPushButton::clicked, this, &QWidget::hide);
    
    footerLayout->addWidget(hideBtn);
    mainLayout->addLayout(footerLayout);

    m_contentStack->setCurrentIndex(0);
}

void Widget::createTrayIcon() {
    m_trayIcon = new QSystemTrayIcon(this);

    // Programmatically generate a beautiful tray icon so that we don't rely on asset files
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Draw a dark blue circular background
    painter.setBrush(QColor(63, 81, 181));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(2, 2, 28, 28);
    
    // Draw a white telephone handle shape
    painter.setPen(QPen(Qt::white, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawArc(10, 8, 12, 12, 45 * 16, 90 * 16);
    painter.setPen(QPen(Qt::white, 4, Qt::SolidLine, Qt::RoundCap));
    painter.drawPoint(11, 16);
    painter.drawPoint(21, 16);

    m_trayIcon->setIcon(QIcon(pixmap));
    m_trayIcon->setToolTip(QStringLiteral("Lappycall - Companion Widget"));

    m_trayMenu = new QMenu(this);
    m_trayMenu->setStyleSheet(
        QStringLiteral("QMenu { background-color: #1e1e24; color: #ffffff; border: 1px solid rgba(255, 255, 255, 0.1); }"
                       "QMenu::item:selected { background-color: #3f51b5; }")
    );

    QAction *showAction = new QAction(QStringLiteral("Show Widget"), this);
    connect(showAction, &QAction::triggered, this, &Widget::showNormal);
    m_trayMenu->addAction(showAction);

    QAction *hideAction = new QAction(QStringLiteral("Hide Widget"), this);
    connect(hideAction, &QAction::triggered, this, &QWidget::hide);
    m_trayMenu->addAction(hideAction);

    m_trayMenu->addSeparator();

    QAction *exitAction = new QAction(QStringLiteral("Exit"), this);
    connect(exitAction, &QAction::triggered, qApp, &QCoreApplication::quit);
    m_trayMenu->addAction(exitAction);

    m_trayIcon->setContextMenu(m_trayMenu);
    m_trayIcon->show();

    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &Widget::onTrayIconActivated);
}

void Widget::applyStyle() {
    setStyleSheet(
        QStringLiteral(
            // General Label styling
            "QLabel { color: #e0e0e6; font-family: 'Segoe UI', Helvetica, sans-serif; font-size: 13px; }"
            "QLabel#titleLabel { font-weight: bold; font-size: 14px; color: #ffffff; }"
            
            // Connection Status badge
            "QLabel#statusLabel { background-color: #f57c00; color: #ffffff; border-radius: 8px; font-weight: bold; font-size: 11px; padding: 2px 8px; }"
            
            // Battery label
            "QLabel#batteryLabel { font-size: 12px; color: #8bc34a; }"
            
            // Message styling
    "QLabel#idleMessageLabel { font-size: 13px; color: #a0a0ab; font-weight: 500; }"
            
            // Call metadata
            "QLabel#callerIconLabel { font-size: 32px; margin-bottom: -4px; }"
            "QLabel#callerNameLabel { font-size: 16px; font-weight: bold; color: #ffffff; }"
            "QLabel#callerNumberLabel { font-size: 13px; color: #a0a0ab; }"
            
            // General Buttons
            "QPushButton { background-color: rgba(255, 255, 255, 0.08); color: #ffffff; border: 1px solid rgba(255, 255, 255, 0.15); border-radius: 8px; padding: 6px 12px; font-weight: 600; font-size: 12px; }"
            "QPushButton:hover { background-color: rgba(255, 255, 255, 0.15); }"
            
            // Accept Call Button
            "QPushButton#acceptButton { background-color: #00c853; border: none; color: #ffffff; padding: 8px 16px; font-size: 13px; }"
            "QPushButton#acceptButton:hover { background-color: #00e676; }"
            
            // Reject Call Button
            "QPushButton#rejectButton { background-color: #d50000; border: none; color: #ffffff; padding: 8px 16px; font-size: 13px; }"
            "QPushButton#rejectButton:hover { background-color: #ff1744; }"
            
            // Hide control button
            "QPushButton#hideButton { background-color: transparent; border: none; color: #80808a; font-size: 11px; text-decoration: underline; }"
            "QPushButton#hideButton:hover { color: #ffffff; }"
        )
    );
}

void Widget::positionWidget() {
    // Dock to bottom-right of primary screen
    QScreen *primaryScreen = QGuiApplication::primaryScreen();
    if (primaryScreen) {
        QRect screenGeometry = primaryScreen->availableGeometry();
        int x = screenGeometry.right() - width() - 20;
        int y = screenGeometry.bottom() - height() - 20;
        move(x, y);
    }
}

// Draw translucent window background
void Widget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Modern glass-like background
    painter.setBrush(QColor(22, 22, 26, 240)); 
    painter.setPen(QPen(QColor(255, 255, 255, 25), 1.5)); 
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 16, 16);
}

// Window Dragging Support
void Widget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void Widget::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - m_dragPosition);
        event->accept();
    }
}

void Widget::mouseReleaseEvent(QMouseEvent *event) {
    m_dragging = false;
    event->accept();
}

// --- WebSocket Callbacks ---

void Widget::onStatusMessageChanged(const QString& message) {
    if (message.startsWith("Connected")) {
        m_statusLabel->setText(QStringLiteral("Connected"));
        m_statusLabel->setStyleSheet(QStringLiteral("background-color: #4caf50; color: #ffffff;"));
    } else {
        m_statusLabel->setText(QStringLiteral("Waiting"));
        m_statusLabel->setStyleSheet(QStringLiteral("background-color: #f57c00; color: #ffffff;"));
        m_batteryLabel->setText(QString());
        m_contentStack->setCurrentIndex(0);
    }
    m_idleMessageLabel->setText(message);
}

void Widget::onCallEnded() {
    m_contentStack->setCurrentIndex(0);
}

void Widget::onIncomingCallReceived(const QString& name, const QString& number) {
    m_callerNameLabel->setText(name.isEmpty() ? QStringLiteral("Unknown Caller") : name);
    m_callerNumberLabel->setText(number);
    m_contentStack->setCurrentIndex(1); // Switch to call view
    
    // Show window if hidden and activate it
    showNormal();
    raise();
    activateWindow();
    
    // Notify in system tray
    m_trayIcon->showMessage(
        QStringLiteral("Incoming Call"),
        QStringLiteral("%1 (%2)").arg(name).arg(number),
        QSystemTrayIcon::Information,
        5000
    );
}

void Widget::onBatteryUpdated(int level, bool charging) {
    m_batteryLabel->setText(QStringLiteral("🔋 %1%%2").arg(level).arg(charging ? QStringLiteral(" ⚡") : QString()));
}

// --- Action Slots ---

void Widget::acceptCall() {
    m_server->acceptCall();
    dismissCallPopup();
}

void Widget::rejectCall() {
    m_server->rejectCall();
    dismissCallPopup();
}

void Widget::dismissCallPopup() {
    m_contentStack->setCurrentIndex(0);
}

void Widget::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger) {
        if (isVisible()) {
            hide();
        } else {
            showNormal();
            raise();
            activateWindow();
        }
    }
}

// QR Logic removed
