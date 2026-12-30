package com.fable.home

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.text.TextUtils
import android.util.AttributeSet
import android.view.Gravity
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.animation.OvershootInterpolator
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.TextView

class AppIconView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : LinearLayout(context, attrs) {

    val image = ImageView(context)
    val label = TextView(context)

    init {
        orientation = VERTICAL
        gravity = Gravity.CENTER_HORIZONTAL
        isClickable = true
        isFocusable = true
        setPadding(0, 0, 0, 0)

        image.scaleType = ImageView.ScaleType.FIT_CENTER
        image.layoutParams = LinearLayout.LayoutParams(context.dp(60), context.dp(60))
        image.importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_NO
        addView(image)

        label.gravity = Gravity.CENTER_HORIZONTAL
        label.setTextColor(Color.WHITE)
        label.textSize = 11.5f
        label.typeface = Typeface.create("sans-serif-medium", Typeface.NORMAL)
        label.maxLines = 1
        label.ellipsize = TextUtils.TruncateAt.END
        label.includeFontPadding = false
        label.setShadowLayer(4f, 0f, 1f, 0xCC000000.toInt())
        label.layoutParams = LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ).apply {
            topMargin = context.dp(4)
        }
        addView(label)
    }

    fun bind(entry: AppEntry, showLabel: Boolean = true, iconDp: Int = 60) {
        animate().cancel()
        scaleX = 1f
        scaleY = 1f
        alpha = 1f
        val iconSizePx = context.dp(iconDp)
        image.layoutParams = LinearLayout.LayoutParams(iconSizePx, iconSizePx)
        image.setImageDrawable(IconFactory.drawable(context, entry, iconSizePx))
        label.visibility = if (showLabel) VISIBLE else GONE
        label.text = entry.label
        contentDescription = entry.label
        requestLayout()
    }

    /** Redraw for live icons (Clock, Calendar). */
    fun refreshLive() {
        image.invalidate()
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                animate().cancel()
                animate()
                    .scaleX(0.88f)
                    .scaleY(0.88f)
                    .alpha(0.82f)
                    .setDuration(90)
                    .start()
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                animate().cancel()
                animate()
                    .scaleX(1f)
                    .scaleY(1f)
                    .alpha(1f)
                    .setDuration(240)
                    .setInterpolator(OvershootInterpolator(2.2f))
                    .start()
            }
        }
        return super.onTouchEvent(event)
    }

    override fun performLongClick(): Boolean {
        performHapticFeedback(HapticFeedbackConstants.LONG_PRESS)
        return super.performLongClick()
    }
}
