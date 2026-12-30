package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.drawable.Drawable
import android.util.AttributeSet
import android.view.View
import kotlin.math.min

class CircleTileView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private var iconDrawable: Drawable? = null
    private var label = ""
    private var active = false
    private var activeColor = 0xFF0A84FF.toInt()
    private var activeTint = Color.WHITE

    private val circlePaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val labelPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textAlign = Paint.Align.CENTER
        textSize = context.dpF(9f)
        isFakeBoldText = true
    }

    fun setTile(
        iconRes: Int,
        label: String,
        active: Boolean,
        activeColor: Int = 0xFF0A84FF.toInt(),
        activeTint: Int = Color.WHITE
    ) {
        this.iconDrawable = runCatching { context.getDrawable(iconRes)?.mutate() }.getOrNull()
        this.label = label
        this.active = active
        this.activeColor = activeColor
        this.activeTint = activeTint
        contentDescription = label + if (active) " on" else " off"
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        if (w <= 0f || h <= 0f) return
        val labelSpace = if (label.isNotEmpty()) context.dpF(13f) else 0f
        val diameter = min(w, h - labelSpace)
        val cx = w / 2f
        val cy = diameter / 2f + context.dpF(1f)
        val radius = diameter / 2f - context.dpF(2f)

        circlePaint.color = if (active) activeColor else 0x33FFFFFF
        canvas.drawCircle(cx, cy, radius, circlePaint)

        iconDrawable?.let { d ->
            d.setTint(if (active) activeTint else Color.WHITE)
            val size = (radius * 1.05f).toInt()
            d.setBounds((cx - size / 2f).toInt(), (cy - size / 2f).toInt(), (cx + size / 2f).toInt(), (cy + size / 2f).toInt())
            d.draw(canvas)
        }

        if (label.isNotEmpty()) {
            val baseline = h - context.dpF(1f)
            canvas.drawText(label, cx, baseline, labelPaint)
        }
    }
}
