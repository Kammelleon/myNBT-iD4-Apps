// SPDX-License-Identifier: GPL-3.0-only
// receives files from GitHub, piece by piece into a file that Node reads while it grows
package dev.mynbt.manager

import android.net.Network
import java.io.File
import java.io.FileOutputStream
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL
import java.util.concurrent.CompletableFuture
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors

class Downloads(private val internet: () -> Network?) {
    private class Transfer {
        @Volatile var cancelled = false
        @Volatile var connection: HttpURLConnection? = null
        val ended = CompletableFuture<String?>()
    }

    private val transfers = ConcurrentHashMap<String, Transfer>()
    private val threads = Executors.newCachedThreadPool()

    // answered(status, error) comes once, with the first answer of GitHub
    fun start(id: String, url: URL, headers: Map<String, String>, file: File, answered: (Int, String?) -> Unit) {
        val transfer = Transfer()
        transfers[id] = transfer
        threads.execute {
            var open = false
            val failure = try {
                val connection = follow(url, headers, transfer)
                val status = connection.responseCode
                open = true
                answered(status, null)
                receive(connection, status, file, transfer)
                null
            } catch (error: IOException) {
                if (error is Refused) error.message else "offline"
            } catch (_: RuntimeException) {
                "The download failed."
            } finally {
                transfer.connection?.disconnect()
            }
            if (!open) {
                transfers.remove(id)
                answered(0, failure ?: "GitHub did not answer.")
            }
            transfer.ended.complete(failure)
        }
    }

    fun whenEnded(id: String, ended: (String?) -> Unit) {
        val transfer = transfers[id] ?: return ended("Unknown download.")
        transfer.ended.thenAccept { failure ->
            transfers.remove(id)
            ended(failure)
        }
    }

    fun cancel(id: String) {
        val transfer = transfers[id] ?: return
        transfer.cancelled = true
        threads.execute { transfer.connection?.disconnect() }
    }

    fun close() = threads.shutdownNow()

    // each address is checked before it is asked, so a redirect leads to no other host
    private fun follow(first: URL, headers: Map<String, String>, transfer: Transfer): HttpURLConnection {
        var url = first
        repeat(MAX_REDIRECTS) {
            if (!allowed(url)) throw Refused("The download was sent to another host.")
            val connection = (internet()?.openConnection(url) ?: url.openConnection()) as HttpURLConnection
            transfer.connection = connection
            if (transfer.cancelled) throw Refused("The download was cancelled.")
            connection.instanceFollowRedirects = false
            connection.connectTimeout = TIMEOUT_MS
            connection.readTimeout = TIMEOUT_MS
            headers.forEach(connection::setRequestProperty)
            val next = connection.getHeaderField("Location")
            if (connection.responseCode !in 301..308 || next == null) return connection
            connection.disconnect()
            url = URL(url, next)
        }
        throw Refused("GitHub sent the download on too many times.")
    }

    private fun receive(connection: HttpURLConnection, status: Int, file: File, transfer: Transfer) {
        val body = (if (status < 400) connection.inputStream else connection.errorStream) ?: return
        FileOutputStream(file).use { output ->
            val piece = ByteArray(64 * 1024)
            while (true) {
                if (transfer.cancelled) throw Refused("The download was cancelled.")
                val count = body.read(piece)
                if (count < 0) return
                output.write(piece, 0, count)
            }
        }
    }

    private class Refused(message: String) : IOException(message)

    companion object {
        private const val MAX_REDIRECTS = 5
        private const val TIMEOUT_MS = 30_000

        fun allowed(url: URL): Boolean = url.protocol == "https" && url.port == -1 && url.userInfo == null &&
            (url.host == "github.com" || url.host == "api.github.com" || url.host.endsWith(".githubusercontent.com"))
    }
}
