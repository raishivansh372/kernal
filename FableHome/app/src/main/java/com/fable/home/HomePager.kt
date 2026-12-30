package com.fable.home

import android.content.Context
import android.util.AttributeSet
import android.view.MotionEvent
import android.view.View
import android.widget.FrameLayout
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import kotlin.math.abs
import kotlin.math.ceil
import kotlin.math.floor
import kotlin.math.roundToInt

/** Horizontal home-screen pager with iOS-like page snapping. */
class HomePager @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : HorizontalScrollView(context, attrs) {

    private val container = LinearLayout(context).apply {
        orientation = LinearLayout.HORIZONTAL
        layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.MATCH_PARENT)
    }
    private var pageCount = 0
    private var lastNotifiedPage = -1
    private var capturedFlingVelocity = 0
    private var downX = 0f
    private var downY = 0f
    private var draggingHorizontally = false

    var onPageChanged: ((Int) -> Unit)? = null

    init {
        isHorizontalScrollBarEnabled = false
        overScrollMode = OVER_SCROLL_NEVER
        fillViewport = true
        isSmoothScrollingEnabled = true
        isVerticalScrollBarEnabled = false
        addView(container)
    }

    fun addPage(view: View) {
        val wrapper = FrameLayout(context)
        wrapper.addView(view, FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT))
        container.addView(wrapper, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.MATCH_PARENT))
        pageCount++
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        val prevPage = if (oldw > 0) (scrollX + oldw / 2) / oldw else 0
        for (i in 0 until container.childCount) {
            val child = container.getChildAt(i)
            val lp = child.layoutParams
            lp.width = w
            lp.height = h
            child.layoutParams = lp
        }
        if (oldw > 0 && oldw != w) {
            scrollTo(prevPage.coerceIn(0, pageCount - 1) * w, 0)
        }
        notifyPage()
    }

    fun currentPage(): Int {
        if (width <= 0 || pageCount <= 0) return 0
        return ((scrollX + width / 2) / width).coerceIn(0, pageCount - 1)
    }

    fun goToPage(page: Int) {
        val w = width
        if (w <= 0 || pageCount <= 0) return
        smoothScrollTo(page.coerceIn(0, pageCount - 1) * w, 0)
    }

    override fun onScrollChanged(l: Int, t: Int, oldl: Int, oldt: Int) {
        super.onScrollChanged(l, t, oldl, oldt)
        notifyPage()
    }

    private fun notifyPage() {
        val page = currentPage()
        if (page != lastNotifiedPage) {
            lastNotifiedPage = page
            onPageChanged?.invoke(page)
        }
    }

    override fun onInterceptTouchEvent(ev: MotionEvent): Boolean {
        when (ev.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                downX = ev.x
                downY = ev.y
                capturedFlingVelocity = 0
                draggingHorizontally = false
            }
            MotionEvent.ACTION_MOVE -> {
                val dx = abs(ev.x - downX)
                val dy = abs(ev.y - downY)
                if (dx > context.dp(10) && dx > dy * 1.2f) draggingHorizontally = true
            }
        }
        return super.onInterceptTouchEvent(ev)
    }

    override fun onTouchEvent(ev: MotionEvent): Boolean {
        val handled = super.onTouchEvent(ev)
        if (ev.actionMasked == MotionEvent.ACTION_UP || ev.actionMasked == MotionEvent.ACTION_CANCEL) {
            val w = width
            if (w > 0 && pageCount > 0) {
                val cur = scrollX.toFloat() / w
                var target = cur.roundToInt()
                if (abs(capturedFlingVelocity) > 500) {
                    target = if (capturedFlingVelocity > 0) floor(cur).toInt() + 1 else ceil(cur).toInt() - 1
                }
                target = target.coerceIn(0, pageCount - 1)
                smoothScrollTo(target * w, 0)
            }
            capturedFlingVelocity = 0
            draggingHorizontally = false
        }
        return handled || draggingHorizontally
    }

    /** Swallow the internal fling and snap deterministically on ACTION_UP. */
    override fun fling(velocityX: Int): Boolean {
        capturedFlingVelocity = velocityX
        return true
    }
}
