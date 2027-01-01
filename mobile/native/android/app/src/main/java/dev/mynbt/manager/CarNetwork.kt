// SPDX-License-Identifier: GPL-3.0-only
// the phone's adapters, and the way to the car: Android sends everything over mobile data when a Wi-Fi has no internet
package dev.mynbt.manager

import android.content.Context
import android.net.ConnectivityManager
import android.net.LinkProperties
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
import com.getcapacitor.JSArray
import com.getcapacitor.JSObject
import java.net.Inet4Address
import java.net.NetworkInterface

class CarNetwork(context: Context) {
    private val manager = context.getSystemService(ConnectivityManager::class.java)

    private val addresses = LinkedHashMap<Network, List<String>>()
    private var chosen = ""

    private val follow = object : ConnectivityManager.NetworkCallback() {
        override fun onLinkPropertiesChanged(network: Network, link: LinkProperties) = change {
            addresses[network] = link.linkAddresses.mapNotNull { it.address.hostAddress }
        }

        override fun onLost(network: Network) = change { addresses.remove(network) }
    }

    // address: the adapter chosen on the page, empty for Automatic
    fun use(address: String) = change { chosen = address }

    // without a choice the ENET link is the one with a 169.254 address, as in Node
    @Synchronized
    private fun change(what: () -> Unit) {
        what()
        val networks = addresses.entries
        val car = networks.find { chosen in it.value }
            ?: networks.find { (_, own) -> own.any { it.startsWith("169.254.") } } ?: networks.lastOrNull()
        if (manager.boundNetworkForProcess != car?.key) manager.bindProcessToNetwork(car?.key)
    }

    fun start() {
        val local = NetworkRequest.Builder().addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
            .addTransportType(NetworkCapabilities.TRANSPORT_ETHERNET).build()
        manager.registerNetworkCallback(local, follow)
    }

    fun stop() = manager.unregisterNetworkCallback(follow)

    // the network with internet, whatever the process is bound to
    fun internet(): Network? = manager.activeNetwork

    // the shape of os.networkInterfaces() in Node
    fun addresses(): JSObject {
        val all = JSObject()
        for (adapter in NetworkInterface.getNetworkInterfaces()) {
            val entries = JSArray()
            for (address in adapter.inetAddresses) {
                if (address !is Inet4Address) continue
                entries.put(JSObject().put("family", "IPv4").put("address", address.hostAddress)
                    .put("internal", address.isLoopbackAddress))
            }
            if (entries.length() > 0) all.put(adapter.name, entries)
        }
        return all
    }
}
