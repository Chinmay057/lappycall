package com.lappycall.client

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.database.Cursor
import android.net.Uri
import android.provider.ContactsContract
import android.telephony.TelephonyManager
import android.util.Log

class CallReceiver : BroadcastReceiver() {

    companion object {
        private const val TAG = "CallReceiver"
    }

    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action != TelephonyManager.ACTION_PHONE_STATE_CHANGED) {
            return
        }

        val state = intent.getStringExtra(TelephonyManager.EXTRA_STATE)
        Log.d(TAG, "Phone state changed: $state")

        if (state == TelephonyManager.EXTRA_STATE_RINGING) {
            // Retrieve incoming number (requires READ_PHONE_STATE or READ_CALL_LOG depending on target SDK)
            val number = intent.getStringExtra(TelephonyManager.EXTRA_INCOMING_NUMBER) ?: "Private Number"
            
            // Resolve contact name if name is available in Address Book
            val contactName = getContactName(context, number)
            
            Log.d(TAG, "Incoming Call Detected: Name: $contactName, Number: $number")

            // Broadcast to the WebSocketService
            val serviceIntent = Intent(context, WebSocketService::class.java).apply {
                action = WebSocketService.ACTION_SEND_CALL_EVENT
                putExtra(WebSocketService.EXTRA_CALLER_NAME, contactName)
                putExtra(WebSocketService.EXTRA_CALLER_NUMBER, number)
            }
            context.startService(serviceIntent)
        }
    }

    /**
     * Resolves the display name associated with a contact phone number.
     * Requires the READ_CONTACTS permission.
     */
    private fun getContactName(context: Context, phoneNumber: String): String {
        if (phoneNumber == "Private Number" || phoneNumber.isBlank()) {
            return "Private Number"
        }
        
        val uri = Uri.withAppendedPath(
            ContactsContract.PhoneLookup.CONTENT_FILTER_URI, 
            Uri.encode(phoneNumber)
        )
        val projection = arrayOf(ContactsContract.PhoneLookup.DISPLAY_NAME)
        var displayName = ""

        try {
            val cursor: Cursor? = context.contentResolver.query(
                uri, 
                projection, 
                null, 
                null, 
                null
            )
            cursor?.use {
                if (it.moveToFirst()) {
                    displayName = it.getString(it.getColumnIndexOrThrow(ContactsContract.PhoneLookup.DISPLAY_NAME))
                }
            }
        } catch (e: SecurityException) {
            Log.w(TAG, "Missing READ_CONTACTS permission, returning number instead")
        } catch (e: Exception) {
            Log.e(TAG, "Error looking up contact name", e)
        }

        return displayName.ifEmpty { "Unknown Contact" }
    }
}
