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
import android.graphics.RadialGradient
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.Typeface
import android.graphics.drawable.Drawable
import java.text.SimpleDateFormat
import java.util.Calendar
import java.util.Date
import java.util.Locale
import kotlin.math.min

object IconFactory {
    fun drawable(context: Context, entry: AppEntry, sizePx: Int): Drawable {
        return IosIconDrawable(context, entry, sizePx)
    }
}

/**
 * Hand-drawn iOS-style squircle icon. Every icon is rendered at 100x100 design units
 * and scaled to the requested size, so icons stay crisp on every density.
 */
class IosIconDrawable(
    private val context: Context,
    private val entry: AppEntry,
    private val sizePx: Int
) : Drawable() {

    private val fill = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.FILL }
    private val stroke = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeCap = Paint.Cap.ROUND
        strokeJoin = Paint.Join.ROUND
    }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        textAlign = Paint.Align.CENTER
        typeface = Typeface.create("sans-serif", Typeface.NORMAL)
    }
    private val boldPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        textAlign = Paint.Align.CENTER
        typeface = Typeface.create("sans-serif-medium", Typeface.BOLD)
    }
    private val path = Path()
    private val rect = RectF()
    private val rect2 = RectF()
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
        canvas.save()
        canvas.translate(left, top)
        canvas.scale(s / 100f, s / 100f)
        path.reset()
        path.addRoundRect(RectF(0f, 0f, 100f, 100f), 23f, 23f, Path.Direction.CW)
        canvas.clipPath(path)
        drawRole(canvas)
        canvas.restore()

        // soft specular rim like iOS icons
        canvas.save()
        canvas.translate(left, top)
        canvas.scale(s / 100f, s / 100f)
        path.reset()
        path.addRoundRect(RectF(1f, 1f, 99f, 99f), 22.3f, 22.3f, Path.Direction.CW)
        stroke.color = 0x26FFFFFF
        stroke.strokeWidth = 1.1f
        canvas.drawPath(path, stroke)
        canvas.restore()
    }

    // ---------------- helpers ----------------

    private fun bg(canvas: Canvas, c1: Int, c2: Int) {
        fill.shader = LinearGradient(
            0f, 0f, 100f, 100f,
            intArrayOf(c1, c2), floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        fill.shader = RadialGradient(
            28f, 16f, 76f, 0x3DFFFFFF, 0x00FFFFFF, Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        fill.shader = null
    }

    private fun bg3(canvas: Canvas, c1: Int, c2: Int, c3: Int) {
        fill.shader = LinearGradient(
            0f, 0f, 0f, 100f,
            intArrayOf(c1, c2, c3), floatArrayOf(0f, 0.55f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        fill.shader = null
    }

    private fun circle(canvas: Canvas, cx: Float, cy: Float, r: Float, color: Int) {
        fill.shader = null
        fill.color = color
        canvas.drawCircle(cx, cy, r, fill)
    }

    private fun vector(canvas: Canvas, res: Int, tint: Int, l: Float, t: Float, r: Float, b: Float) {
        val d = runCatching { context.getDrawable(res)?.mutate() }.getOrNull() ?: return
        d.setTint(tint)
        d.setBounds(l.toInt(), t.toInt(), r.toInt(), b.toInt())
        d.draw(canvas)
    }

    private fun centeredText(
        canvas: Canvas,
        text: String,
        cx: Float,
        cy: Float,
        size: Float,
        color: Int,
        bold: Boolean = false
    ) {
        val p = if (bold) boldPaint else textPaint
        p.color = color
        p.textSize = size
        val fm = p.fontMetrics
        canvas.drawText(text, cx, cy - (fm.ascent + fm.descent) / 2f, p)
    }

    // ---------------- role icons ----------------

    private fun drawRole(canvas: Canvas) {
        when (entry.role) {
            "phone" -> drawPhone(canvas)
            "sms" -> drawMessages(canvas)
            "browser" -> drawSafari(canvas)
            "camera" -> drawCamera(canvas)
            "gallery" -> drawPhotos(canvas)
            "settings" -> drawSettings(canvas)
            "clock" -> drawClock(canvas)
            "calculator" -> drawCalculator(canvas)
            "calendar" -> drawCalendar(canvas)
            "notes" -> drawNotes(canvas)
            "files" -> drawFiles(canvas)
            "music" -> drawMusic(canvas)
            "weather" -> drawWeather(canvas)
            "contacts" -> drawContacts(canvas)
            "store" -> drawStore(canvas)
            "email" -> drawMail(canvas)
            else -> drawGeneric(canvas)
        }
    }

    private fun drawPhone(canvas: Canvas) {
        bg(canvas, 0xFF65E56B.toInt(), 0xFF1FC93E.toInt())
        vector(canvas, R.drawable.ic_phone, Color.WHITE, 24f, 23f, 76f, 77f)
    }

    private fun drawMessages(canvas: Canvas) {
        bg(canvas, 0xFF5BE86E.toInt(), 0xFF1FC93E.toInt())
        fill.shader = null
        fill.color = Color.WHITE
        path.reset()
        path.addRoundRect(RectF(17f, 22f, 83f, 70f), 27f, 27f, Path.Direction.CW)
        // speech tail
        path.moveTo(31f, 63f)
        path.quadTo(28f, 74f, 23f, 82f)
        path.quadTo(38f, 78f, 47f, 68f)
        path.close()
        canvas.drawPath(path, fill)
    }

    private fun drawSafari(canvas: Canvas) {
        bg(canvas, 0xFF3AC7FF.toInt(), 0xFF0066F5.toInt())
        circle(canvas, 50f, 50f, 38f, 0xFFF6FBFF.toInt())
        circle(canvas, 50f, 50f, 33.5f, 0xFFEAF4FF.toInt())
        // compass ticks
        stroke.color = 0xFF9BB6E8.toInt()
        stroke.strokeWidth = 1.1f
        for (i in 0 until 60) {
            if (i % 5 != 0) continue
            canvas.save()
            canvas.rotate(i * 6f, 50f, 50f)
            canvas.drawLine(50f, 14f, 50f, 19f, stroke)
            canvas.restore()
        }
        stroke.strokeWidth = 0.8f
        for (i in 0 until 60) {
            if (i % 5 == 0) continue
            canvas.save()
            canvas.rotate(i * 6f, 50f, 50f)
            canvas.drawLine(50f, 15f, 50f, 18f, stroke)
            canvas.restore()
        }
        // compass needle
        canvas.save()
        canvas.rotate(45f, 50f, 50f)
        fill.shader = null
        fill.color = 0xFFD3D9E3.toInt()
        path.reset()
        path.moveTo(50f, 82f)
        path.lineTo(58f, 50f)
        path.lineTo(42f, 50f)
        path.close()
        canvas.drawPath(path, fill)
        fill.color = 0xFFFF3B30.toInt()
        path.reset()
        path.moveTo(50f, 18f)
        path.lineTo(58f, 50f)
        path.lineTo(42f, 50f)
        path.close()
        canvas.drawPath(path, fill)
        canvas.restore()
        circle(canvas, 50f, 50f, 2.6f, 0xFFFFFFFF.toInt())
    }

    private fun drawCamera(canvas: Canvas) {
        bg(canvas, 0xFF9A9AA0.toInt(), 0xFF4A4A4E.toInt())
        circle(canvas, 50f, 53f, 26f, 0xFF1C1C1E.toInt())
        stroke.color = 0xFFC7C7CC.toInt()
        stroke.strokeWidth = 2.6f
        canvas.drawCircle(50f, 53f, 24f, stroke)
        fill.shader = RadialGradient(
            44f, 45f, 22f,
            intArrayOf(0xFF5A5A5E.toInt(), 0xFF18181A.toInt(), 0xFF050505.toInt()),
            floatArrayOf(0f, 0.55f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawCircle(50f, 53f, 16.5f, fill)
        fill.shader = null
        circle(canvas, 43f, 45f, 3.6f, 0x66FFFFFF)
        circle(canvas, 73f, 26f, 4.2f, 0xFFFFD60A.toInt())
    }

    private fun drawPhotos(canvas: Canvas) {
        bg(canvas, 0xFFFFFFFF.toInt(), 0xFFF0F0F5.toInt())
        val colors = intArrayOf(
            0xFFFFCC00.toInt(), 0xFFFF9500.toInt(), 0xFFFF3B30.toInt(), 0xFFFF2D55.toInt(),
            0xFFAF52DE.toInt(), 0xFF5856D6.toInt(), 0xFF0A84FF.toInt(), 0xFF34C759.toInt()
        )
        for (i in 0 until 8) {
            canvas.save()
            canvas.rotate(i * 45f, 50f, 50f)
            fill.shader = null
            fill.color = colors[i]
            fill.alpha = 225
            rect.set(40.5f, 13f, 59.5f, 51f)
            canvas.drawOval(rect, fill)
            fill.alpha = 255
            canvas.restore()
        }
        circle(canvas, 50f, 50f, 8.5f, 0x66FFFFFF)
    }

    private fun drawSettings(canvas: Canvas) {
        bg(canvas, 0xFFD1D1D6.toInt(), 0xFF6E6E73.toInt())
        drawGear(canvas, 45f, 56f, 30f, 8, 0xFFF2F2F7.toInt(), 0xFF6E6E73.toInt(), 8.5f)
        drawGear(canvas, 72f, 30f, 16f, 6, 0xFFE5E5EA.toInt(), 0xFF8E8E93.toInt(), 4.5f)
    }

    private fun drawGear(
        canvas: Canvas,
        cx: Float,
        cy: Float,
        outerR: Float,
        teeth: Int,
        color: Int,
        holeColor: Int,
        holeR: Float
    ) {
        fill.shader = null
        fill.color = color
        for (i in 0 until teeth) {
            canvas.save()
            canvas.rotate(i * (360f / teeth), cx, cy)
            rect.set(cx - outerR * 0.19f, cy - outerR * 1.06f, cx + outerR * 0.19f, cy - outerR * 0.55f)
            canvas.drawRoundRect(rect, outerR * 0.08f, outerR * 0.08f, fill)
            canvas.restore()
        }
        canvas.drawCircle(cx, cy, outerR * 0.82f, fill)
        fill.color = holeColor
        canvas.drawCircle(cx, cy, holeR + outerR * 0.10f, fill)
        fill.color = color
        canvas.drawCircle(cx, cy, holeR * 0.52f, fill)
    }

    private fun drawClock(canvas: Canvas) {
        bg(canvas, 0xFF2C2C2E.toInt(), 0xFF000000.toInt())
        circle(canvas, 50f, 50f, 39f, Color.WHITE)
        stroke.color = 0xFF1C1C1E.toInt()
        stroke.strokeWidth = 1.7f
        for (i in 0 until 12) {
            canvas.save()
            canvas.rotate(i * 30f, 50f, 50f)
            val long = i % 3 == 0
            canvas.drawLine(50f, 15f, 50f, if (long) 21f else 18.5f, stroke)
            canvas.restore()
        }
        val cal = Calendar.getInstance()
        val minute = cal.get(Calendar.MINUTE)
        val second = cal.get(Calendar.SECOND)
        val hour = (cal.get(Calendar.HOUR) % 12) + minute / 60f
        // hour hand
        stroke.color = 0xFF000000.toInt()
        stroke.strokeWidth = 4.6f
        canvas.save()
        canvas.rotate(hour * 30f, 50f, 50f)
        canvas.drawLine(50f, 50f, 50f, 27f, stroke)
        canvas.restore()
        // minute hand
        stroke.strokeWidth = 3.0f
        canvas.save()
        canvas.rotate(minute * 6f, 50f, 50f)
        canvas.drawLine(50f, 50f, 50f, 19f, stroke)
        canvas.restore()
        // second hand
        stroke.color = 0xFFFF9500.toInt()
        stroke.strokeWidth = 1.5f
        canvas.save()
        canvas.rotate(second * 6f, 50f, 50f)
        canvas.drawLine(50f, 59f, 50f, 16f, stroke)
        canvas.restore()
        circle(canvas, 50f, 50f, 2.8f, 0xFFFF9500.toInt())
    }

    private fun drawCalculator(canvas: Canvas) {
        bg(canvas, 0xFF2C2C2E.toInt(), 0xFF0C0C0E.toInt())
        fill.color = 0xFF3A3A3C.toInt()
        rect.set(14f, 12f, 86f, 26f)
        canvas.drawRoundRect(rect, 3.5f, 3.5f, fill)
        centeredText(canvas, "0", 78f, 19f, 10f, Color.WHITE, true)
        val keys = arrayOf(
            arrayOf("AC", "±", "%", "÷"),
            arrayOf("7", "8", "9", "×"),
            arrayOf("4", "5", "6", "−"),
            arrayOf("1", "2", "3", "+")
        )
        val bw = 14.2f
        val bh = 11.6f
        val gap = 4.2f
        val startX = (100f - (bw * 4 + gap * 3)) / 2f
        val startY = 31f
        for (r in 0 until 4) {
            for (c in 0 until 4) {
                val l = startX + c * (bw + gap)
                val t = startY + r * (bh + gap)
                rect.set(l, t, l + bw, t + bh)
                fill.shader = null
                fill.color = if (c == 3) 0xFFFF9F0A.toInt() else if (r == 0) 0xFF8E8E93.toInt() else 0xFF5A5A5E.toInt()
                canvas.drawRoundRect(rect, 4f, 4f, fill)
                centeredText(canvas, keys[r][c], l + bw / 2f, t + bh / 2f, 6.2f, Color.WHITE, false)
            }
        }
    }

    private fun drawCalendar(canvas: Canvas) {
        bg(canvas, 0xFFFFFFFF.toInt(), 0xFFF4F4F7.toInt())
        val cal = Calendar.getInstance()
        val dayName = SimpleDateFormat("EEE", Locale.US).format(Date()).uppercase(Locale.US)
        centeredText(canvas, dayName, 50f, 27f, 17f, 0xFFFF3B30.toInt(), true)
        centeredText(canvas, cal.get(Calendar.DAY_OF_MONTH).toString(), 50f, 63f, 46f, 0xFF1C1C1E.toInt(), false)
    }

    private fun drawNotes(canvas: Canvas) {
        bg(canvas, 0xFFFFFFFF.toInt(), 0xFFF5F2E8.toInt())
        fill.shader = LinearGradient(
            0f, 0f, 0f, 27f,
            intArrayOf(0xFFFFD60A.toInt(), 0xFFFFC300.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 27f, fill)
        fill.shader = null
        stroke.color = 0xFFD1D1D6.toInt()
        stroke.strokeWidth = 2f
        for (y in intArrayOf(42, 55, 68, 81)) {
            canvas.drawLine(16f, y.toFloat(), 84f, y.toFloat(), stroke)
        }
    }

    private fun drawFiles(canvas: Canvas) {
        bg(canvas, 0xFFFFFFFF.toInt(), 0xFFECF2FA.toInt())
        fill.shader = null
        fill.color = 0xFF55B0FF.toInt()
        rect.set(17f, 25f, 46f, 42f)
        canvas.drawRoundRect(rect, 5f, 5f, fill)
        fill.shader = LinearGradient(
            0f, 30f, 0f, 78f,
            intArrayOf(0xFF48AAFF.toInt(), 0xFF0A6CFF.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        rect.set(17f, 33f, 83f, 77f)
        canvas.drawRoundRect(rect, 8f, 8f, fill)
        fill.shader = null
    }

    private fun drawMusic(canvas: Canvas) {
        bg(canvas, 0xFFFF6A88.toInt(), 0xFFFA2D48.toInt())
        fill.shader = null
        fill.color = Color.WHITE
        // beam
        path.reset()
        path.moveTo(41f, 27f)
        path.lineTo(74f, 21f)
        path.lineTo(74f, 31f)
        path.lineTo(41f, 37f)
        path.close()
        canvas.drawPath(path, fill)
        // stems
        stroke.color = Color.WHITE
        stroke.strokeWidth = 5.2f
        canvas.drawLine(43f, 32f, 43f, 70f, stroke)
        canvas.drawLine(71.5f, 27f, 71.5f, 64f, stroke)
        // note heads
        canvas.save()
        canvas.rotate(-20f, 35f, 72f)
        canvas.drawOval(RectF(25f, 66f, 45f, 78f), fill)
        canvas.restore()
        canvas.save()
        canvas.rotate(-20f, 63.5f, 66f)
        canvas.drawOval(RectF(53.5f, 60f, 73.5f, 72f), fill)
        canvas.restore()
    }

    private fun drawWeather(canvas: Canvas) {
        bg3(canvas, 0xFF63D2FF.toInt(), 0xFF2AA3F5.toInt(), 0xFF0A6CFF.toInt())
        fill.shader = RadialGradient(
            65f, 35f, 28f, 0x66FFE066, 0x00FFE066, Shader.TileMode.CLAMP
        )
        canvas.drawCircle(65f, 35f, 28f, fill)
        fill.shader = null
        circle(canvas, 65f, 35f, 14.5f, 0xFFFFD60A.toInt())
        fill.color = 0xFFF7F7FA.toInt()
        canvas.drawCircle(35f, 61f, 14f, fill)
        canvas.drawCircle(51f, 52f, 19f, fill)
        canvas.drawCircle(66f, 61f, 14f, fill)
        rect.set(29f, 56f, 73f, 76f)
        canvas.drawRoundRect(rect, 10f, 10f, fill)
    }

    private fun drawContacts(canvas: Canvas) {
        bg(canvas, 0xFFE9E9EE.toInt(), 0xFFA9A9B0.toInt())
        // index tabs
        val tabs = intArrayOf(
            0xFF0A84FF.toInt(), 0xFF34C759.toInt(), 0xFFFF9F0A.toInt(),
            0xFFFF3B30.toInt(), 0xFFAF52DE.toInt()
        )
        for (i in tabs.indices) {
            fill.color = tabs[i]
            rect.set(80f, 20f + i * 12f, 96f, 27f + i * 12f)
            canvas.drawRoundRect(rect, 3f, 3f, fill)
        }
        circle(canvas, 48f, 40f, 14f, 0xFF6E6E73.toInt())
        rect.set(26f, 58f, 70f, 96f)
        canvas.drawRoundRect(rect, 20f, 20f, fill.also { it.color = 0xFF6E6E73.toInt() })
    }

    private fun drawStore(canvas: Canvas) {
        bg(canvas, 0xFF2BB5FF.toInt(), 0xFF0066FF.toInt())
        stroke.color = Color.WHITE
        stroke.strokeWidth = 6.5f
        canvas.drawLine(31f, 74f, 50f, 29f, stroke)
        canvas.drawLine(50f, 29f, 69f, 74f, stroke)
        canvas.drawLine(35f, 59f, 65f, 59f, stroke)
    }

    private fun drawMail(canvas: Canvas) {
        bg(canvas, 0xFF63D2FF.toInt(), 0xFF0A7CFF.toInt())
        fill.shader = null
        fill.color = Color.WHITE
        rect.set(15f, 29f, 85f, 71f)
        canvas.drawRoundRect(rect, 6f, 6f, fill)
        stroke.color = 0xFFB9DDFB.toInt()
        stroke.strokeWidth = 2.4f
        path.reset()
        path.moveTo(18f, 33f)
        path.lineTo(50f, 55f)
        path.lineTo(82f, 33f)
        canvas.drawPath(path, stroke)
    }

    private fun drawGeneric(canvas: Canvas) {
        fill.shader = null
        fill.color = Color.WHITE
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        val icon = loadGeneric()
        if (icon != null) {
            rect.set(11f, 11f, 89f, 89f)
            path.reset()
            path.addRoundRect(rect, 18f, 18f, Path.Direction.CW)
            canvas.save()
            canvas.clipPath(path)
            icon.setBounds(11, 11, 89, 89)
            icon.draw(canvas)
            canvas.restore()
        } else {
            bg(canvas, 0xFF4CD964.toInt(), 0xFF28A745.toInt())
            val letter = entry.label.trim().take(1).uppercase(Locale.US).ifEmpty { "?" }
            centeredText(canvas, letter, 50f, 50f, 48f, Color.WHITE, true)
        }
    }

    override fun setAlpha(alpha: Int) {
        fill.alpha = alpha
        stroke.alpha = alpha
        textPaint.alpha = alpha
        boldPaint.alpha = alpha
        invalidateSelf()
    }

    override fun setColorFilter(colorFilter: ColorFilter?) {
        fill.colorFilter = colorFilter
        stroke.colorFilter = colorFilter
        textPaint.colorFilter = colorFilter
        boldPaint.colorFilter = colorFilter
        invalidateSelf()
    }

    @Deprecated("Deprecated in Java")
    override fun getOpacity(): Int = PixelFormat.TRANSLUCENT

    override fun getIntrinsicWidth(): Int = sizePx
    override fun getIntrinsicHeight(): Int = sizePx
}
