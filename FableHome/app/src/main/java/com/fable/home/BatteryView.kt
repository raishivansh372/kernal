package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.util.AttributeSet
import android.view.View

/** Tiny iOS-style battery outline + fill. */
class BatteryView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private var level = 100
    private var charging = false
    private val stroke = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        style = Paint.Style.STROKE
        strokeWidth = context.dpF(1.2f)
    }
    private val fill = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.FILL }
    private val body = RectF()
    private val nub = RectF()

    fun setLevel(percent: Int, isCharging: Boolean = false) {
        level = percent.coerceIn(0, 100)
        charging = isCharging
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        if (w <= 0f || h <= 0f) return
        val pad = stroke.strokeWidth / 2f
        val nubW = w * 0.07f
        val bodyRight = w - nubW - pad
        body.set(pad, pad, bodyRight, h - pad)
        val r = h * 0.28f
        stroke.color = Color.argb(220, 255, 255, 255)
        canvas.drawRoundRect(body, r, r, stroke)

        nub.set(bodyRight + stroke.strokeWidth * 0.4f, h * 0.33f, w - pad, h * 0.67f)
        fill.color = Color.argb(220, 255, 255, 255)
        canvas.drawRoundRect(nub, nub.height() * 0.4f, nub.height() * 0.4f, fill)

        val innerPad = stroke.strokeWidth * 1.8f
        val maxFill = body.width() - innerPad * 2f
        val fillW = maxFill * (level / 100f)
        if (fillW > 0f) {
            val left = body.left + innerPad
            val top = body.top + innerPad
            val bottom = body.bottom - innerPad
            fill.color = if (charging) Color.rgb(52, 199, 89) else Color.WHITE
            canvas.drawRoundRect(RectF(left, top, left + fillW, bottom), r * 0.5f, r * 0.5f, fill)
        }
    }
}
