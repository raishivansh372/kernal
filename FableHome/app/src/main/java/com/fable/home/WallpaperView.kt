package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.RadialGradient
import android.graphics.Shader
import android.util.AttributeSet
import android.view.View

/** iOS-26-style layered gradient wallpaper drawn straight to canvas. */
class WallpaperView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private data class Theme(
        val colors: IntArray,
        val blobA: Int,
        val blobB: Int,
        val blobC: Int,
        val dark: Boolean
    )

    private val themes = arrayOf(
        Theme(
            intArrayOf(0xFF071A3A.toInt(), 0xFF0E3F8C.toInt(), 0xFF0FA3B1.toInt()),
            0x8837C6FF.toInt(), 0x665A6CFF.toInt(), 0x44FF6EC7.toInt(), true
        ),
        Theme(
            intArrayOf(0xFF2A0F3A.toInt(), 0xFF6B1F7A.toInt(), 0xFFE94E77.toInt()),
            0x77FF7AB6.toInt(), 0x66FFB86B.toInt(), 0x557A5CFF.toInt(), true
        ),
        Theme(
            intArrayOf(0xFF031D1E.toInt(), 0xFF0B4F4A.toInt(), 0xFF17A398.toInt()),
            0x7740E0D0.toInt(), 0x5538B6FF.toInt(), 0x44C6FF6B.toInt(), true
        ),
        Theme(
            intArrayOf(0xFFBFE0FF.toInt(), 0xFFE4C7FF.toInt(), 0xFFFFD6E8.toInt()),
            0x99FFFFFF.toInt(), 0x887AB8FF.toInt(), 0x66FF9EC4.toInt(), false
        )
    )

    private val bgPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val blobPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private var themeIndex = 0

    val isDark: Boolean get() = themes[themeIndex % themes.size].dark
    val currentThemeIndex: Int get() = themeIndex

    fun setTheme(index: Int) {
        themeIndex = ((index % themes.size) + themes.size) % themes.size
        invalidate()
    }

    fun cycleTheme() {
        setTheme((themeIndex + 1) % themes.size)
    }

    fun setDarkMode(dark: Boolean) {
        setTheme(if (dark) 0 else 3)
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        if (w <= 0f || h <= 0f) return
        val theme = themes[themeIndex % themes.size]

        bgPaint.shader = LinearGradient(
            0f, 0f, w * 0.35f, h,
            theme.colors, floatArrayOf(0f, 0.5f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, w, h, bgPaint)

        drawBlob(canvas, w * 0.18f, h * 0.20f, w * 0.72f, theme.blobA)
        drawBlob(canvas, w * 0.88f, h * 0.42f, w * 0.62f, theme.blobB)
        drawBlob(canvas, w * 0.30f, h * 0.88f, w * 0.78f, theme.blobC)
        drawBlob(canvas, w * 0.72f, h * 0.74f, w * 0.45f, theme.blobA)
    }

    private fun drawBlob(canvas: Canvas, cx: Float, cy: Float, radius: Float, color: Int) {
        if (radius <= 0f) return
        val transparent = Color.argb(0, Color.red(color), Color.green(color), Color.blue(color))
        blobPaint.shader = RadialGradient(cx, cy, radius, color, transparent, Shader.TileMode.CLAMP)
        canvas.drawCircle(cx, cy, radius, blobPaint)
    }
}
