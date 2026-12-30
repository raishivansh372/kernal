package com.fable.home

import android.Manifest
import android.app.Activity
import android.app.ActivityOptions
import android.app.AlertDialog
import android.bluetooth.BluetoothManager
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.hardware.camera2.CameraCharacteristics
import android.hardware.camera2.CameraManager
import android.media.AudioManager
import android.net.Uri
import android.net.wifi.WifiManager
import android.os.BatteryManager
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.text.TextUtils
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.widget.GridLayout
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import kotlin.math.roundToInt

class HomeActivity : Activity() {

    private lateinit var wallpaper: WallpaperView
    private lateinit var pager: HomePager
    private lateinit var homeGrid: LinearLayout
    private lateinit var libraryGrid: GridLayout
    private lateinit var dock: LinearLayout
    private lateinit var pageDots: LinearLayout
    private lateinit var clock: TextView
    private lateinit var batteryView: BatteryView
    private lateinit var controlCenter: ControlCenterView
    private lateinit var ccGesture: View

    private var apps: List<AppEntry> = emptyList()
    private var homeApps: List<AppEntry> = emptyList()
    private var dockApps: List<AppEntry> = emptyList()

    private val liveIcons = ArrayList<AppIconView>()
    private val liveImages = ArrayList<ImageView>()

    private var flashOn = false
    private var pendingFlashToggle = false
    private var askedWriteSettings = false
    private var wifiOn = false
    private var bluetoothOn = false
    private var airplaneOn = false

    private val handler = Handler(Looper.getMainLooper())
    private val clockTick = object : Runnable {
        override fun run() {
            updateClock()
            refreshLiveIcons()
            handler.postDelayed(this, 15_000L)
        }
    }

