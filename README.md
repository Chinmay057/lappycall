# Lappycall (LinkDesk)

> A lightweight, cross-platform Android-to-PC companion application that mirrors phone calls and battery notifications to a floating desktop widget in real time.

---

## Resume Description / Portfolio Summary

**LinkDesk (Lappycall) – Android-to-PC Companion Application**
*Developed a cross-platform companion system consisting of a C++ desktop widget and an Android client, enabling real-time phone call notifications, remote call acceptance/rejection, battery monitoring, and device synchronization over secure WebSocket communication. Implemented JSON-based messaging, network auto-reconnect, and an always-on-top frameless desktop UI.*

### Core Skills Demonstrated:
- **C++17 & Qt 6 Framework** (WebSockets, JSON, Widgets, System Tray)
- **Android Development in Kotlin** (Jetpack Compose, Foreground Services, BroadcastReceivers)
- **Asynchronous & Concurrent Programming** (Kotlin Coroutines, Qt Event Loop)
- **System APIs** (Android `TelecomManager` for call handling, `BatteryManager`)
- **Networking** (WebSockets TCP/IP, JSON Serialization/Deserialization)
- **Object-Oriented Design & Clean Architecture** (Separation of Networking, UI, and Service layers)

---

## High-Level Architecture

```
                    +--------------------------+
                    |      Android Phone       |
                    |--------------------------|
                    | Lappycall Android Client |
                    |                          |
                    | • Detect incoming calls  |
                    | • Monitor battery        |
                    | • Listen for commands    |
                    | • Send JSON events       |
                    +------------+-------------+
                                 |
                     WebSocket / TCP over Wi-Fi
                                 |
                                 v
+-----------------------------------------------------------+
|                     Laptop (Windows)                      |
|-----------------------------------------------------------|
| Lappycall Desktop Widget (C++ + Qt 6)                     |
|                                                           |
| • Floating always-on-top widget                           |
| • Incoming call popup (frameless card)                    |
| • Accept / Reject buttons                                 |
| • Battery display                                         |
| • Connection manager & JSON parser                        |
+-----------------------------------------------------------+
```

---

## Features

### Core Features (MVP)
- **Local Wi-Fi Pairing**: Easily pair your phone and PC over the local network using the PC's IP address.
- **Persistent Connection**: Android runs a persistent foreground service with low battery footprint.
- **Auto-Reconnect**: OkHttp WebSocket client automatically attempts reconnection with exponential backoff.
- **Floating Desktop Widget**: A sleek, frameless, translucent widget that stays in the corner of your screen (always-on-top) and can be dragged anywhere.
- **System Tray Integration**: Minimize the widget to the tray, restore it, or exit it cleanly.
- **Incoming Call Mirroring**: Instant visual notification with caller name lookup from the phone address book.
- **Remote Call Actions**: Click **Accept** or **Reject** on your PC to trigger call handling on the phone using Android's `TelecomManager` API.
- **Live Battery Sync**: Synchronizes phone battery level and charging state to the desktop.

### Future Expansion (Placeholders Ready)
- **End-to-End Encryption (E2EE)**: Key exchange mechanisms using RSA.
- **Clipboard Sync**: Instantly share text copied to the clipboard between devices.
- **SMS Mirroring**: Notify and reply to SMS messages from the PC.
- **QR-Code Pairing**: Scan a QR code on the desktop widget to connect instantly.

---

## Technology Stack

| Component | Desktop Widget (C++) | Android Client (Kotlin) |
| :--- | :--- | :--- |
| **Language** | C++17 | Kotlin |
| **Framework / GUI**| Qt 6 (`QtWidgets`) | Jetpack Compose (Material3) |
| **Networking** | `QtWebSockets` (Server) | `OkHttp3` WebSocket (Client) |
| **JSON Utilities** | `Qt JSON` (`QJsonDocument`) | `Gson` |
| **Build System** | CMake 3.16+ | Gradle 8.0 |
| **System Integration** | `QSystemTrayIcon`, Window Flags | Foreground Service, `TelephonyManager`, `TelecomManager` |

---

## Project Directory Structure

```
Lappycall/
├── desktop/                    # C++/Qt Desktop Code
│   ├── CMakeLists.txt         # CMake configuration
│   └── src/
│       ├── main.cpp            # Entry point & QApplication setup
│       ├── widget.h / .cpp     # Frameless floating widget UI
│       ├── websocket_server.h  # QWebSocketServer wrapper
│       ├── websocket_server.cpp
│       ├── json_parser.h / .cpp# JSON parser using Qt JSON
│       └── assets/             # Layout & style icons (future)
│
├── android/                    # Kotlin Android App Code
│   ├── settings.gradle.kts     # Gradle settings
│   ├── build.gradle.kts        # Root Gradle build
│   └── app/
│       ├── build.gradle.kts    # App build settings & dependencies
│       └── src/main/
│           ├── AndroidManifest.xml
│           ├── res/            # App styles, strings & XML rules
│           └── java/com/lappycall/client/
│               ├── MainActivity.kt      # Main Activity & Jetpack Compose UI
│               ├── CallReceiver.kt      # BroadcastReceiver detecting ringing calls
│               ├── WebSocketService.kt  # Foreground service keeping websocket alive
│               ├── BatteryMonitor.kt    # Utility checking battery state
│               └── PairingManager.kt    # Cryptographic key & feature placeholders
│
├── protocol/
│   └── protocol.md             # JSON protocol schemas
└── README.md                   # This project README
```

---

## Communication Protocol

The client and server communicate via JSON messages over WebSockets. The desktop app acts as the server listening on port `12345`. The phone connects to `ws://<desktop-ip>:12345`.

Example JSON payload sent from Android to PC when a call rings:
```json
{
  "type": "incoming_call",
  "name": "CHinmay",
  "number": "+91 992xx xxxxx",
  "timestamp": "2026-06-13T19:40:15"
}
```

See [protocol/protocol.md](file:///protocol/protocol.md) for full details on message formats.

---

## Build & Run Instructions

### 1. Build C++ Desktop App
**Prerequisites**: Qt 6 SDK (with WebSockets component) and CMake 3.16+ installed.

1. Navigate to the `desktop` folder:
   ```bash
   cd desktop
   ```
2. Generate build files:
   ```bash
   cmake -B build -S .
   ```
3. Compile the application:
   ```bash
   cmake --build build --config Release
   ```
4. Run the executable located in `build/Release/LappycallDesktop.exe`. It will dock to the bottom-right corner of your screen.

### 2. Build Android Client
**Prerequisites**: Android Studio and JDK 17.

1. Open the `android` folder in Android Studio.
2. Build the project to resolve dependencies (OkHttp, Gson, Compose).
3. Connect your Android phone (or launch an emulator) with developer mode enabled.
4. Run the app on the device.
5. In the Android app, enter the PC's IP address displayed on the desktop widget and click **Connect**.
6. Accept the runtime permissions on your phone (`READ_PHONE_STATE`, `ANSWER_PHONE_CALLS`, `READ_CONTACTS`, `POST_NOTIFICATIONS`).
