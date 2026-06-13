package com.lappycall.client

import android.annotation.SuppressLint
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.Context
import android.content.Intent
import android.os.IBinder
import android.telecom.TelecomManager
import android.util.Log
import androidx.core.app.NotificationCompat
import kotlinx.coroutines.*
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import okhttp3.*
import org.json.JSONObject
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.util.concurrent.TimeUnit

class WebSocketService : Service() {

    private val serviceJob = Job()
    private val serviceScope = CoroutineScope(Dispatchers.IO + serviceJob)

    private var webSocket: WebSocket? = null
    private val client = OkHttpClient.Builder()
        .readTimeout(0, TimeUnit.MILLISECONDS)
        .build()

    // Auto-Discovery socket
    private var udpSocket: DatagramSocket? = null
    private var isListeningForUdp = false

    companion object {
        const val CHANNEL_ID = "WebSocketServiceChannel"
        const val NOTIFICATION_ID = 1
        private const val TAG = "WebSocketService"

        const val ACTION_START_DISCOVERY = "com.lappycall.client.START_DISCOVERY"
        const val ACTION_STOP_DISCOVERY = "com.lappycall.client.STOP_DISCOVERY"
        const val ACTION_DISCONNECT = "com.lappycall.client.DISCONNECT"
        const val ACTION_SEND_CALL_EVENT = "com.lappycall.client.SEND_CALL_EVENT"
        
        const val EXTRA_CALLER_NAME = "CALLER_NAME"
        const val EXTRA_CALLER_NUMBER = "CALLER_NUMBER"

        private val _connectionState = MutableStateFlow(ConnectionState.DISCONNECTED)
        val connectionState: StateFlow<ConnectionState> = _connectionState.asStateFlow()

        private val _connectedIp = MutableStateFlow<String?>(null)
        val connectedIp: StateFlow<String?> = _connectedIp.asStateFlow()

        private val _batteryLevel = MutableStateFlow(0)
        val batteryLevel: StateFlow<Int> = _batteryLevel.asStateFlow()

        private val _isCharging = MutableStateFlow(false)
        val isCharging: StateFlow<Boolean> = _isCharging.asStateFlow()

        fun startService(context: Context) {
            val intent = Intent(context, WebSocketService::class.java).apply {
                action = ACTION_START_DISCOVERY
            }
            context.startForegroundService(intent)
        }
    }

    enum class ConnectionState {
        DISCONNECTED, SEARCHING, CONNECTING, CONNECTED
    }

