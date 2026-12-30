package com.fable.home

import android.content.ComponentName
import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.ColorFilter
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.Path
import android.graphics.PixelFormat
import android.graphics.Rect
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.drawable.Drawable
import android.graphics.drawable.GradientDrawable

data class IconSpec(
    val glyphRes: Int,
    val startColor: Int,
    val endColor: Int,
    val tint: Int = Color.WHITE
)

object IconFactory {
    fun specFor(role: String): IconSpec? {
        return when (role) {
            "phone" -> IconSpec(R.drawable.ic_phone, 0xFF34C759.toInt(), 0xFF28A745.toInt())
            "sms" -> IconSpec(R.drawable.ic_message, 0xFF34C759.toInt(), 0xFF1FA84A.toInt())
            "browser" -> IconSpec(R.drawable.ic_globe, 0xFF3AA0FF.toInt(), 0xFF0A84FF.toInt())
            "camera" -> IconSpec(R.drawable.ic_camera, 0xFF9A9AA0.toInt(), 0xFF55555A.toInt())
            "settings" -> IconSpec(R.drawable.ic_gear, 0xFFB0B0B6.toInt(), 0xFF6A6A70.toInt())
            "gallery" -> IconSpec(R.drawable.ic_photo, 0xFFFFC300.toInt(), 0xFFFF375F.toInt())
            "clock" -> IconSpec(R.drawable.ic_clock, 0xFF2C2C2E.toInt(), 0xFF000000.toInt())
            "calculator" -> IconSpec(R.drawable.ic_calc, 0xFFFFB340.toInt(), 0xFFFF8C00.toInt())
            "calendar" -> IconSpec(R.drawable.ic_calendar, 0xFFFFFFFF.toInt(), 0xFFF0F0F5.toInt(), 0xFFFF3B30.toInt())
            "notes" -> IconSpec(R.drawable.ic_note, 0xFFFFDA44.toInt(), 0xFFFFC300.toInt())
            "files" -> IconSpec(R.drawable.ic_folder, 0xFF3AA0FF.toInt(), 0xFF0066CC.toInt())
            "music" -> IconSpec(R.drawable.ic_music, 0xFFFF4D6D.toInt(), 0xFFFF2D55.toInt())
            "weather" -> IconSpec(R.drawable.ic_cloud, 0xFF5AC8FA.toInt(), 0xFF007AFF.toInt())
            "contacts" -> IconSpec(R.drawable.ic_person, 0xFF4CD964.toInt(), 0xFF28A745.toInt())
            "store" -> IconSpec(R.drawable.ic_store, 0xFF3AA0FF.toInt(), 0xFF0066CC.toInt())
            "email" -> IconSpec(R.drawable.ic_mail, 0xFF5AC8FA.toInt(), 0xFF0A84FF.toInt())
            else -> null
        }
    }

    fun drawable(context: Context, entry: AppEntry, sizePx: Int): Drawable {
        return AppIconDrawable(context, entry, sizePx)
    }

    /** Small circular app icon for dialogs / previews. */
    fun smallIcon(context: Context, entry: AppEntry, sizeDp: Int = 48): Drawable {
        return AppIconDrawable(context, entry, context.dp(sizeDp))
    }
}

class AppIconDrawable(
    private val context: Context,
    private val entry: AppEntry,
    private val sizePx: Int
) : Drawable() {

    private val bgPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val glyphPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val letterPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textAlign = Paint.Align.CENTER
        isFakeBoldText = true
        textSize = sizePx * 0.42f
    }
    private val boundsF = RectF()
    private val clipPath = Path()
    private val spec: IconSpec? = IconFactory.specFor(entry.role)
    private var genericIcon: Drawable? = null
    private var genericLoaded = false

    private fun loadGeneric(): Drawable? {
        if (genericLoaded) return genericIcon
        genericLoaded = true
        genericIcon = runCatching {
            context.packageManager.getActivityIcon(ComponentName(entry.packageName, entry.activityName))
        }.getOrNull()
        return genericIcon
    }

    override fun draw(canvas: Canvas) {
        val b = bounds
        val s = if (b.width() > 0) b.width().toFloat() else sizePx.toFloat()
        val left = b.left.toFloat()
        val top = b.top.toFloat()
        val rr = s * 0.235f
        boundsF.set(left, top, left + s, top + s)

        val sp = spec
        if (sp != null) {
            bgPaint.shader = LinearGradient(
                left, top, left + s, top + s,
                sp.startColor, sp.endColor, Shader.TileMode.CLAMP
            )
            canvas.drawRoundRect(boundsF, rr, rr, bgPaint)
            bgPaint.shader = null
            val glyph = runCatching { context.getDrawable(sp.glyphRes)?.mutate() }.getOrNull()
            if (glyph != null) {
                glyph.setTint(sp.tint)
                val gs = (s * 0.56f).toInt()
                val gx = left + (s - gs) / 2f
                val gy = top + (s - gs) / 2f
                glyph.setBounds(gx.toInt(), gy.toInt(), (gx + gs).toInt(), (gy + gs).toInt())
                glyph.draw(canvas)
            }
        } else {
            bgPaint.color = Color.WHITE
            canvas.drawRoundRect(boundsF, rr, rr, bgPaint)
            val icon = loadGeneric()
            if (icon != null) {
                val inset = s * 0.11f
                boundsF.set(left + inset, top + inset, left + s - inset, top + s - inset)
                clipPath.reset()
                clipPath.addRoundRect(boundsF, rr * 0.85f, rr * 0.85f, Path.Direction.CW)
                canvas.save()
                canvas.clipPath(clipPath)
                icon.setBounds(boundsF.left.toInt(), boundsF.top.toInt(), boundsF.right.toInt(), boundsF.bottom.toInt())
                icon.draw(canvas)
                canvas.restore()
            } else {
                val letter = entry.label.trim().take(1).uppercase().ifEmpty { "?" }
                bgPaint.color = Color.rgb(52, 199, 89)
                canvas.drawRoundRect(boundsF, rr, rr, bgPaint)
                val fm = letterPaint.fontMetrics
                val baseline = top + s / 2f - (fm.ascent + fm.descent) / 2f
                canvas.drawText(letter, left + s / 2f, baseline, letterPaint)
            }
        }
    }

    override fun setAlpha(alpha: Int) {
        bgPaint.alpha = alpha
        glyphPaint.alpha = alpha
        letterPaint.alpha = alpha
        invalidateSelf()
    }

    override fun setColorFilter(colorFilter: ColorFilter?) {
        bgPaint.colorFilter = colorFilter
        glyphPaint.colorFilter = colorFilter
        letterPaint.colorFilter = colorFilter
        invalidateSelf()
    }

    @Deprecated("Deprecated in Java")
    override fun getOpacity(): Int = PixelFormat.TRANSLUCENT

    override fun getIntrinsicWidth(): Int = sizePx
    override fun getIntrinsicHeight(): Int = sizePx
}
