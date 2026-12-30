package com.fable.home

import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.content.pm.ResolveInfo
import android.net.Uri
import android.provider.AlarmClock
import android.provider.MediaStore
import android.provider.Settings
import java.text.Collator
import java.util.Locale

data class AppEntry(
    val label: String,
    val packageName: String,
    val activityName: String,
    val intent: Intent,
    val role: String = "generic"
) {
    val key: String get() = "$packageName/$activityName"
}

data class AppCategory(
    val title: String,
    val apps: List<AppEntry>
)

object AppsRepository {
    private val curatedOrder = listOf(
        "phone", "sms", "browser", "camera", "gallery", "music", "calendar", "notes",
        "files", "calculator", "clock", "weather", "settings", "contacts", "store", "email"
    )
    // iOS default dock: Phone, Safari, Messages, Music
    private val dockRoles = listOf("phone", "browser", "sms", "music")

    private val communicationRoles = setOf("phone", "sms", "email", "contacts")
    private val creativityRoles = setOf("camera", "gallery", "music", "notes")
    private val utilityRoles = setOf(
        "clock", "calculator", "calendar", "files", "settings", "weather", "store", "browser"
    )

    fun load(context: Context): List<AppEntry> {
        val pm = context.packageManager
        val launcherIntent = Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER)
        val resolved: List<ResolveInfo> = pm.queryIntentActivities(launcherIntent, 0)
        val roleByPackage = resolveRolePackages(context, pm)
        val entries = ArrayList<AppEntry>()
        val seen = HashSet<String>()
        for (ri in resolved) {
            val pkg = ri.activityInfo.packageName
            if (pkg == context.packageName) continue
            val act = ri.activityInfo.name
            val key = "$pkg/$act"
            if (!seen.add(key)) continue
            val label = runCatching { ri.loadLabel(pm).toString() }.getOrNull().orEmpty().ifBlank { pkg }
            val launch = Intent(Intent.ACTION_MAIN)
                .addCategory(Intent.CATEGORY_LAUNCHER)
                .setClassName(pkg, act)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED)
            val role = roleByPackage[pkg] ?: guessRole(pkg, label)
            entries.add(AppEntry(label, pkg, act, launch, role))
        }
        return sortLibrary(entries)
    }

    /** Curated iOS-style home screen grid (up to 24 icons = 4x6). */
    fun homeApps(context: Context, apps: List<AppEntry>): List<AppEntry> {
        val result = ArrayList<AppEntry>()
        val used = HashSet<String>()
        for (role in curatedOrder) {
            val app = apps.firstOrNull { it.role == role && used.add(it.key) }
            if (app != null) result.add(app)
        }
        for (app in apps) {
            if (result.size >= 24) break
            if (used.add(app.key)) result.add(app)
        }
        return result.take(24)
    }

    /** Four dock icons: Phone, Safari, Messages, Music (filled if missing). */
    fun dockApps(context: Context, apps: List<AppEntry>): List<AppEntry> {
        val result = ArrayList<AppEntry>()
        val used = HashSet<String>()
        for (role in dockRoles) {
            val app = apps.firstOrNull { it.role == role && used.add(it.key) }
            if (app != null) result.add(app)
        }
        if (result.size < 4) {
            for (app in homeApps(context, apps)) {
                if (result.size >= 4) break
                if (used.add(app.key)) result.add(app)
            }
        }
        return result.take(4)
    }

    /** iOS App Library style grouped cards. Every installed app appears in one group. */
    fun categories(apps: List<AppEntry>, homeApps: List<AppEntry>): List<AppCategory> {
        val result = ArrayList<AppCategory>()
        val suggestions = homeApps.take(8)
        if (suggestions.isNotEmpty()) result.add(AppCategory("Suggestions", suggestions))

        val comm = apps.filter { it.role in communicationRoles }
        val creative = apps.filter { it.role in creativityRoles }
        val util = apps.filter { it.role in utilityRoles }
        val grouped = (comm + creative + util).map { it.key }.toSet()
        val others = apps.filter { it.key !in grouped }

        if (comm.isNotEmpty()) result.add(AppCategory("Communication", comm))
        if (creative.isNotEmpty()) result.add(AppCategory("Creativity", creative))
        if (util.isNotEmpty()) result.add(AppCategory("Utilities", util))
        if (others.isNotEmpty()) result.add(AppCategory("Other Apps", others))
        return result
    }

    private fun sortLibrary(entries: List<AppEntry>): List<AppEntry> {
        val collator = Collator.getInstance(Locale.getDefault())
        return entries.sortedWith { a, b -> collator.compare(a.label, b.label) }
    }

    private fun resolveRolePackages(context: Context, pm: PackageManager): Map<String, String> {
        val map = HashMap<String, String>()
        fun resolveCategory(role: String, category: String) {
            val i = Intent(Intent.ACTION_MAIN).addCategory(category)
            resolvePkg(pm, i)?.let { map.putIfAbsent(it, role) }
        }
        fun resolveIntent(role: String, i: Intent) {
            resolvePkg(pm, i)?.let { map.putIfAbsent(it, role) }
        }
        resolveIntent("phone", Intent(Intent.ACTION_DIAL))
        resolveIntent("sms", Intent(Intent.ACTION_VIEW, Uri.parse("sms:12345")))
        resolveIntent("sms", Intent(Intent.ACTION_SENDTO, Uri.parse("smsto:12345")))
        resolveIntent("browser", Intent(Intent.ACTION_VIEW, Uri.parse("https://fable.os")))
        resolveIntent("camera", Intent(MediaStore.INTENT_ACTION_STILL_IMAGE_CAMERA))
        resolveIntent("clock", Intent(AlarmClock.ACTION_SHOW_ALARMS))
        resolveIntent("settings", Intent(Settings.ACTION_SETTINGS))
        resolveIntent(
            "gallery",
            Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse("content://media/external/images/media/1"), "image/*")
        )
        resolveCategory("browser", Intent.CATEGORY_APP_BROWSER)
        resolveCategory("calculator", Intent.CATEGORY_APP_CALCULATOR)
        resolveCategory("calendar", Intent.CATEGORY_APP_CALENDAR)
        resolveCategory("contacts", Intent.CATEGORY_APP_CONTACTS)
        resolveCategory("email", Intent.CATEGORY_APP_EMAIL)
        resolveCategory("files", Intent.CATEGORY_APP_FILES)
        resolveCategory("gallery", Intent.CATEGORY_APP_GALLERY)
        resolveCategory("sms", Intent.CATEGORY_APP_MESSAGING)
        resolveCategory("music", Intent.CATEGORY_APP_MUSIC)
        for (pkg in listOf("com.android.vending", "org.fdroid.fdroid", "com.aurora.store")) {
            runCatching {
                if (pm.getPackageInfo(pkg, 0) != null) map.putIfAbsent(pkg, "store")
            }
        }
        return map
    }

    private fun resolvePkg(pm: PackageManager, intent: Intent): String? {
        return runCatching {
            pm.resolveActivity(intent, PackageManager.MATCH_DEFAULT_ONLY)?.activityInfo?.packageName
        }.getOrNull()
    }

    private fun guessRole(pkg: String, label: String): String {
        val p = pkg.lowercase(Locale.ROOT)
        val l = label.lowercase(Locale.ROOT)
        fun has(vararg needles: String): Boolean = needles.any { it in p || it in l }
        return when {
            has("dialer", "phone") && !has("headphone") -> "phone"
            has("messag", "mms", "sms") -> "sms"
            has("chrome", "browser", "firefox", "opera", "safari", "jelly") -> "browser"
            has("camera", "snap") -> "camera"
            has("gallery", "photos", "album") -> "gallery"
            has("settings") -> "settings"
            has("clock", "deskclock", "alarm") -> "clock"
            has("calc") -> "calculator"
            has("calendar") -> "calendar"
            has("note") -> "notes"
            has("file", "documentsui", "document") -> "files"
            has("music", "audio", "phonograph", "eleven", "retro") -> "music"
            has("weather") -> "weather"
            has("contact") -> "contacts"
            has("vending", "fdroid", "aurora", "play store", "market", "store") -> "store"
            has("mail", "gmail", "email") -> "email"
            else -> "generic"
        }
    }
}
