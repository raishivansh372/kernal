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
    private val borderPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = context.dpF(1f)
        color = 0x38FFFFFF
    }
    private val titlePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textSize = context.dpF(12f)
        typeface = android.graphics.Typeface.create("sans-serif-medium", android.graphics.Typeface.NORMAL)
        setShadowLayer(3f, 0f, 1f, 0x99000000.toInt())
    }
    private val subtitlePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(200, 255, 255, 255)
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
        rect.set(context.dpF(1f), context.dpF(1f), w - context.dpF(1f), h - context.dpF(1f))
        bgPaint.color = if (active) activeColor else 0x33FFFFFF
        val r = context.dpF(24f)
        canvas.drawRoundRect(rect, r, r, bgPaint)
        canvas.drawRoundRect(rect, r, r, borderPaint)

        val left = context.dpF(12f)
        val top = context.dpF(10f)
        iconDrawable?.let { d ->
            val size = context.dp(19)
            d.setTint(Color.WHITE)
            d.setBounds(left.toInt(), top.toInt(), left.toInt() + size, top.toInt() + size)
            d.draw(canvas)
        }

        canvas.drawText(title, left, h - context.dpF(25f), titlePaint)
        if (subtitle.isNotEmpty()) {
            canvas.drawText(subtitle, left, h - context.dpF(10f), subtitlePaint)
        }
    }
}
