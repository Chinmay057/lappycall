#include "json_parser.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

namespace JsonParser {

MessageType getMessageType(const QString& jsonString) {
    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
    if (!doc.isObject()) {
        return MessageType::Unknown;
    }
    
    QJsonObject obj = doc.object();
    QString type = obj.value("type").toString();
    
    if (type == "CALL_EVENT") {
        return MessageType::CallEvent;
    } else if (type == "BATTERY_EVENT") {
        return MessageType::BatteryEvent;
    }
    
    return MessageType::Unknown;
}

CallEvent parseCallEvent(const QString& jsonString) {
    CallEvent event;
    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
    if (doc.isObject()) {
        QJsonObject obj = doc.object();
        event.state = obj.value("state").toString();
        event.name = obj.value("name").toString();
        event.number = obj.value("number").toString();
        event.timestamp = obj.value("timestamp").toString();
    }
    return event;
}

BatteryEvent parseBatteryEvent(const QString& jsonString) {
    BatteryEvent event;
    event.level = 0;
    event.isCharging = false;
    
    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
    if (doc.isObject()) {
        QJsonObject obj = doc.object();
        event.level = obj.value("level").toInt(0);
        event.isCharging = obj.value("isCharging").toBool(false);
    }
    return event;
}

QString createActionMessage(const QString& action) {
    QJsonObject obj;
    obj["type"] = "ACTION";
    obj["action"] = action;
    
    QJsonDocument doc(obj);
    return QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
}

QString createClipboardSyncMessage(const QString& text) {
    QJsonObject obj;
    obj["type"] = "clipboard_sync";
    obj["text"] = text;
    
    QJsonDocument doc(obj);
    return QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
}

} // namespace JsonParser
