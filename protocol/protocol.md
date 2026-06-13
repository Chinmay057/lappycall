# Lappycall WebSocket Communication Protocol

This document defines the communication protocol between the **Lappycall Android Client** (WebSocket Client) and the **Lappycall Desktop Widget** (WebSocket Server).

The applications communicate using **JSON messages** transmitted over a persistent TCP connection via WebSockets (default port: `12345`).

---

## 1. Connection Lifecycle

1. **Server Startup**: The Desktop Widget starts a WebSocket Server listening on port `12345` on all interfaces (`0.0.0.0`).
2. **Client Connection**: The Android app connects to the Desktop Widget using `ws://<desktop-ip>:12345`.
3. **Heartbeat**: To keep the connection alive over local Wi-Fi, the client sends periodic `ping` messages, and the server replies with `pong`.

---

## 2. Message Formats (JSON Schema)

All messages are JSON objects containing a `"type"` string that determines the structure of the message payload.

### 2.1. Incoming Call Event (Phone -> PC)
Sent by the Android app when an incoming call is detected.

```json
{
  "type": "incoming_call",
  "name": "Janhavi",
  "number": "+91 98765 43210",
  "timestamp": "2026-06-13T19:40:15"
}
```

*Note: If the contact name is unknown or cannot be fetched, `"name"` will be `"Unknown Contact"` or equal to the `"number"`.*

### 2.2. Call Action Command (PC -> Phone)
Sent by the Desktop Widget when the user clicks the "Accept" or "Reject" button in the popup.

```json
{
  "type": "call_action",
  "action": "accept"
}
```

Or:

```json
{
  "type": "call_action",
  "action": "reject"
}
```

### 2.3. Battery Update Event (Phone -> PC)
Sent by the Android client upon connection and whenever the battery level or charging state changes.

```json
{
  "type": "battery",
  "level": 82,
  "charging": true
}
```

---

## 3. Future Feature Placeholders

These schemas are reserved for future phases of the project.

### 3.1. Clipboard Sync (Bidirectional)
Synchronizes the system clipboard between the devices.

```json
{
  "type": "clipboard_sync",
  "text": "Copied text from system clipboard..."
}
```

### 3.2. SMS Mirroring (Phone -> PC)
Mirrors incoming SMS text messages to the desktop.

```json
{
  "type": "sms_mirror",
  "sender": "John Doe",
  "message": "Hey! Are you coming for dinner tonight?",
  "timestamp": "2026-06-13T19:42:00"
}
```

### 3.3. QR-Code / Pairing Request
Used during initial setup to securely exchange a cryptographic key.

```json
{
  "type": "pairing_request",
  "device_name": "Pixel 6a",
  "public_key": "MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQ..."
}
```

### 3.4. Ping/Pong Heartbeat (Client -> Server)
Used for maintaining network connectivity.

```json
{
  "type": "ping"
}
```

Response from Server:
```json
{
  "type": "pong"
}
```
