package com.lappycall.client

import android.Manifest
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.content.ContextCompat
import com.lappycall.client.WebSocketService.ConnectionState

class MainActivity : ComponentActivity() {

    private val requiredPermissions = mutableListOf(
        Manifest.permission.READ_PHONE_STATE,
        Manifest.permission.READ_CONTACTS,
        Manifest.permission.ANSWER_PHONE_CALLS
    ).apply {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            add(Manifest.permission.POST_NOTIFICATIONS)
        }
    }.toTypedArray()

    private val requestPermissionLauncher = registerForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) { permissions ->
        val allGranted = permissions.all { it.value }
        if (allGranted) {
            Toast.makeText(this, "Permissions granted successfully!", Toast.LENGTH_SHORT).show()
        } else {
            Toast.makeText(
                this, 
                "Permissions are required for call synchronization.", 
                Toast.LENGTH_LONG
            ).show()
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        
        checkAndRequestPermissions()

        // Start the service in the background
        WebSocketService.startService(this)

        setContent {
            LappycallTheme {
                Surface(
                    modifier = Modifier.fillMaxSize(),
                    color = Color(0xFF121214)
                ) {
                    MainScreen(
                        onDisconnect = { stopSyncService() },
                        onReconnect = { startSyncService() }
                    )
                }
            }
        }
    }

    private fun checkAndRequestPermissions() {
        val missingPermissions = requiredPermissions.filter {
            ContextCompat.checkSelfPermission(this, it) != PackageManager.PERMISSION_GRANTED
        }
        if (missingPermissions.isNotEmpty()) {
            requestPermissionLauncher.launch(missingPermissions.toTypedArray())
        }
    }

    private fun startSyncService() {
        WebSocketService.startService(this)
    }

    private fun stopSyncService() {
        val intent = Intent(this, WebSocketService::class.java).apply {
            action = WebSocketService.ACTION_DISCONNECT
        }
        startService(intent)
    }
}

@Composable
fun MainScreen(
    onDisconnect: () -> Unit,
    onReconnect: () -> Unit
) {
    val connectionState by WebSocketService.connectionState.collectAsState()
    val batteryLevel by WebSocketService.batteryLevel.collectAsState()
    val isCharging by WebSocketService.isCharging.collectAsState()
    val connectedIp by WebSocketService.connectedIp.collectAsState()

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.spacedBy(20.dp)
    ) {
        Spacer(modifier = Modifier.height(16.dp))

        // Title
        Text(
            text = "Lappycall Auto-Link",
            fontSize = 26.sp,
            fontWeight = FontWeight.Bold,
            color = Color.White
        )
        
        Text(
            text = "Ensure your Phone and PC are on the same Wi-Fi. The app will automatically find your PC and connect.",
            fontSize = 14.sp,
            color = Color(0xFFA0A0AB),
            textAlign = TextAlign.Center,
            modifier = Modifier.padding(horizontal = 8.dp)
        )

        Spacer(modifier = Modifier.height(12.dp))

        // Status Card
        Card(
            modifier = Modifier.fillMaxWidth(),
            colors = CardDefaults.cardColors(containerColor = Color(0xFF1E1E24)),
            shape = RoundedCornerShape(16.dp)
        ) {
            Column(
                modifier = Modifier.padding(16.dp),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(
                        text = "Connection Status",
                        color = Color(0xFFA0A0AB),
                        fontWeight = FontWeight.Medium
                    )
                    
                    val statusText: String
                    val statusColor: Color
                    when (connectionState) {
                        ConnectionState.CONNECTED -> {
                            statusText = "Connected"
                            statusColor = Color(0xFF4CAF50)
                        }
                        ConnectionState.SEARCHING -> {
                            statusText = "Searching..."
                            statusColor = Color(0xFF03A9F4)
                        }
                        ConnectionState.CONNECTING -> {
                            statusText = "Connecting..."
                            statusColor = Color(0xFFFF9800)
                        }
                        ConnectionState.DISCONNECTED -> {
                            statusText = "Disconnected"
                            statusColor = Color(0xFFF44336)
                        }
                    }

                    Box(
                        modifier = Modifier
                            .background(statusColor.copy(alpha = 0.15f), RoundedCornerShape(8.dp))
                            .padding(horizontal = 10.dp, vertical = 4.dp)
                    ) {
                        Text(
                            text = statusText,
                            color = statusColor,
                            fontWeight = FontWeight.Bold,
                            fontSize = 12.sp
                        )
                    }
                }

                if (connectionState == ConnectionState.CONNECTED && connectedIp != null) {
                    Text(
                        text = "Linked to PC IP: $connectedIp",
                        color = Color.White,
                        fontSize = 14.sp
                    )
                }

                Divider(color = Color(0xFF2E2E38), thickness = 1.dp)

                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(
                        text = "Synchronized Battery",
                        color = Color(0xFFA0A0AB)
                    )
                    
                    val chargeIndicator = if (isCharging) " ⚡" else ""
                    Text(
                        text = "$batteryLevel%$chargeIndicator",
                        color = Color(0xFF8BC34A),
                        fontWeight = FontWeight.Bold
                    )
                }
            }
        }

        Spacer(modifier = Modifier.weight(1f))

        if (connectionState == ConnectionState.DISCONNECTED) {
            Button(
                onClick = { onReconnect() },
                modifier = Modifier.fillMaxWidth(),
                colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF3F51B5)),
                shape = RoundedCornerShape(8.dp)
            ) {
                Text("Search for PC", color = Color.White)
            }
        } else {
            Button(
                onClick = { onDisconnect() },
                modifier = Modifier.fillMaxWidth(),
                colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFD50000)),
                shape = RoundedCornerShape(8.dp)
            ) {
                Text("Disconnect", color = Color.White)
            }
        }
        
        Spacer(modifier = Modifier.height(8.dp))
        
        Text(
            text = "Version 1.0.2 (Auto-Discovery)",
            fontSize = 11.sp,
            color = Color(0xFF55555F)
        )
    }
}

@Composable
fun LappycallTheme(content: @Composable () -> Unit) {
    val darkColors = darkColorScheme(
        primary = Color(0xFF3F51B5),
        background = Color(0xFF121214),
        surface = Color(0xFF1E1E24)
    )
    MaterialTheme(
        colorScheme = darkColors,
        content = content
    )
}