    private val batteryReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context?, intent: Intent?) {
            intent?.let { updateBatteryFromIntent(it) }
        }
    }

    private val packageReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context?, intent: Intent?) {
            populate()
        }
    }

    private val writeSettingsLauncher = 2001

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_home)
        hideSystemBars()

        wallpaper = findViewById(R.id.wallpaper)
        pager = findViewById(R.id.pager)
        dock = findViewById(R.id.dock)
        pageDots = findViewById(R.id.page_dots)
        clock = findViewById(R.id.clock)
        batteryView = findViewById(R.id.battery_view)
        controlCenter = findViewById(R.id.control_center)
        ccGesture = findViewById(R.id.cc_gesture)

        val searchPill = findViewById<TextView>(R.id.search_pill)
        searchPill.setOnClickListener { openSearch() }

        val homePage = layoutInflater.inflate(R.layout.page_home, pager, false)
        homeGrid = homePage.findViewById(R.id.home_grid)
        val libraryPage = layoutInflater.inflate(R.layout.page_library, pager, false)
        libraryGrid = libraryPage.findViewById(R.id.library_grid)
        libraryPage.findViewById<View>(R.id.library_search_pill).setOnClickListener { openSearch() }
        pager.addPage(homePage)
        pager.addPage(libraryPage)
        pager.onPageChanged = { updateDots(it) }
        buildDots()

        setupControlCenter()
        setupControlCenterGesture()
        populate()
        updateClock()
        handler.post(clockTick)
    }

    override fun onResume() {
        super.onResume()
        hideSystemBars()
        handler.removeCallbacks(clockTick)
        handler.post(clockTick)
        val stickyFilter = IntentFilter(Intent.ACTION_BATTERY_CHANGED)
        val sticky = if (Build.VERSION.SDK_INT >= 33) {
            registerReceiver(batteryReceiver, stickyFilter, Context.RECEIVER_EXPORTED)
        } else {
            registerReceiver(batteryReceiver, stickyFilter)
        }
        sticky?.let { updateBatteryFromIntent(it) }
        val filter = IntentFilter().apply {
            addAction(Intent.ACTION_PACKAGE_ADDED)
            addAction(Intent.ACTION_PACKAGE_REMOVED)
            addAction(Intent.ACTION_PACKAGE_CHANGED)
            addAction(Intent.ACTION_PACKAGE_REPLACED)
            addDataScheme("package")
        }
        if (Build.VERSION.SDK_INT >= 33) {
            registerReceiver(packageReceiver, filter, Context.RECEIVER_EXPORTED)
        } else {
            registerReceiver(packageReceiver, filter)
        }
        refreshTiles()
    }

    override fun onPause() {
        super.onPause()
        runCatching { unregisterReceiver(batteryReceiver) }
        runCatching { unregisterReceiver(packageReceiver) }
        handler.removeCallbacks(clockTick)
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hideSystemBars()
    }

    override fun onDestroy() {
        super.onDestroy()
        handler.removeCallbacks(clockTick)
        if (flashOn) {
            setTorch(false)
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() {
        if (controlCenter.isOpen) {
            controlCenter.close()
            return
        }
        if (pager.currentPage() != 0) {
            pager.goToPage(0)
            return
        }
        // Launcher: do not exit on back.
    }

    private fun openSearch() {
        startActivity(Intent(this, SearchActivity::class.java))
        overridePendingTransition(android.R.anim.fade_in, android.R.anim.fade_out)
    }

    // ---------- Apps ----------

    private fun populate() {
        apps = AppsRepository.load(this)
        homeApps = AppsRepository.homeApps(this, apps)
        dockApps = AppsRepository.dockApps(this, apps)

        homeGrid.removeAllViews()
        libraryGrid.removeAllViews()
        dock.removeAllViews()
        liveIcons.clear()
        liveImages.clear()

        val widthDp = resources.displayMetrics.widthPixels / resources.displayMetrics.density
        // iOS icons are ~15.5% of screen width; clamp for small / large panels.
        val iconDp = (widthDp * 0.156f).roundToInt().coerceIn(52, 66)
        val dockIconDp = (widthDp * 0.164f).roundToInt().coerceIn(54, 68)

        // Build a true 4×6 grid: every row gets the same height and every icon
        // is centred in its cell, so the arrangement never clips or drifts.
        val items = homeApps.take(HOME_ROWS * HOME_COLS)
        for (rowIndex in 0 until HOME_ROWS) {
            val row = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
                layoutParams = LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f
                )
            }
            for (colIndex in 0 until HOME_COLS) {
                val cellParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
                val entry = items.getOrNull(rowIndex * HOME_COLS + colIndex)
                if (entry != null) {
                    val icon = AppIconView(this).apply {
                        gravity = Gravity.CENTER
                        bind(entry, true, iconDp)
                    }
                    attachTap(icon, entry)
                    if (entry.role == "clock" || entry.role == "calendar") liveIcons.add(icon)
                    row.addView(icon, cellParams)
                } else {
                    row.addView(View(this), cellParams)
                }
            }
            homeGrid.addView(row)
        }

        buildLibraryCards()
        for (entry in dockApps.take(4)) {
            val icon = AppIconView(this).apply {
                gravity = Gravity.CENTER
                bind(entry, false, dockIconDp)
            }
            attachTap(icon, entry)
            if (entry.role == "clock" || entry.role == "calendar") liveIcons.add(icon)
            val lp = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 1f)
            dock.addView(icon, lp)
        }
    }

    private fun buildLibraryCards() {
        val cats = AppsRepository.categories(apps, homeApps)
        val previewSize = dp(31)
        for (cat in cats) {
            val card = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                gravity = Gravity.CENTER_HORIZONTAL
                background = getDrawable(R.drawable.bg_library_card)
                setPadding(dp(11), dp(11), dp(11), dp(10))
                isClickable = true
                isFocusable = true
                setOnClickListener { openCategory(cat) }
            }
            val preview = cat.apps.take(9)
            // iOS App Library card preview: 3×3 mini icon grid.
            for (row in 0 until 3) {
                val rowLayout = LinearLayout(this).apply {
                    orientation = LinearLayout.HORIZONTAL
                    gravity = Gravity.CENTER_HORIZONTAL
                }
                for (col in 0 until 3) {
                    val idx = row * 3 + col
                    val app = preview.getOrNull(idx)
                    val iv = ImageView(this)
                    iv.layoutParams = LinearLayout.LayoutParams(previewSize, previewSize).apply {
                        setMargins(dp(2), dp(2), dp(2), dp(2))
                    }
                    iv.scaleType = ImageView.ScaleType.FIT_CENTER
                    if (app != null) {
                        iv.setImageDrawable(IconFactory.drawable(this@HomeActivity, app, previewSize))
                        iv.contentDescription = app.label
                        iv.setOnClickListener { launch(app, iv) }
                        if (app.role == "clock" || app.role == "calendar") liveImages.add(iv)
                    } else {
                        iv.alpha = 0f
                    }
                    rowLayout.addView(iv)
                }
                card.addView(rowLayout)
            }
            val title = TextView(this).apply {
                text = cat.title
                gravity = Gravity.CENTER
                setTextColor(Color.WHITE)
                textSize = 13f
                maxLines = 1
                ellipsize = TextUtils.TruncateAt.END
                includeFontPadding = false
                setShadowLayer(3f, 0f, 1f, 0x99000000.toInt())
                layoutParams = LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT,
                    LinearLayout.LayoutParams.WRAP_CONTENT
                ).apply { topMargin = dp(5) }
            }
            card.addView(title)
            val lp = GridLayout.LayoutParams()
            lp.width = 0
            lp.height = android.view.ViewGroup.LayoutParams.WRAP_CONTENT
            lp.columnSpec = GridLayout.spec(GridLayout.UNDEFINED, 1f)
            lp.rowSpec = GridLayout.spec(GridLayout.UNDEFINED)
            lp.setMargins(dp(5), dp(5), dp(5), dp(5))
            libraryGrid.addView(card, lp)
        }
    }

    private fun openCategory(cat: AppCategory) {
        val intent = Intent(this, CategoryActivity::class.java)
        intent.putExtra("title", cat.title)
        intent.putStringArrayListExtra("keys", ArrayList(cat.apps.map { it.key }))
        startActivity(intent)
        overridePendingTransition(android.R.anim.fade_in, android.R.anim.fade_out)
    }

    private fun attachTap(icon: AppIconView, entry: AppEntry) {
        icon.setOnClickListener { launch(entry, icon) }
        icon.setOnLongClickListener {
            showAppMenu(entry)
            true
        }
    }

    private fun launch(entry: AppEntry, source: View?) {
        try {
            val src = source ?: wallpaper
            val opts = ActivityOptions.makeScaleUpAnimation(
                src, 0, 0,
                src.width.coerceAtLeast(1),
                src.height.coerceAtLeast(1)
            ).toBundle()
            startActivity(entry.intent, opts)
        } catch (e: Exception) {
            Toast.makeText(this, "Cannot open ${entry.label}", Toast.LENGTH_SHORT).show()
        }
    }

    private fun showAppMenu(entry: AppEntry) {
        val options = arrayOf("App info", "Uninstall")
        AlertDialog.Builder(this)
            .setTitle(entry.label)
            .setItems(options) { _, which ->
                if (which == 0) {
                    safeStart(
                        Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.fromParts("package", entry.packageName, null))
                    )
                } else {
                    try {
                        startActivity(Intent(Intent.ACTION_DELETE, Uri.fromParts("package", entry.packageName, null)))
                    } catch (e: Exception) {
                        Toast.makeText(this, "Cannot uninstall", Toast.LENGTH_SHORT).show()
                    }
                }
            }
            .show()
    }

    private fun safeStart(intent: Intent) {
        runCatching { startActivity(intent) }.onFailure {
            Toast.makeText(this, "Not available", Toast.LENGTH_SHORT).show()
        }
    }

    // ---------- Status bar ----------

    private fun updateClock() {
        clock.text = SimpleDateFormat("h:mm", Locale.getDefault()).format(Date())
    }

    private fun refreshLiveIcons() {
        for (v in liveIcons) v.refreshLive()
        for (v in liveImages) v.invalidate()
    }

    private fun updateBatteryFromIntent(intent: Intent) {
        val level = intent.getIntExtra(BatteryManager.EXTRA_LEVEL, -1)
        val scale = intent.getIntExtra(BatteryManager.EXTRA_SCALE, 100)
        val status = intent.getIntExtra(BatteryManager.EXTRA_STATUS, -1)
        val charging = status == BatteryManager.BATTERY_STATUS_CHARGING || status == BatteryManager.BATTERY_STATUS_FULL
        if (level >= 0 && scale > 0) {
            val pct = (level * 100 / scale).coerceIn(0, 100)
            batteryView.setLevel(pct, charging)
        }
    }

    private fun buildDots() {
        pageDots.removeAllViews()
        for (i in 0 until 2) {
            val dot = View(this)
            val size = dp(7)
            val lp = LinearLayout.LayoutParams(size, size)
            lp.setMargins(dp(4), 0, dp(4), 0)
            dot.layoutParams = lp
            dot.background = GradientDrawable().apply {
                shape = GradientDrawable.OVAL
                setColor(Color.WHITE)
            }
            pageDots.addView(dot)
        }
        updateDots(pager.currentPage())
    }

    private fun updateDots(page: Int) {
        for (i in 0 until pageDots.childCount) {
            val child = pageDots.getChildAt(i)
            val bg = child.background?.mutate() as? GradientDrawable ?: continue
            bg.setColor(Color.WHITE)
            child.alpha = if (i == page) 1f else 0.38f
        }
    }

    // ---------- Control Center ----------

    private fun setupControlCenter() {
        controlCenter.brightnessSlider.setIcon(R.drawable.ic_brightness)
        controlCenter.volumeSlider.setIcon(R.drawable.ic_volume)

        val storedBrightness = Settings.System.getInt(contentResolver, Settings.System.SCREEN_BRIGHTNESS, 128)
        controlCenter.brightnessSlider.setValue(storedBrightness / 255f)
        controlCenter.brightnessSlider.onChanged = { v -> applyBrightness(v) }

        val audio = getSystemService(AUDIO_SERVICE) as AudioManager
        val maxVol = audio.getStreamMaxVolume(AudioManager.STREAM_MUSIC)
        val curVol = audio.getStreamVolume(AudioManager.STREAM_MUSIC)
        controlCenter.volumeSlider.setValue(if (maxVol > 0) curVol.toFloat() / maxVol else 0f)
        controlCenter.volumeSlider.onChanged = { v ->
            val target = (v * maxVol).roundToInt().coerceIn(0, maxVol)
            runCatching { audio.setStreamVolume(AudioManager.STREAM_MUSIC, target, 0) }
        }

        controlCenter.tileWifi.setOnClickListener { openWifiPanel() }
        controlCenter.tileBluetooth.setOnClickListener { toggleBluetooth() }
        controlCenter.tileAirplane.setOnClickListener {
            safeStart(Intent(Settings.ACTION_AIRPLANE_MODE_SETTINGS))
        }
        controlCenter.tileFlashlight.setOnClickListener { requestFlashlightToggle() }
        controlCenter.tileDark.setOnClickListener {
            wallpaper.setDarkMode(!wallpaper.isDark)
            refreshTiles()
        }
        controlCenter.tileTheme.setOnClickListener {
            wallpaper.cycleTheme()
            refreshTiles()
        }
        controlCenter.tileSettings.setOnClickListener { safeStart(Intent(Settings.ACTION_SETTINGS)) }
        refreshTiles()
    }

    private fun setupControlCenterGesture() {
        ccGesture.setOnTouchListener(object : View.OnTouchListener {
            private var startY = 0f
            private var moved = false

            override fun onTouch(v: View, event: MotionEvent): Boolean {
                when (event.actionMasked) {
                    MotionEvent.ACTION_DOWN -> {
                        startY = event.rawY
                        moved = false
                        v.isPressed = true
                        return true
                    }
                    MotionEvent.ACTION_MOVE -> {
                        if (event.rawY - startY > dp(18)) {
                            moved = true
                            v.isPressed = false
                            if (!controlCenter.isOpen) openControlCenter()
                        }
                        return true
                    }
                    MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                        v.isPressed = false
                        if (!moved && event.actionMasked == MotionEvent.ACTION_UP) openControlCenter()
                        return true
                    }
                }
                return true
            }
        })
    }

    private fun openControlCenter() {
        refreshTiles()
        syncSliders()
        controlCenter.open()
    }

    private fun syncSliders() {
        val storedBrightness = Settings.System.getInt(contentResolver, Settings.System.SCREEN_BRIGHTNESS, 128)
        controlCenter.brightnessSlider.setValue(storedBrightness / 255f)
        val audio = getSystemService(AUDIO_SERVICE) as AudioManager
        val maxVol = audio.getStreamMaxVolume(AudioManager.STREAM_MUSIC)
        val curVol = audio.getStreamVolume(AudioManager.STREAM_MUSIC)
        controlCenter.volumeSlider.setValue(if (maxVol > 0) curVol.toFloat() / maxVol else 0f)
    }

    private fun refreshTiles() {
        wifiOn = runCatching {
            (getSystemService(WIFI_SERVICE) as WifiManager).isWifiEnabled
        }.getOrDefault(false)
        bluetoothOn = runCatching {
            (getSystemService(BLUETOOTH_SERVICE) as BluetoothManager).adapter?.isEnabled == true
        }.getOrDefault(false)
        airplaneOn = runCatching {
            Settings.Global.getInt(contentResolver, Settings.Global.AIRPLANE_MODE_ON, 0) == 1
        }.getOrDefault(false)

        controlCenter.tileWifi.setTile(R.drawable.ic_wifi, "Wi-Fi", wifiOn, 0xFF0A84FF.toInt(), Color.WHITE)
        controlCenter.tileBluetooth.setTile(R.drawable.ic_bluetooth, "Bluetooth", bluetoothOn, 0xFF0A84FF.toInt(), Color.WHITE)
        controlCenter.tileAirplane.setTile(R.drawable.ic_airplane, "Airplane", airplaneOn, 0xFFFF9F0A.toInt(), Color.WHITE)
        controlCenter.tileFlashlight.setTile(
            R.drawable.ic_flashlight, "Flashlight", flashOn, 0xFFFFFFFF.toInt(), 0xFF000000.toInt()
        )
        controlCenter.tileDark.setData(
            R.drawable.ic_moon,
            "Dark Mode",
            if (wallpaper.isDark) "On" else "Off",
            wallpaper.isDark,
            0xFF0A84FF.toInt()
        )
        controlCenter.tileTheme.setData(
            R.drawable.ic_wallpaper,
            "Wallpaper",
            "Theme ${wallpaper.currentThemeIndex + 1}",
            false,
            0xFF0A84FF.toInt()
        )
        controlCenter.tileSettings.setData(
            R.drawable.ic_gear,
            "Settings",
            "System settings",
            false,
            0xFF0A84FF.toInt()
        )
    }

    private fun openWifiPanel() {
        try {
            startActivity(Intent("android.settings.panel.action.WIFI"))
        } catch (e: Exception) {
            safeStart(Intent(Settings.ACTION_WIFI_SETTINGS))
        }
    }

    private fun toggleBluetooth() {
        val adapter = (getSystemService(BLUETOOTH_SERVICE) as? BluetoothManager)?.adapter
        if (adapter == null) {
            Toast.makeText(this, "No Bluetooth", Toast.LENGTH_SHORT).show()
            return
        }
        try {
            val turnOn = !adapter.isEnabled
            @Suppress("DEPRECATION")
            val ok = if (turnOn) adapter.enable() else adapter.disable()
            if (ok) {
                bluetoothOn = turnOn
                controlCenter.tileBluetooth.setTile(
                    R.drawable.ic_bluetooth, "Bluetooth", bluetoothOn, 0xFF0A84FF.toInt(), Color.WHITE
                )
            } else {
                safeStart(Intent(Settings.ACTION_BLUETOOTH_SETTINGS))
            }
        } catch (e: SecurityException) {
            safeStart(Intent(Settings.ACTION_BLUETOOTH_SETTINGS))
        }
    }

    private fun applyBrightness(v: Float) {
        val clamped = v.coerceIn(0.01f, 1f)
        val attrs = window.attributes
        attrs.screenBrightness = clamped
        window.attributes = attrs
        if (Settings.System.canWrite(this)) {
            runCatching {
                Settings.System.putInt(
                    contentResolver,
                    Settings.System.SCREEN_BRIGHTNESS,
                    (clamped * 255f).roundToInt().coerceIn(0, 255)
                )
            }
        } else if (!askedWriteSettings) {
            askedWriteSettings = true
            Toast.makeText(this, "Allow 'Modify system settings' for brightness", Toast.LENGTH_LONG).show()
            runCatching {
                startActivityForResult(
                    Intent(Settings.ACTION_MANAGE_WRITE_SETTINGS, Uri.parse("package:$packageName")),
                    writeSettingsLauncher
                )
            }
        }
    }

    private fun requestFlashlightToggle() {
        if (checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED) {
            pendingFlashToggle = true
            requestPermissions(arrayOf(Manifest.permission.CAMERA), REQ_CAMERA)
            return
        }
        toggleTorch()
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == REQ_CAMERA) {
            val granted = grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED
            if (pendingFlashToggle) {
                pendingFlashToggle = false
                if (granted) toggleTorch() else Toast.makeText(this, "Camera permission needed for flashlight", Toast.LENGTH_SHORT).show()
            }
        }
    }

    private fun toggleTorch() {
        val cameraManager = getSystemService(CAMERA_SERVICE) as CameraManager
        val cameraId = runCatching {
            cameraManager.cameraIdList.firstOrNull { id ->
                cameraManager.getCameraCharacteristics(id).get(CameraCharacteristics.FLASH_INFO_AVAILABLE) == true
            }
        }.getOrNull()
        if (cameraId == null) {
            Toast.makeText(this, "No flashlight on this device", Toast.LENGTH_SHORT).show()
            return
        }
        val target = !flashOn
        val ok = runCatching { cameraManager.setTorchMode(cameraId, target) }.isSuccess
        flashOn = if (ok) target else false
        controlCenter.tileFlashlight.setTile(
            R.drawable.ic_flashlight, "Flashlight", flashOn, 0xFFFFFFFF.toInt(), 0xFF000000.toInt()
        )
        if (!ok) Toast.makeText(this, "Flashlight unavailable", Toast.LENGTH_SHORT).show()
    }

    private fun setTorch(on: Boolean) {
        val cameraManager = getSystemService(CAMERA_SERVICE) as CameraManager
        runCatching {
            val cameraId = cameraManager.cameraIdList.firstOrNull { id ->
                cameraManager.getCameraCharacteristics(id).get(CameraCharacteristics.FLASH_INFO_AVAILABLE) == true
            }
            if (cameraId != null) cameraManager.setTorchMode(cameraId, on)
        }
        flashOn = false
    }

    companion object {
        private const val REQ_CAMERA = 1001
        private const val HOME_ROWS = 6
        private const val HOME_COLS = 4
    }
}
