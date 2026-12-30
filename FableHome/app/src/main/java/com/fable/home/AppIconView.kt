package com.fable.home

import android.content.Context
import android.graphics.Color
import android.text.TextUtils
import android.util.AttributeSet
import android.view.Gravity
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
        image.layoutParams = LinearLayout.LayoutParams(context.dp(58), context.dp(58))
        image.importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_NO
        addView(image)

        label.gravity = Gravity.CENTER_HORIZONTAL
        label.setTextColor(Color.WHITE)
        label.textSize = 11.5f
        label.maxLines = 1
        label.lines = 1
        label.ellipsize = TextUtils.TruncateAt.END
        label.includeFontPadding = false
        label.setShadowLayer(4f, 0f, 1f, 0xB3000000.toInt())
        label.layoutParams = LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ).apply {
            topMargin = context.dp(5)
        }
        addView(label)
    }

    fun bind(entry: AppEntry, showLabel: Boolean = true, iconDp: Int = 58) {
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
}
