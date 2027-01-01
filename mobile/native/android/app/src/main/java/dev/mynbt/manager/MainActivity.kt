// SPDX-License-Identifier: GPL-3.0-only
// the app's only window; it keeps the screen on, because a locked phone can lose the connection to the head unit
package dev.mynbt.manager

import android.os.Bundle
import android.view.WindowManager
import androidx.activity.OnBackPressedCallback
import androidx.activity.enableEdgeToEdge
import com.getcapacitor.BridgeActivity

class MainActivity : BridgeActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        registerPlugin(PhoneHost::class.java)
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        onBackPressedDispatcher.addCallback(this, back)
    }

    // the page decides; closing the window would lose the connection it shows
    private val back = object : OnBackPressedCallback(true) {
        override fun handleOnBackPressed() {
            bridge.webView.evaluateJavascript("window.phoneBack()") { stays ->
                if (stays != "true") moveTaskToBack(true)
            }
        }
    }
}
