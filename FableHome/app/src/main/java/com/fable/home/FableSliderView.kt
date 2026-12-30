package com.fable.home

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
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
    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.WHITE }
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
        val pad = context.dpF(4f)
        rect.set(pad, pad, w - pad, h - pad)
        val radius = rect.width() / 2f
        bgPaint.color = 0x33FFFFFF
        canvas.drawRoundRect(rect, radius, radius, bgPaint)

        val fillHeight = rect.height() * value
        if (fillHeight > 0f) {
            fillRect.set(rect.left, rect.bottom - fillHeight, rect.right, rect.bottom)
            canvas.drawRoundRect(fillRect, min(radius, fillHeight / 2f), min(radius, fillHeight / 2f), fillPaint)
        }

        iconDrawable?.let { d ->
            val size = min(rect.width() * 0.55f, context.dpF(22f)).toInt()
            val cx = rect.centerX()
            val cy = rect.bottom - context.dpF(12f) - size / 2f
            d.setTint(if (value > 0.18f) 0x99000000.toInt() else 0xE6FFFFFF.toInt())
            d.setBounds((cx - size / 2f).toInt(), (cy - size / 2f).toInt(), (cx + size / 2f).toInt(), (cy + size / 2f).toInt())
            d.draw(canvas)
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_MOVE -> {
                val pad = context.dpF(4f)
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
                return true
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> return true
        }
        return super.onTouchEvent(event)
    }
}
