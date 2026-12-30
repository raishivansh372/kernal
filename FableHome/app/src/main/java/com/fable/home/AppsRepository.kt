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
    // iOS-like home screen order (dock apps are intentionally NOT repeated on the home grid).
    private val homeRoles = listOf(
        "calendar", "gallery", "camera", "clock",
        "email", "notes", "store", "weather",
        "maps", "calculator", "files", "contacts",
        "settings"
    )
    // iOS default dock: Phone, Safari, Messages, Music
    private val dockRoles = listOf("phone", "browser", "sms", "music")

    private val communicationRoles = setOf("phone", "sms", "email", "contacts")
    private val creativityRoles = setOf("camera", "gallery", "music", "notes")
    private val utilityRoles = setOf(
        "clock", "calculator", "calendar", "files", "settings", "weather", "store", "browser", "maps"
    )

    // System plumbing / stock launchers / setup apps that should never clutter a launcher.
    private val hiddenPackageHints = listOf(
        "launcher", "trebuchet", "quickstep", "setupwizard", "provision",
        "wallpaper", "printspooler", "htmlviewer", "cellbroadcast", "emergency",
        "traceur", "inputmethod", "keychain", "sharedstoragebackup", "musicfx",
        "captiveportal", "simtoolkit", "com.android.stk", "com.android.shell"
    )

    // Extra apps that may live in App Library but are better kept off the iOS-looking home grid.
    private val nonHomeExtraHints = listOf(
        "soundrecorder", "fmradio", "fm.radio", "googlequicksearchbox",
        "apps.wellbeing", "apps.tachyon", "apps.videos", "apps.movies",
        "apps.youtube.music", "apps.docs", "apps.drive", "apps.keep",
        "apps.tasks", "apps.podcasts", "apps.magazines", "apps.books"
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
            if (isHidden(pkg, label)) continue
            val launch = Intent(Intent.ACTION_MAIN)
                .addCategory(Intent.CATEGORY_LAUNCHER)
                .setClassName(pkg, act)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED)
            val role = roleByPackage[pkg] ?: guessRole(pkg, label)
            entries.add(AppEntry(label, pkg, act, launch, role))
        }
        return sortLibrary(entries)
    }

    private fun isHidden(pkg: String, label: String): Boolean {
        val p = pkg.lowercase(Locale.ROOT)
        val l = label.lowercase(Locale.ROOT)
        return hiddenPackageHints.any { it in p } || l == "sim toolkit" || l == "sim card"
    }

    private fun isHomeExtra(app: AppEntry): Boolean {
        val p = app.packageName.lowercase(Locale.ROOT)
        val l = app.label.lowercase(Locale.ROOT)
        return nonHomeExtraHints.none { it in p } &&
            l != "recorder" && l != "fm radio" && l != "sim toolkit"
    }

    private fun pickDockApps(apps: List<AppEntry>): List<AppEntry> {
        val result = ArrayList<AppEntry>()
        val used = HashSet<String>()
        for (role in dockRoles) {
            val app = apps.firstOrNull { it.role == role && used.add(it.key) }
            if (app != null) result.add(app)
        }
        if (result.size < 4) {
            for (app in apps) {
                if (result.size >= 4) break
                if (used.add(app.key) && isHomeExtra(app)) result.add(app)
            }
        }
        return result.take(4)
    }

    /** Four dock icons: Phone, Safari, Messages, Music (filled if any role is missing). */
    fun dockApps(context: Context, apps: List<AppEntry>): List<AppEntry> {
        return pickDockApps(apps)
    }

    /** Curated iOS-style home screen grid (up to 24 icons = 4x6). */
    fun homeApps(context: Context, apps: List<AppEntry>): List<AppEntry> {
        val dockKeys = pickDockApps(apps).map { it.key }.toSet()
        val result = ArrayList<AppEntry>()
        val used = HashSet<String>(dockKeys)
        for (role in homeRoles) {
            val app = apps.firstOrNull { it.role == role && used.add(it.key) }
            if (app != null) result.add(app)
        }
        for (app in apps) {
            if (result.size >= 24) break
            if (used.contains(app.key)) continue
            if (!isHomeExtra(app)) continue
            used.add(app.key)
            result.add(app)
        }
        return result.take(24)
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
        resolveIntent("maps", Intent(Intent.ACTION_VIEW, Uri.parse("geo:0,0?q=fable")))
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

        // Exact-ish package matches for common AOSP / LineageOS / Google apps.
        when {
            p == "com.android.dialer" || p == "com.google.android.dialer" || p.endsWith(".dialer") -> return "phone"
            p == "com.android.messaging" || p == "com.google.android.apps.messaging" -> return "sms"
            p == "org.lineageos.jelly" || p == "com.android.browser" || p == "com.android.chrome" ||
                p == "com.google.android.apps.chrome" || p == "com.chrome.beta" -> return "browser"
            p == "com.android.camera2" || p == "org.lineageos.snap" || p.startsWith("com.android.camera") -> return "camera"
            p == "com.android.gallery3d" || p == "com.google.android.apps.photos" || p.endsWith(".gallery") -> return "gallery"
            p == "com.android.deskclock" || p == "com.google.android.deskclock" || p == "com.android.clock" -> return "clock"
            p == "com.android.calendar" || p == "com.google.android.calendar" -> return "calendar"
            p == "com.android.contacts" || p == "com.google.android.contacts" -> return "contacts"
            p == "com.android.calculator2" || p == "com.google.android.calculator" -> return "calculator"
            p == "com.android.documentsui" || p == "com.google.android.apps.nbu.files" || p == "com.android.files" -> return "files"
            p == "com.android.settings" -> return "settings"
            p == "com.android.notes" || p == "com.google.android.keep" -> return "notes"
            p == "org.lineageos.eleven" || p == "com.android.music" || p == "com.retro.musicplayer" -> return "music"
            p == "com.android.email" || p == "com.google.android.gm" -> return "email"
            p == "com.google.android.apps.maps" || p == "com.android.maps" -> return "maps"
            p == "com.android.vending" || p == "org.fdroid.fdroid" || p == "com.aurora.store" -> return "store"
        }

        fun has(vararg needles: String): Boolean = needles.any { it in p || it in l }
        return when {
            has("dialer", "phone") && !has("headphone", "earphone") -> "phone"
            has("messag", "mms", "sms") -> "sms"
            has("chrome", "browser", "firefox", "opera", "safari", "jelly") -> "browser"
            has("camera", "snap") -> "camera"
            has("gallery", "photos", "album") -> "gallery"
            has("settings") -> "settings"
            has("clock", "deskclock", "alarm") -> "clock"
            has("calc") -> "calculator"
            has("calendar") -> "calendar"
            has("note") -> "notes"
            has("file", "documentsui", "document") && !has("profile") -> "files"
            has("music", "audio", "phonograph", "eleven", "retro") -> "music"
            has("weather") -> "weather"
            has("contact") -> "contacts"
            has("vending", "fdroid", "aurora", "play store", "market", "store") -> "store"
            has("maps", "map") && !has("wallpaper", "bitmap") -> "maps"
            has("mail", "gmail", "email") -> "email"
            else -> "generic"
        }
    }
}
