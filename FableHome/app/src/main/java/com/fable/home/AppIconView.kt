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

    private val image = ImageView(context)
    private val label = TextView(context)
    private var iconSizePx = context.dp(58)

    init {
        orientation = VERTICAL
        gravity = Gravity.CENTER_HORIZONTAL
        isClickable = true
        isFocusable = true

        image.scaleType = ImageView.ScaleType.FIT_CENTER
        image.layoutParams = LinearLayout.LayoutParams(iconSizePx, iconSizePx)
        image.importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_NO
        addView(image)

        label.gravity = Gravity.CENTER_HORIZONTAL
        label.setTextColor(Color.WHITE)
        label.textSize = 11f
        label.maxLines = 1
        label.ellipsize = TextUtils.TruncateAt.END
        label.setShadowLayer(4f, 0f, 1f, 0x99000000.toInt())
        label.layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT).apply {
            topMargin = context.dp(4)
        }
        addView(label)
    }

    fun bind(entry: AppEntry, showLabel: Boolean = true, iconDp: Int = 58) {
        iconSizePx = context.dp(iconDp)
        image.layoutParams = LinearLayout.LayoutParams(iconSizePx, iconSizePx)
        image.setImageDrawable(IconFactory.drawable(context, entry, iconSizePx))
        label.visibility = if (showLabel) VISIBLE else GONE
        label.text = entry.label
        contentDescription = entry.label
    }
}
