package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.drawable.Drawable
import android.util.AttributeSet
import android.view.View

class SmallTileView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private var iconDrawable: Drawable? = null
    private var title = ""
    private var subtitle = ""
    private var active = false
    private var activeColor = 0xFF0A84FF.toInt()

    private val bgPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val titlePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textSize = context.dpF(12f)
        isFakeBoldText = true
    }
    private val subtitlePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(190, 255, 255, 255)
        textSize = context.dpF(10f)
    }
    private val rect = RectF()

    fun setData(iconRes: Int, title: String, subtitle: String, active: Boolean, activeColor: Int = 0xFF0A84FF.toInt()) {
        iconDrawable = runCatching { context.getDrawable(iconRes)?.mutate() }.getOrNull()
        this.title = title
        this.subtitle = subtitle
        this.active = active
        this.activeColor = activeColor
        contentDescription = "$title $subtitle"
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        if (w <= 0f || h <= 0f) return
        rect.set(0f, 0f, w, h)
        bgPaint.color = if (active) activeColor else 0x33FFFFFF
        val r = context.dpF(18f)
        canvas.drawRoundRect(rect, r, r, bgPaint)

        val pad = context.dpF(11f)
        iconDrawable?.let { d ->
            val size = context.dp(20)
            d.setTint(Color.WHITE)
            d.setBounds(pad.toInt(), pad.toInt(), pad.toInt() + size, pad.toInt() + size)
            d.draw(canvas)
        }

        canvas.drawText(title, pad, h - context.dpF(24f), titlePaint)
        if (subtitle.isNotEmpty()) {
            canvas.drawText(subtitle, pad, h - context.dpF(9f), subtitlePaint)
        }
    }
}
