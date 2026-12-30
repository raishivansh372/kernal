package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.drawable.Drawable
import android.util.AttributeSet
import android.view.MotionEvent
import android.view.View
import kotlin.math.min

class FableSliderView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    var value: Float = 0.5f
        private set
    var onChanged: ((Float) -> Unit)? = null

    private var iconDrawable: Drawable? = null
    private val bgPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val borderPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = context.dpF(1f)
        color = 0x40FFFFFF
    }
    private val rect = RectF()
    private val fillRect = RectF()

    fun setIcon(iconRes: Int) {
        iconDrawable = runCatching { context.getDrawable(iconRes)?.mutate() }.getOrNull()
        invalidate()
    }

    fun setValue(v: Float) {
        value = v.coerceIn(0f, 1f)
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        if (w <= 0f || h <= 0f) return
        val pad = context.dpF(2f)
        rect.set(pad, pad, w - pad, h - pad)
        val radius = rect.width() / 2f

        bgPaint.shader = LinearGradient(
            rect.left, rect.top, rect.left, rect.bottom,
            0x42FFFFFF, 0x1FFFFFFF, Shader.TileMode.CLAMP
        )
        canvas.drawRoundRect(rect, radius, radius, bgPaint)
        bgPaint.shader = null
        canvas.drawRoundRect(rect, radius, radius, borderPaint)

        val fillHeight = rect.height() * value
        if (fillHeight > 0f) {
            fillRect.set(rect.left, rect.bottom - fillHeight, rect.right, rect.bottom)
            fillPaint.shader = LinearGradient(
                fillRect.left, fillRect.top, fillRect.left, fillRect.bottom,
                0xFFFFFFFF.toInt(), 0xFFE8ECF5.toInt(), Shader.TileMode.CLAMP
            )
            val fr = min(radius, fillHeight / 2f)
            canvas.drawRoundRect(fillRect, fr, fr, fillPaint)
            fillPaint.shader = null
        }

        iconDrawable?.let { d ->
            val size = context.dp(20)
            val cx = rect.centerX()
            val cy = rect.bottom - context.dpF(13f) - size / 2f
            d.setTint(if (value > 0.24f) 0xCC1C1C1E.toInt() else 0xF2FFFFFF.toInt())
            d.setBounds(
                (cx - size / 2f).toInt(), (cy - size / 2f).toInt(),
                (cx + size / 2f).toInt(), (cy + size / 2f).toInt()
            )
            d.draw(canvas)
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_MOVE -> {
                val pad = context.dpF(2f)
                val top = pad
                val bottom = height - pad
                if (bottom > top) {
                    val v = (1f - (event.y - top) / (bottom - top)).coerceIn(0f, 1f)
                    if (v != value) {
                        value = v
                        invalidate()
                        onChanged?.invoke(v)
                    }
                }
                parent?.requestDisallowInterceptTouchEvent(true)
                return true
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> return true
        }
        return super.onTouchEvent(event)
    }
}
