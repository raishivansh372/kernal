package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.util.AttributeSet
import android.view.View

/** iOS-style battery outline with fill inside. */
class BatteryView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private var level = 100
    private var charging = false
    private val stroke = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        style = Paint.Style.STROKE
        strokeWidth = context.dpF(1.3f)
    }
    private val fill = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.FILL }
    private val body = RectF()
    private val nub = RectF()
    private val inner = RectF()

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
        val nubW = w * 0.075f
        val bodyRight = w - nubW - pad
        body.set(pad, pad, bodyRight, h - pad)
        val r = h * 0.30f
        stroke.color = Color.argb(170, 255, 255, 255)
        canvas.drawRoundRect(body, r, r, stroke)

        nub.set(bodyRight + stroke.strokeWidth * 0.35f, h * 0.32f, w - pad, h * 0.68f)
        fill.color = Color.argb(170, 255, 255, 255)
        canvas.drawRoundRect(nub, nub.height() * 0.45f, nub.height() * 0.45f, fill)

        val innerPad = stroke.strokeWidth * 1.6f
        val maxFill = body.width() - innerPad * 2f
        val fillW = maxFill * (level / 100f)
        if (fillW > 0f) {
            inner.set(body.left + innerPad, body.top + innerPad, body.left + innerPad + fillW, body.bottom - innerPad)
            fill.color = if (charging) Color.rgb(52, 199, 89) else Color.WHITE
            canvas.drawRoundRect(inner, r * 0.55f, r * 0.55f, fill)
        }
    }
}
