package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.util.AttributeSet
import android.view.View

/** Four iOS-style cellular signal bars. */
class SignalBarsView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.WHITE }
    private val rect = RectF()

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        if (w <= 0f || h <= 0f) return
        val count = 4
        val gap = w * 0.11f
        val bw = (w - gap * (count - 1)) / count
        val heights = floatArrayOf(0.36f, 0.55f, 0.78f, 1f)
        for (i in 0 until count) {
            val left = i * (bw + gap)
            val top = h * (1f - heights[i])
            rect.set(left, top, left + bw, h)
            canvas.drawRoundRect(rect, bw * 0.4f, bw * 0.4f, paint)
        }
    }
}