    override fun onBind(intent: Intent): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        createNotificationChannel()
        startForeground(NOTIFICATION_ID, createNotification("Starting..."))
    }

    override fun onDestroy() {
        super.onDestroy()
        stopUdpListener()
        disconnect()
        serviceJob.cancel()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        when (intent?.action) {
            ACTION_START_DISCOVERY -> {
                startUdpListener()
            }
            ACTION_STOP_DISCOVERY -> {
                stopUdpListener()
            }
            ACTION_DISCONNECT -> {
                stopUdpListener()
                disconnect()
            }
            ACTION_SEND_CALL_EVENT -> {
                val name = intent.getStringExtra(EXTRA_CALLER_NAME) ?: "Unknown"
                val number = intent.getStringExtra(EXTRA_CALLER_NUMBER) ?: "Unknown"
                sendCallEvent(name, number, "RINGING")
            }
        }
        return START_STICKY
    }

    private fun startUdpListener() {
        if (isListeningForUdp || _connectionState.value == ConnectionState.CONNECTED) return
        
        isListeningForUdp = true
        _connectionState.value = ConnectionState.SEARCHING
        updateNotification("Searching for PC...")

        serviceScope.launch {
            try {
                udpSocket = DatagramSocket(12346).apply {
                    broadcast = true
                    soTimeout = 0 // block indefinitely until packet received
                }

                val buffer = ByteArray(1024)
                val packet = DatagramPacket(buffer, buffer.size)

                while (isListeningForUdp) {
                    try {
                        udpSocket?.receive(packet)
                        val message = String(packet.data, 0, packet.length).trim()
                        
                        // Expected format: LAPPYCALL_SERVER:192.168.x.x:12345
                        if (message.startsWith("LAPPYCALL_SERVER:")) {
                            val parts = message.split(":")
                            if (parts.size >= 3) {
                                // Prefer the actual packet source IP over the reported IP,
                                // which avoids issues with multiple network adapters on the PC
                                val ip = packet.address.hostAddress ?: parts[1]
                                val port = parts[2].toIntOrNull() ?: 12345
                                
                                Log.d(TAG, "Discovered server at $ip:$port")
                                
                                // Found server! Stop listening and connect.
                                stopUdpListener()
                                connectWebSocket(ip, port)
                                break
                            }
                        }
                    } catch (e: Exception) {
                        if (isListeningForUdp) {
                            Log.e(TAG, "Error receiving UDP packet", e)
                        }
                    }
                }
            } catch (e: Exception) {
                Log.e(TAG, "Error setting up UDP socket", e)
                isListeningForUdp = false
            }
        }
    }

    private fun stopUdpListener() {
        isListeningForUdp = false
        udpSocket?.close()
        udpSocket = null
        if (_connectionState.value == ConnectionState.SEARCHING) {
            _connectionState.value = ConnectionState.DISCONNECTED
            updateNotification("Disconnected")
        }
    }

    private fun connectWebSocket(ip: String, port: Int) {
        if (_connectionState.value == ConnectionState.CONNECTED || _connectionState.value == ConnectionState.CONNECTING) return

        _connectionState.value = ConnectionState.CONNECTING
        updateNotification("Connecting to $ip...")

        val wsUrl = "ws://$ip:$port"
        val request = Request.Builder().url(wsUrl).build()

        webSocket = client.newWebSocket(request, object : WebSocketListener() {
            override fun onOpen(webSocket: WebSocket, response: Response) {
                Log.d(TAG, "WebSocket Connected to $ip")
                _connectionState.value = ConnectionState.CONNECTED
                _connectedIp.value = ip
                updateNotification("Connected to PC ($ip)")
                
                // Start sending battery updates periodically
                startBatterySync()
            }

            override fun onMessage(webSocket: WebSocket, text: String) {
                handleIncomingMessage(text)
            }

            override fun onClosed(webSocket: WebSocket, code: Int, reason: String) {
                handleDisconnect()
            }

            override fun onFailure(webSocket: WebSocket, t: Throwable, response: Response?) {
                Log.e(TAG, "WebSocket Error", t)
                handleDisconnect()
            }
        })
    }

    private fun handleDisconnect() {
        _connectionState.value = ConnectionState.DISCONNECTED
        _connectedIp.value = null
        webSocket = null
        updateNotification("Disconnected")
        
        // Resume searching automatically if disconnected unexpectedly
        startUdpListener()
    }

    fun disconnect() {
        webSocket?.close(1000, "User disconnected")
        webSocket = null
        _connectionState.value = ConnectionState.DISCONNECTED
        _connectedIp.value = null
        updateNotification("Disconnected")
    }

    private fun sendCallEvent(name: String, number: String, state: String) {
        val json = JSONObject().apply {
            put("type", "CALL_EVENT")
            put("state", state)
            put("name", name)
            put("number", number)
            put("timestamp", System.currentTimeMillis().toString())
        }
        sendMessage(json.toString())
    }

    private fun sendMessage(message: String) {
        if (_connectionState.value == ConnectionState.CONNECTED) {
            webSocket?.send(message)
        }
    }

    private fun handleIncomingMessage(message: String) {
        try {
            val json = JSONObject(message)
            if (json.has("type") && json.getString("type") == "ACTION") {
                val action = json.getString("action")
                handleAction(action)
            }
        } catch (e: Exception) {
            Log.e(TAG, "Failed to parse message", e)
        }
    }

    @SuppressLint("MissingPermission")
    private fun handleAction(action: String) {
        val telecomManager = getSystemService(Context.TELECOM_SERVICE) as TelecomManager
        try {
            when (action) {
                "ACCEPT" -> {
                    telecomManager.acceptRingingCall()
                    Log.d(TAG, "Call Accepted via PC")
                }
                "REJECT" -> {
                    telecomManager.endCall()
                    Log.d(TAG, "Call Rejected via PC")
                }
            }
        } catch (e: Exception) {
            Log.e(TAG, "Failed to handle action", e)
        }
    }

    private fun startBatterySync() {
        serviceScope.launch {
            while (_connectionState.value == ConnectionState.CONNECTED) {
                val state = BatteryMonitor.getCurrentState(this@WebSocketService)
                
                // Update StateFlows for UI
                _batteryLevel.value = state.level
                _isCharging.value = state.isCharging
                
                // Send to PC
                val json = JSONObject().apply {
                    put("type", "BATTERY_EVENT")
                    put("level", state.level)
                    put("isCharging", state.isCharging)
                    put("timestamp", System.currentTimeMillis().toString())
                }
                sendMessage(json.toString())
                
                delay(60000) // update every minute
            }
        }
    }

    private fun createNotificationChannel() {
        val serviceChannel = NotificationChannel(
            CHANNEL_ID,
            "Sync Service Channel",
            NotificationManager.IMPORTANCE_LOW
        )
        val manager = getSystemService(NotificationManager::class.java)
        manager.createNotificationChannel(serviceChannel)
    }

    private fun createNotification(status: String): Notification {
        val notificationIntent = Intent(this, MainActivity::class.java)
        val pendingIntent = PendingIntent.getActivity(
            this, 0, notificationIntent,
            PendingIntent.FLAG_IMMUTABLE
        )

        return NotificationCompat.Builder(this, CHANNEL_ID)
            .setContentTitle("Lappycall Sync")
            .setContentText(status)
            .setSmallIcon(android.R.drawable.ic_dialog_info)
            .setContentIntent(pendingIntent)
            .build()
    }

    private fun updateNotification(status: String) {
        val notification = createNotification(status)
        val manager = getSystemService(NotificationManager::class.java)
        manager.notify(NOTIFICATION_ID, notification)
    }
}
