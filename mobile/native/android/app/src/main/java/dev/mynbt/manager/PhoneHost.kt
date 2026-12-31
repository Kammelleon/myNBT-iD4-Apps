// SPDX-License-Identifier: GPL-3.0-only
// what the Manager's code asks the phone's system for
package dev.mynbt.manager

import android.content.ActivityNotFoundException
import android.content.Intent
import android.content.res.Configuration
import android.graphics.Color
import android.net.Uri
import android.provider.Settings
import androidx.appcompat.app.AlertDialog
import androidx.core.content.FileProvider
import com.getcapacitor.JSObject
import com.getcapacitor.Plugin
import com.getcapacitor.PluginCall
import com.getcapacitor.PluginMethod
import com.getcapacitor.annotation.CapacitorPlugin
import java.io.File
import java.net.MalformedURLException
import java.net.URL
import org.json.JSONException
import org.json.JSONObject

@CapacitorPlugin(name = "PhoneHost")
class PhoneHost : Plugin() {
    private lateinit var network: CarNetwork
    private lateinit var downloads: Downloads
    private var windowColour: Int? = null

    override fun load() {
        network = CarNetwork(context)
        network.start()
        downloads = Downloads(network::internet)
    }

    override fun handleOnDestroy() {
        network.stop()
        downloads.close()
        WorkService.run(context, false)
    }

    @PluginMethod
    fun addresses(call: PluginCall) = call.resolve(network.addresses())

    @PluginMethod
    fun useAdapter(call: PluginCall) {
        network.use(call.getString("address").orEmpty())
        call.resolve()
    }

    // after SystemBars.setStyle, which gives the window the colour of the phone's theme
    @PluginMethod
    fun windowColour(call: PluginCall) {
        val colour = try { Color.parseColor(call.getString("colour").orEmpty()) } catch (_: IllegalArgumentException) {
            return call.reject("Unknown colour.")
        }
        activity.runOnUiThread {
            windowColour = colour
            colourWindow()
        }
        call.resolve()
    }

    private fun colourWindow() = windowColour?.let(activity.window.decorView::setBackgroundColor)

    // SystemBars posts its own colour after a rotation; posting twice comes after it, whichever plugin is told first
    override fun handleOnConfigurationChanged(newConfig: Configuration) {
        super.handleOnConfigurationChanged(newConfig)
        val view = activity.window.decorView
        view.post { view.post { colourWindow() } }
    }

    @PluginMethod
    fun work(call: PluginCall) {
        try {
            WorkService.run(context, call.getBoolean("on", false) == true)
            call.resolve()
        } catch (_: IllegalStateException) {
            call.reject("Android did not allow it from the background.")
        }
    }

    @PluginMethod
    fun download(call: PluginCall) {
        // a .json file holds a question, and only confirmForceClose may write its answer
        val file = ownFile(call)?.takeIf { it.extension.isEmpty() }
        val url = try { URL(call.getString("url")) } catch (_: MalformedURLException) { null }
        if (file == null || url == null || !Downloads.allowed(url)) {
            return call.reject("Only GitHub is allowed for downloads.")
        }
        val given = call.getObject("headers") ?: JSObject()
        val headers = given.keys().asSequence().associateWith { given.getString(it).orEmpty() }
        downloads.start(call.getString("id").orEmpty(), url, headers, file) { status, error ->
            if (error == null) call.resolve(JSObject().put("status", status)) else call.reject(error)
        }
    }

    @PluginMethod
    fun downloadEnd(call: PluginCall) = downloads.whenEnded(call.getString("id").orEmpty()) { error ->
        if (error == null) call.resolve() else call.reject(error)
    }

    @PluginMethod
    fun cancelDownload(call: PluginCall) {
        downloads.cancel(call.getString("id").orEmpty())
        call.resolve()
    }

    @PluginMethod
    fun share(call: PluginCall) {
        val files = ownFile(call)?.walkTopDown()?.filter { it.isFile }?.toList().orEmpty()
        if (files.isEmpty()) return call.reject("There is nothing to share.")
        val links = try {
            files.map { FileProvider.getUriForFile(context, context.packageName + ".fileprovider", it) }
        } catch (_: IllegalArgumentException) {
            return call.reject("These files cannot be shared.")
        }
        val send = Intent(Intent.ACTION_SEND_MULTIPLE).setType("*/*")
            .putParcelableArrayListExtra(Intent.EXTRA_STREAM, ArrayList(links))
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        open(Intent.createChooser(send, null), call)
    }

    @PluginMethod
    fun openLink(call: PluginCall) {
        val url = Uri.parse(call.getString("url").orEmpty())
        if (url.scheme != "https" || url.host != "github.com") return call.reject("Unknown link.")
        open(Intent(Intent.ACTION_VIEW, url), call)
    }

    @PluginMethod
    fun openSettings(call: PluginCall) =
        open(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + context.packageName)), call)

    // the only place that shows the full VIN; the answer goes into the file that holds the question
    @PluginMethod
    fun confirmForceClose(call: PluginCall) {
        val file = ownFile(call) ?: return call.reject("The question could not be read.")
        val unit = try { JSONObject(file.readText()) } catch (_: JSONException) {
            return call.reject("The question could not be read.")
        }
        val detail = "This phone has no saved original state for this unit (${unit.getString("address")}). " +
            "Forcing debug access off may interrupt other sessions and leave you without remote access, " +
            "and the Manager cannot undo another tool's changes. Park with the ignition on, keep the ENET cable " +
            "connected and finish other diagnostic work first."
        val answer = { confirmed: Boolean ->
            file.writeText("{\"confirmed\":$confirmed}")
            call.resolve()
        }
        ask("Close SSH on VIN ${unit.getString("vin")}?", detail, "Continue") { first ->
            if (!first) return@ask answer(false)
            ask("Close SSH?", "I understand this forces SSH off to the standard locked state.", "Close SSH", answer)
        }
    }

    private fun ask(title: String, text: String, yes: String, answer: (Boolean) -> Unit) = activity.runOnUiThread {
        AlertDialog.Builder(activity).setTitle(title).setMessage(text)
            .setNegativeButton("Cancel") { _, _ -> answer(false) }
            .setPositiveButton(yes) { _, _ -> answer(true) }
            .setOnCancelListener { answer(false) }.show()
    }

    private fun open(intent: Intent, call: PluginCall) = try {
        activity.startActivity(intent)
        call.resolve()
    } catch (_: ActivityNotFoundException) {
        call.reject("The phone could not open it.")
    }

    // only files below the app's own folder for the Manager
    private fun ownFile(call: PluginCall): File? {
        val file = File(call.getString("path").orEmpty()).canonicalFile
        val own = File(context.filesDir, "manager").canonicalFile
        return file.takeIf { it.startsWith(own) && it.exists() }
    }
}
