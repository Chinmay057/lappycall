#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#pragma once

#include <QString>

namespace JsonParser {

    struct CallEvent {
        QString state;
        QString name;
        QString number;
        QString timestamp;
    };

    struct BatteryEvent {
        int level;
        bool isCharging;
    };

    enum class MessageType {
        CallEvent,
        BatteryEvent,
        Unknown
    };

    // Inspect the JSON message type
    MessageType getMessageType(const QString& jsonString);

    // Parse specific events from Android
    CallEvent parseCallEvent(const QString& jsonString);
    BatteryEvent parseBatteryEvent(const QString& jsonString);

    // Serialize commands to send back to Android
    QString createActionMessage(const QString& action); // "ACCEPT" or "REJECT"
    
    // Future placeholders
    QString createClipboardSyncMessage(const QString& text);
}

#endif // JSON_PARSER_H
