// SPDX-License-Identifier: GPL-3.0-only
// keeps the app running while the head unit is changed, also behind a locked screen
package dev.mynbt.manager

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Context
import android.content.Intent
import android.os.IBinder

class WorkService : Service() {
    override fun onBind(intent: Intent?): IBinder? = null

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        val channel = NotificationChannel(CHANNEL, "Changes to the head unit", NotificationManager.IMPORTANCE_LOW)
        getSystemService(NotificationManager::class.java).createNotificationChannel(channel)
        startForeground(1, Notification.Builder(this, CHANNEL)
            .setSmallIcon(android.R.drawable.stat_sys_upload)
            .setContentTitle("The head unit is being changed")
            .setContentText("Keep the app open until it is finished.")
            .build())
        started(this)
        return START_NOT_STICKY
    }

    companion object {
        private const val CHANNEL = "work"
        private var wanted = false
        private var starting = 0

        // Android ends an app whose service is stopped before every start has shown its notification
        @Synchronized
        private fun started(service: Service) {
            starting -= 1
            if (starting == 0 && !wanted) service.stopSelf()
        }

        @Synchronized
        fun run(context: Context, on: Boolean) {
            wanted = on
            val service = Intent(context, WorkService::class.java)
            if (on) {
                context.startForegroundService(service)
                starting += 1
            } else if (starting == 0) context.stopService(service)
        }
    }
}
