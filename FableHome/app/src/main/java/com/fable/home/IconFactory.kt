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
import kotlin.math.roundToInt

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
    private val lightPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        textAlign = Paint.Align.CENTER
        typeface = Typeface.create("sans-serif-light", Typeface.NORMAL)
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
        path.addRoundRect(RectF(0.7f, 0.7f, 99.3f, 99.3f), 22.6f, 22.6f, Path.Direction.CW)
        stroke.shader = null
        stroke.color = 0x22FFFFFF
        stroke.strokeWidth = 1.1f
        canvas.drawPath(path, stroke)
        canvas.restore()
    }

    // ---------------- helpers ----------------

    private fun bg(canvas: Canvas, c1: Int, c2: Int) {
        fill.shader = LinearGradient(
            0f, 0f, 0f, 100f,
            intArrayOf(c1, c2), floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        fill.shader = RadialGradient(
            28f, 14f, 78f, 0x30FFFFFF, 0x00FFFFFF, Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        fill.shader = RadialGradient(
            75f, 95f, 55f, 0x24000000, 0x00000000, Shader.TileMode.CLAMP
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
        fill.shader = RadialGradient(
            28f, 14f, 78f, 0x30FFFFFF, 0x00FFFFFF, Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        fill.shader = null
    }

    private fun whiteBg(canvas: Canvas) {
        fill.shader = LinearGradient(
            0f, 0f, 0f, 100f,
            intArrayOf(0xFFFFFFFF.toInt(), 0xFFF1F1F6.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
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
        paint: Paint = textPaint
    ) {
        paint.color = color
        paint.textSize = size
        val fm = paint.fontMetrics
        canvas.drawText(text, cx, cy - (fm.ascent + fm.descent) / 2f, paint)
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
            "maps" -> drawMaps(canvas)
            else -> drawGeneric(canvas)
        }
    }

    private fun drawPhone(canvas: Canvas) {
        bg(canvas, 0xFF6BF07A.toInt(), 0xFF12B838.toInt())
        vector(canvas, R.drawable.ic_phone, Color.WHITE, 22f, 21f, 78f, 79f)
    }

    private fun drawMessages(canvas: Canvas) {
        bg(canvas, 0xFF6BF078.toInt(), 0xFF0ECB39.toInt())
        fill.shader = null
        fill.color = Color.WHITE
        path.reset()
        path.addRoundRect(RectF(14f, 17f, 86f, 69f), 27f, 27f, Path.Direction.CW)
        canvas.drawPath(path, fill)
        // speech-bubble tail (bottom-left, like iOS Messages)
        path.reset()
        path.moveTo(33f, 60f)
        path.cubicTo(31f, 72f, 25f, 81f, 15f, 87f)
        path.cubicTo(33f, 87f, 48f, 79f, 57f, 67f)
        path.close()
        canvas.drawPath(path, fill)
    }

    private fun drawSafari(canvas: Canvas) {
        bg(canvas, 0xFF3CCBFF.toInt(), 0xFF0066F5.toInt())
        circle(canvas, 50f, 50f, 39.5f, 0xFFF8FBFF.toInt())
        circle(canvas, 50f, 50f, 34.5f, 0xFFE9F2FF.toInt())
        // compass ticks
        for (i in 0 until 60) {
            val cardinal = i % 15 == 0
            val major = i % 5 == 0
            if (!major && i % 1 != 0) continue
            canvas.save()
            canvas.rotate(i * 6f, 50f, 50f)
            stroke.color = if (cardinal) 0xFF6F86AB.toInt() else if (major) 0xFF9DB2D4.toInt() else 0xFFC3D2E8.toInt()
            stroke.strokeWidth = if (cardinal) 1.7f else if (major) 1.2f else 0.8f
            val outer = 15.5f
            val inner = if (cardinal) 22.5f else if (major) 20.5f else 18.2f
            canvas.drawLine(50f, outer, 50f, inner, stroke)
            canvas.restore()
        }
        // compass needle
        canvas.save()
        canvas.rotate(45f, 50f, 50f)
        fill.shader = null
        fill.color = 0xFFD5DBE6.toInt()
        path.reset()
        path.moveTo(50f, 84f)
        path.lineTo(58f, 50f)
        path.lineTo(42f, 50f)
        path.close()
        canvas.drawPath(path, fill)
        fill.color = 0xFFFF3B30.toInt()
        path.reset()
        path.moveTo(50f, 16f)
        path.lineTo(58f, 50f)
        path.lineTo(42f, 50f)
        path.close()
        canvas.drawPath(path, fill)
        canvas.restore()
        circle(canvas, 50f, 50f, 3.0f, Color.WHITE)
        circle(canvas, 50f, 50f, 1.4f, 0xFFB9C4D6.toInt())
    }

    private fun drawCamera(canvas: Canvas) {
        bg(canvas, 0xFF9FA0A6.toInt(), 0xFF48484D.toInt())
        circle(canvas, 50f, 53f, 27f, 0xFF18181A.toInt())
        circle(canvas, 50f, 53f, 25f, 0xFF262629.toInt())
        stroke.color = 0xFFC9C9CE.toInt()
        stroke.strokeWidth = 2.8f
        canvas.drawCircle(50f, 53f, 22.5f, stroke)
        fill.shader = RadialGradient(
            43f, 44f, 24f,
            intArrayOf(0xFF636A73.toInt(), 0xFF2A2D33.toInt(), 0xFF060608.toInt()),
            floatArrayOf(0f, 0.5f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawCircle(50f, 53f, 17.5f, fill)
        fill.shader = null
        // aperture hints
        stroke.color = 0x553A3F47
        stroke.strokeWidth = 1.1f
        for (i in 0 until 6) {
            canvas.save()
            canvas.rotate(i * 60f, 50f, 53f)
            canvas.drawLine(50f, 39f, 50f, 47f, stroke)
            canvas.restore()
        }
        fill.shader = RadialGradient(
            43f, 43f, 10f,
            intArrayOf(0x66FFFFFF, 0x00FFFFFF),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawCircle(43f, 44f, 9f, fill)
        fill.shader = null
        circle(canvas, 76f, 25f, 4.2f, 0xFFFFD60A.toInt())
        circle(canvas, 75f, 24f, 1.4f, 0x88FFFFFF.toInt())
    }

    private fun drawPhotos(canvas: Canvas) {
        whiteBg(canvas)
        val colors = intArrayOf(
            0xFFFFCC00.toInt(), 0xFFFF9500.toInt(), 0xFFFF3B30.toInt(), 0xFFFF2D55.toInt(),
            0xFFAF52DE.toInt(), 0xFF5856D6.toInt(), 0xFF0A84FF.toInt(), 0xFF34C759.toInt()
        )
        fill.shader = null
        for (i in 0 until 8) {
            canvas.save()
            canvas.rotate(i * 45f, 50f, 50f)
            fill.color = colors[i]
            fill.alpha = 238
            path.reset()
            path.moveTo(50f, 50f)
            path.cubicTo(39.5f, 43f, 35.5f, 28f, 42f, 17f)
            path.cubicTo(45.5f, 11f, 54.5f, 11f, 58f, 17f)
            path.cubicTo(64.5f, 28f, 60.5f, 43f, 50f, 50f)
            path.close()
            canvas.drawPath(path, fill)
            fill.alpha = 255
            canvas.restore()
        }
        circle(canvas, 50f, 50f, 5.2f, 0x88FFFFFF.toInt())
    }

    private fun drawSettings(canvas: Canvas) {
        bg(canvas, 0xFFD5D5DA.toInt(), 0xFF6A6A70.toInt())
        drawGear(canvas, 42f, 58f, 31f, 12, 0xFFF2F2F7.toInt(), 0xFF6F6F75.toInt(), 8.8f)
        drawGear(canvas, 73f, 30f, 17f, 10, 0xFFE7E7EC.toInt(), 0xFF8E8E93.toInt(), 4.8f)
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
            rect.set(cx - outerR * 0.17f, cy - outerR * 1.06f, cx + outerR * 0.17f, cy - outerR * 0.50f)
            canvas.drawRoundRect(rect, outerR * 0.07f, outerR * 0.07f, fill)
            canvas.restore()
        }
        canvas.drawCircle(cx, cy, outerR * 0.84f, fill)
        fill.color = holeColor
        canvas.drawCircle(cx, cy, holeR + outerR * 0.10f, fill)
        fill.color = color
        canvas.drawCircle(cx, cy, holeR * 0.48f, fill)
        fill.color = holeColor
        canvas.drawCircle(cx, cy, holeR * 0.22f, fill)
    }

    private fun drawClock(canvas: Canvas) {
        bg(canvas, 0xFF2C2C2E.toInt(), 0xFF000000.toInt())
        circle(canvas, 50f, 50f, 40f, Color.WHITE)
        stroke.color = 0xFFD9D9DE.toInt()
        stroke.strokeWidth = 1.2f
        canvas.drawCircle(50f, 50f, 39.2f, stroke)
        for (i in 0 until 12) {
            canvas.save()
            canvas.rotate(i * 30f, 50f, 50f)
            val long = i % 3 == 0
            stroke.color = 0xFF1C1C1E.toInt()
            stroke.strokeWidth = if (long) 2.1f else 1.2f
            canvas.drawLine(50f, 14f, 50f, if (long) 20.5f else 18f, stroke)
            canvas.restore()
        }
        val cal = Calendar.getInstance()
        val minute = cal.get(Calendar.MINUTE)
        val second = cal.get(Calendar.SECOND)
        val hour = (cal.get(Calendar.HOUR) % 12) + minute / 60f
        // hour hand
        stroke.color = 0xFF000000.toInt()
        stroke.strokeWidth = 4.9f
        canvas.save()
        canvas.rotate(hour * 30f, 50f, 50f)
        canvas.drawLine(50f, 50f, 50f, 27f, stroke)
        canvas.restore()
        // minute hand
        stroke.strokeWidth = 3.4f
        canvas.save()
        canvas.rotate(minute * 6f, 50f, 50f)
        canvas.drawLine(50f, 50f, 50f, 19f, stroke)
        canvas.restore()
        // second hand
        stroke.color = 0xFFFF9500.toInt()
        stroke.strokeWidth = 1.5f
        canvas.save()
        canvas.rotate(second * 6f, 50f, 50f)
        canvas.drawLine(50f, 58f, 50f, 16f, stroke)
        canvas.restore()
        circle(canvas, 50f, 50f, 3.0f, 0xFFFF9500.toInt())
        circle(canvas, 50f, 50f, 1.3f, 0xFF1C1C1E.toInt())
    }

    private fun drawCalculator(canvas: Canvas) {
        bg(canvas, 0xFF2E2E30.toInt(), 0xFF0A0A0C.toInt())
        // display
        fill.shader = null
        fill.color = 0xFF3A3A3C.toInt()
        rect.set(15f, 10f, 85f, 25f)
        canvas.drawRoundRect(rect, 4.5f, 4.5f, fill)
        textPaint.color = Color.WHITE
        textPaint.textSize = 9.5f
        textPaint.textAlign = Paint.Align.RIGHT
        canvas.drawText("0", 79f, 21f, textPaint)
        textPaint.textAlign = Paint.Align.CENTER

        val bw = 14.2f
        val bh = 10.0f
        val gapX = 3.2f
        val gapY = 2.9f
        val totalW = bw * 4 + gapX * 3
        val startX = (100f - totalW) / 2f
        val startY = 29.5f
        val rows = arrayOf(
            arrayOf("AC", "±", "%", "÷"),
            arrayOf("7", "8", "9", "×"),
            arrayOf("4", "5", "6", "−"),
            arrayOf("1", "2", "3", "+")
        )
        for (r in 0 until 4) {
            for (c in 0 until 4) {
                val l = startX + c * (bw + gapX)
                val t = startY + r * (bh + gapY)
                rect.set(l, t, l + bw, t + bh)
                val isOperator = c == 3
                val isTop = r == 0
                fill.color = when {
                    isOperator -> 0xFFFF9F0A.toInt()
                    isTop -> 0xFF9B9B9F.toInt()
                    else -> 0xFF5A5A5F.toInt()
                }
                canvas.drawRoundRect(rect, 4.2f, 4.2f, fill)
                centeredText(
                    canvas, rows[r][c], l + bw / 2f, t + bh / 2f, 5.7f,
                    if (isTop) 0xFF101012.toInt() else Color.WHITE, textPaint
                )
            }
        }
        // bottom row: wide 0, ., =
        val by = startY + 4 * (bh + gapY)
        val wideW = bw * 2 + gapX
        fill.color = 0xFF5A5A5F.toInt()
        rect.set(startX, by, startX + wideW, by + bh)
        canvas.drawRoundRect(rect, 6f, 6f, fill)
        centeredText(canvas, "0", startX + wideW / 2f, by + bh / 2f, 5.7f, Color.WHITE, textPaint)
        val dotX = startX + 2 * (bw + gapX)
        fill.color = 0xFF5A5A5F.toInt()
        rect.set(dotX, by, dotX + bw, by + bh)
        canvas.drawRoundRect(rect, 4.2f, 4.2f, fill)
        centeredText(canvas, ".", dotX + bw / 2f, by + bh / 2f, 7f, Color.WHITE, boldPaint)
        val eqX = startX + 3 * (bw + gapX)
        fill.color = 0xFFFF9F0A.toInt()
        rect.set(eqX, by, eqX + bw, by + bh)
        canvas.drawRoundRect(rect, 4.2f, 4.2f, fill)
        centeredText(canvas, "=", eqX + bw / 2f, by + bh / 2f, 6.5f, Color.WHITE, textPaint)
    }

    private fun drawCalendar(canvas: Canvas) {
        whiteBg(canvas)
        val cal = Calendar.getInstance()
        val dayName = SimpleDateFormat("EEE", Locale.US).format(Date()).uppercase(Locale.US)
        centeredText(canvas, dayName, 50f, 26f, 16.5f, 0xFFFF3B30.toInt(), boldPaint)
        centeredText(canvas, cal.get(Calendar.DAY_OF_MONTH).toString(), 50f, 63f, 48f, 0xFF1C1C1E.toInt(), lightPaint)
    }

    private fun drawNotes(canvas: Canvas) {
        fill.shader = LinearGradient(
            0f, 0f, 0f, 100f,
            intArrayOf(0xFFFFFFFF.toInt(), 0xFFF2F0E7.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        fill.shader = LinearGradient(
            0f, 0f, 0f, 27f,
            intArrayOf(0xFFFFDD33.toInt(), 0xFFFFC300.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 27f, fill)
        fill.shader = null
        stroke.color = 0xFFD2D2D7.toInt()
        stroke.strokeWidth = 1.7f
        for (y in intArrayOf(41, 55, 69, 83)) {
            canvas.drawLine(14f, y.toFloat(), 86f, y.toFloat(), stroke)
        }
    }

    private fun drawFiles(canvas: Canvas) {
        whiteBg(canvas)
        fill.shader = null
        fill.color = 0xFF3B9BFF.toInt()
        rect.set(17f, 22f, 48f, 42f)
        canvas.drawRoundRect(rect, 5f, 5f, fill)
        fill.shader = LinearGradient(
            0f, 33f, 0f, 81f,
            intArrayOf(0xFF5CB9FF.toInt(), 0xFF0A6BFF.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        rect.set(15f, 33f, 85f, 81f)
        canvas.drawRoundRect(rect, 9f, 9f, fill)
        fill.shader = LinearGradient(
            0f, 33f, 0f, 46f,
            intArrayOf(0x40FFFFFF, 0x00FFFFFF),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        rect.set(15f, 33f, 85f, 46f)
        canvas.drawRoundRect(rect, 9f, 9f, fill)
        fill.shader = null
    }

    private fun drawMusic(canvas: Canvas) {
        bg(canvas, 0xFFFF6A85.toInt(), 0xFFFA233B.toInt())
        fill.shader = null
        fill.color = Color.WHITE
        path.reset()
        path.moveTo(40f, 26f)
        path.lineTo(76f, 19.5f)
        path.lineTo(76f, 30f)
        path.lineTo(40f, 36.5f)
        path.close()
        canvas.drawPath(path, fill)
        stroke.color = Color.WHITE
        stroke.strokeWidth = 5.2f
        canvas.drawLine(42.6f, 32f, 42.6f, 70f, stroke)
        canvas.drawLine(73.4f, 26f, 73.4f, 64f, stroke)
        canvas.save()
        canvas.rotate(-18f, 34f, 72f)
        rect.set(24f, 66f, 44f, 78f)
        canvas.drawOval(rect, fill)
        canvas.restore()
        canvas.save()
        canvas.rotate(-18f, 65f, 66f)
        rect.set(55f, 60f, 75f, 72f)
        canvas.drawOval(rect, fill)
        canvas.restore()
    }

    private fun drawWeather(canvas: Canvas) {
        bg3(canvas, 0xFF79D9FF.toInt(), 0xFF2AA9FF.toInt(), 0xFF0868E8.toInt())
        fill.shader = RadialGradient(
            65f, 34f, 29f, 0x66FFE066, 0x00FFE066, Shader.TileMode.CLAMP
        )
        canvas.drawCircle(65f, 34f, 29f, fill)
        fill.shader = null
        circle(canvas, 65f, 34f, 15.5f, 0xFFFFD60A.toInt())
        fill.shader = RadialGradient(
            61f, 30f, 12f, 0x66FFFFFF, 0x00FFFFFF, Shader.TileMode.CLAMP
        )
        canvas.drawCircle(65f, 34f, 14f, fill)
        fill.shader = null
        // cloud shadow
        fill.color = 0x33000000
        canvas.drawCircle(34f, 64.5f, 13.5f, fill)
        canvas.drawCircle(50f, 56.5f, 18.5f, fill)
        canvas.drawCircle(66f, 64.5f, 13.5f, fill)
        rect.set(29f, 57f, 73f, 79f)
        canvas.drawRoundRect(rect, 11f, 11f, fill)
        // cloud
        fill.shader = LinearGradient(
            0f, 40f, 0f, 80f,
            intArrayOf(0xFFFFFFFF.toInt(), 0xFFE9F3FB.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawCircle(34f, 62f, 13.5f, fill)
        canvas.drawCircle(50f, 54f, 18.5f, fill)
        canvas.drawCircle(66f, 62f, 13.5f, fill)
        rect.set(29f, 55f, 73f, 77f)
        canvas.drawRoundRect(rect, 11f, 11f, fill)
        fill.shader = null
    }

    private fun drawContacts(canvas: Canvas) {
        bg(canvas, 0xFFE8E8ED.toInt(), 0xFFAFAFB6.toInt())
        // book cover
        fill.shader = LinearGradient(
            0f, 12f, 0f, 88f,
            intArrayOf(0xFFF7F7FA.toInt(), 0xFFD8D8DE.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        rect.set(16f, 12f, 78f, 88f)
        canvas.drawRoundRect(rect, 7f, 7f, fill)
        fill.shader = null
        // spine
        fill.color = 0xFFB7B7BE.toInt()
        rect.set(16f, 12f, 22f, 88f)
        canvas.drawRoundRect(rect, 4f, 4f, fill)
        fill.color = 0xFFE9E9EE.toInt()
        rect.set(20f, 12f, 22f, 88f)
        canvas.drawRect(rect, fill)
        // colored index tabs
        val tabs = intArrayOf(
            0xFF0A84FF.toInt(), 0xFF34C759.toInt(), 0xFFFF9F0A.toInt(),
            0xFFFF3B30.toInt(), 0xFFAF52DE.toInt()
        )
        for (i in tabs.indices) {
            fill.color = tabs[i]
            rect.set(79f, 20f + i * 12.5f, 94f, 29.5f + i * 12.5f)
            canvas.drawRoundRect(rect, 3f, 3f, fill)
        }
        // person silhouette clipped to the address-book cover
        canvas.save()
        canvas.clipRect(16f, 12f, 78f, 88f)
        fill.color = 0xFF8E8E93.toInt()
        canvas.drawCircle(48f, 37f, 11.2f, fill)
        rect.set(26f, 53f, 70f, 96f)
        canvas.drawRoundRect(rect, 20f, 20f, fill)
        canvas.restore()
        // subtle cover outline / page edge
        stroke.color = 0xFFB9B9C1.toInt()
        stroke.strokeWidth = 1.2f
        rect.set(16f, 12f, 78f, 88f)
        canvas.drawRoundRect(rect, 7f, 7f, stroke)
        fill.color = 0xFFE2E2E8.toInt()
        rect.set(74f, 14f, 78f, 86f)
        canvas.drawRect(rect, fill)
    }

    private fun drawStore(canvas: Canvas) {
        bg(canvas, 0xFF2FC6FF.toInt(), 0xFF0066FF.toInt())
        stroke.shader = null
        stroke.color = Color.WHITE
        stroke.strokeWidth = 6.9f
        canvas.drawLine(31f, 74f, 50f, 29f, stroke)
        canvas.drawLine(50f, 29f, 69f, 74f, stroke)
        canvas.drawLine(36f, 58f, 64f, 58f, stroke)
    }

    private fun drawMail(canvas: Canvas) {
        bg(canvas, 0xFF6BD5FF.toInt(), 0xFF0A7CFF.toInt())
        fill.shader = LinearGradient(
            0f, 28f, 0f, 72f,
            intArrayOf(0xFFFFFFFF.toInt(), 0xFFE7F3FF.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        rect.set(14f, 28f, 86f, 72f)
        canvas.drawRoundRect(rect, 6.5f, 6.5f, fill)
        fill.shader = null
        stroke.color = 0xFFB4D7FA.toInt()
        stroke.strokeWidth = 2.4f
        path.reset()
        path.moveTo(18f, 33f)
        path.lineTo(50f, 55f)
        path.lineTo(82f, 33f)
        canvas.drawPath(path, stroke)
        fill.color = 0x225A9EDB
        path.reset()
        path.moveTo(18f, 69f)
        path.lineTo(50f, 50f)
        path.lineTo(82f, 69f)
        path.close()
        canvas.drawPath(path, fill)
    }

    private fun drawMaps(canvas: Canvas) {
        // map base
        fill.shader = LinearGradient(
            0f, 0f, 100f, 100f,
            intArrayOf(0xFFEAF4DE.toInt(), 0xFFD6EBC8.toInt()),
            floatArrayOf(0f, 1f), Shader.TileMode.CLAMP
        )
        canvas.drawRect(0f, 0f, 100f, 100f, fill)
        // park
        fill.shader = null
        fill.color = 0xFFA9E2A0.toInt()
        canvas.drawCircle(25f, 72f, 26f, fill)
        // water
        fill.color = 0xFF83D4FF.toInt()
        path.reset()
        path.moveTo(0f, 30f)
        path.cubicTo(25f, 18f, 45f, 44f, 100f, 34f)
        path.lineTo(100f, 44f)
        path.cubicTo(55f, 54f, 25f, 30f, 0f, 42f)
        path.close()
        canvas.drawPath(path, fill)
        // roads
        stroke.color = 0xFFFFFFFF.toInt()
        stroke.strokeWidth = 7f
        canvas.drawLine(16f, 0f, 38f, 100f, stroke)
        stroke.strokeWidth = 5.5f
        canvas.drawLine(68f, 0f, 50f, 100f, stroke)
        canvas.drawLine(0f, 80f, 100f, 60f, stroke)
        // main road accent
        stroke.color = 0xFFFFD45A.toInt()
        stroke.strokeWidth = 2.4f
        canvas.drawLine(16f, 0f, 38f, 100f, stroke)
        // location pin
        fill.shader = null
        fill.color = 0xFFFF3B30.toInt()
        path.reset()
        path.addCircle(64f, 48f, 12f, Path.Direction.CW)
        path.moveTo(55.5f, 55.5f)
        path.lineTo(72.5f, 55.5f)
        path.lineTo(64f, 72f)
        path.close()
        canvas.drawPath(path, fill)
        circle(canvas, 64f, 48f, 4.5f, Color.WHITE)
    }

    private val fallbackPalettes = arrayOf(
        intArrayOf(0xFF6AD8FF.toInt(), 0xFF0066FF.toInt()),
        intArrayOf(0xFF7DF08C.toInt(), 0xFF14B83C.toInt()),
        intArrayOf(0xFFFFB56B.toInt(), 0xFFFF6A00.toInt()),
        intArrayOf(0xFFFF7EB0.toInt(), 0xFFE8285C.toInt()),
        intArrayOf(0xFFC38BFF.toInt(), 0xFF6C3CE8.toInt()),
        intArrayOf(0xFF5BE3D0.toInt(), 0xFF0A9E9A.toInt()),
        intArrayOf(0xFFFFE066.toInt(), 0xFFF5A300.toInt()),
        intArrayOf(0xFF9EB4FF.toInt(), 0xFF4459D8.toInt())
    )

    private fun drawGeneric(canvas: Canvas) {
        val icon = loadGeneric()
        if (icon != null) {
            fill.shader = null
            fill.color = Color.WHITE
            canvas.drawRect(0f, 0f, 100f, 100f, fill)
            // Preserve the app icon's aspect ratio and centre-crop it into the squircle.
            val iw = icon.intrinsicWidth
            val ih = icon.intrinsicHeight
            if (iw > 0 && ih > 0) {
                val scale = maxOf(100f / iw, 100f / ih)
                val dw = iw * scale
                val dh = ih * scale
                val l = (100f - dw) / 2f
                val t = (100f - dh) / 2f
                icon.setBounds(
                    l.roundToInt(), t.roundToInt(),
                    (l + dw).roundToInt(), (t + dh).roundToInt()
                )
            } else {
                icon.setBounds(0, 0, 100, 100)
            }
            icon.draw(canvas)
        } else {
            val key = entry.label + "|" + entry.packageName
            val palette = fallbackPalettes[Math.floorMod(key.hashCode(), fallbackPalettes.size)]
            bg(canvas, palette[0], palette[1])
            val letter = entry.label.trim().take(1).uppercase(Locale.US).ifEmpty { "?" }
            centeredText(canvas, letter, 50f, 50f, 46f, Color.WHITE, boldPaint)
        }
    }

    override fun setAlpha(alpha: Int) {
        fill.alpha = alpha
        stroke.alpha = alpha
        textPaint.alpha = alpha
        boldPaint.alpha = alpha
        lightPaint.alpha = alpha
        invalidateSelf()
    }

    override fun setColorFilter(colorFilter: ColorFilter?) {
        fill.colorFilter = colorFilter
        stroke.colorFilter = colorFilter
        textPaint.colorFilter = colorFilter
        boldPaint.colorFilter = colorFilter
        lightPaint.colorFilter = colorFilter
        invalidateSelf()
    }

    @Deprecated("Deprecated in Java")
    override fun getOpacity(): Int = PixelFormat.TRANSLUCENT

    override fun getIntrinsicWidth(): Int = sizePx
    override fun getIntrinsicHeight(): Int = sizePx
}
