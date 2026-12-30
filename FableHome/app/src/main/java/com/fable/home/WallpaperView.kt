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

/** Layered iOS-style abstract gradient wallpapers drawn straight to canvas. */
class WallpaperView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private data class Theme(
        val colors: IntArray,
        val blobA: Int,
        val blobB: Int,
        val blobC: Int,
        val blobD: Int,
        val dark: Boolean
    )

    private val themes = arrayOf(
        // iOS Blue
        Theme(
            intArrayOf(0xFF040D24.toInt(), 0xFF0A2C6E.toInt(), 0xFF0A5CB8.toInt(), 0xFF2BC4F0.toInt()),
            0xAA31D6FF.toInt(), 0x886A5CFF.toInt(), 0x77007AFF.toInt(), 0x55FF5BC8.toInt(), true
        ),
        // Sunset
        Theme(
            intArrayOf(0xFF22082E.toInt(), 0xFF5E166B.toInt(), 0xFFC5326A.toInt(), 0xFFFF9A5A.toInt()),
            0x99FF7A8A.toInt(), 0x88FFB05C.toInt(), 0x777A5CFF.toInt(), 0x55FF4D6D.toInt(), true
        ),
        // Aurora
        Theme(
            intArrayOf(0xFF02161C.toInt(), 0xFF06403E.toInt(), 0xFF0B7A6B.toInt(), 0xFF42D6B0.toInt()),
            0x9940E0D0.toInt(), 0x7738B6FF.toInt(), 0x66C6FF6B.toInt(), 0x5517A398.toInt(), true
        ),
        // Rose Dusk
        Theme(
            intArrayOf(0xFF2A1038.toInt(), 0xFF4B1E6E.toInt(), 0xFF8A3AA0.toInt(), 0xFFE86AA8.toInt()),
            0x99FF5BA8.toInt(), 0x88FFA45C.toInt(), 0x776A5CFF.toInt(), 0x55FF3B7A.toInt(), true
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
            w * 0.1f, 0f, w * 0.7f, h,
            theme.colors, floatArrayOf(0f, 0.36f, 0.72f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, w, h, bgPaint)

        drawBlob(canvas, w * 0.12f, h * 0.16f, w * 0.95f, theme.blobA)
        drawBlob(canvas, w * 0.92f, h * 0.36f, w * 0.82f, theme.blobB)
        drawBlob(canvas, w * 0.26f, h * 0.62f, w * 0.88f, theme.blobC)
        drawBlob(canvas, w * 0.82f, h * 0.86f, w * 0.72f, theme.blobD)
        drawBlob(canvas, w * 0.45f, h * 0.44f, w * 0.46f, 0x33FFFFFF)

        // soft top sheen
        bgPaint.shader = RadialGradient(
            w * 0.22f, h * 0.06f, w * 0.8f,
            0x2EFFFFFF, 0x00FFFFFF, Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, w, h, bgPaint)
        bgPaint.shader = null
    }

    private fun drawBlob(canvas: Canvas, cx: Float, cy: Float, radius: Float, color: Int) {
        if (radius <= 0f) return
        val transparent = Color.argb(0, Color.red(color), Color.green(color), Color.blue(color))
        blobPaint.shader = RadialGradient(
            cx, cy, radius,
            intArrayOf(color, color, transparent),
            floatArrayOf(0f, 0.45f, 1f),
            Shader.TileMode.CLAMP
        )
        canvas.drawCircle(cx, cy, radius, blobPaint)
        blobPaint.shader = null
    }
}
