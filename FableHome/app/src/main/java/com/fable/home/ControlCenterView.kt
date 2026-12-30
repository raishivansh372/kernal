package com.fable.home

import android.content.Context
import android.util.AttributeSet
import android.view.LayoutInflater
import android.view.animation.AccelerateInterpolator
import android.view.animation.DecelerateInterpolator
import android.widget.FrameLayout
import android.widget.LinearLayout

class ControlCenterView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : FrameLayout(context, attrs) {

    private val panel: LinearLayout
    val tileWifi: CircleTileView
    val tileBluetooth: CircleTileView
    val tileAirplane: CircleTileView
    val tileFlashlight: CircleTileView
    val tileDark: SmallTileView
    val tileTheme: SmallTileView
    val tileSettings: SmallTileView
    val brightnessSlider: FableSliderView
    val volumeSlider: FableSliderView

    val isOpen: Boolean get() = visibility == VISIBLE

    init {
        val root = LayoutInflater.from(context).inflate(R.layout.view_control_center, this, false)
        addView(root)
        root.setOnClickListener { close() }
        panel = root.findViewById(R.id.cc_panel)
        panel.isClickable = true
        panel.setOnClickListener { }
        tileWifi = root.findViewById(R.id.tile_wifi)
        tileBluetooth = root.findViewById(R.id.tile_bluetooth)
        tileAirplane = root.findViewById(R.id.tile_airplane)
        tileFlashlight = root.findViewById(R.id.tile_flashlight)
        tileDark = root.findViewById(R.id.tile_dark)
        tileTheme = root.findViewById(R.id.tile_theme)
        tileSettings = root.findViewById(R.id.tile_settings)
        brightnessSlider = root.findViewById(R.id.slider_brightness)
        volumeSlider = root.findViewById(R.id.slider_volume)
    }

    fun open() {
        if (visibility == VISIBLE) return
        visibility = VISIBLE
        panel.animate().cancel()
        panel.translationY = -context.dp(620).toFloat()
        panel.alpha = 0f
        panel.animate()
            .translationY(0f)
            .alpha(1f)
            .setDuration(240)
            .setInterpolator(DecelerateInterpolator())
            .start()
    }

    fun close() {
        if (visibility != VISIBLE) return
        panel.animate().cancel()
        panel.animate()
            .translationY(-(panel.height + context.dp(30)).toFloat())
            .alpha(0f)
            .setDuration(180)
            .setInterpolator(AccelerateInterpolator())
            .withEndAction {
                visibility = GONE
                panel.translationY = 0f
                panel.alpha = 1f
            }
            .start()
    }
}
