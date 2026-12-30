package com.fable.home

import android.app.Activity
import android.app.ActivityOptions
import android.os.Bundle
import android.view.View
import android.widget.GridLayout
import android.widget.TextView
import android.widget.Toast

class CategoryActivity : Activity() {

    private lateinit var grid: GridLayout

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_category)
        hideSystemBars()

        grid = findViewById(R.id.category_grid)
        val title = findViewById<TextView>(R.id.category_title)
        title.text = intent.getStringExtra("title").orEmpty()
        findViewById<View>(R.id.category_back).setOnClickListener {
            finish()
            overridePendingTransition(android.R.anim.fade_in, android.R.anim.fade_out)
        }

        val keys: ArrayList<String> = intent.getStringArrayListExtra("keys") ?: ArrayList<String>()
        val all = AppsRepository.load(this)
        val keySet = keys.toHashSet()
        val apps = keys.mapNotNull { key -> all.firstOrNull { it.key == key } }
            .ifEmpty { all.filter { it.key in keySet } }

        val widthDp = resources.displayMetrics.widthPixels / resources.displayMetrics.density
        val iconDp = (widthDp * 0.156f).toInt().coerceIn(52, 66)
        for (entry in apps) {
            val icon = AppIconView(this).apply { bind(entry, true, iconDp) }
            icon.setOnClickListener { v -> launch(entry, v) }
            val lp = GridLayout.LayoutParams()
            lp.width = 0
            lp.height = android.view.ViewGroup.LayoutParams.WRAP_CONTENT
            lp.columnSpec = GridLayout.spec(GridLayout.UNDEFINED, 1f)
            lp.rowSpec = GridLayout.spec(GridLayout.UNDEFINED)
            lp.setMargins(dp(3), dp(6), dp(3), dp(12))
            grid.addView(icon, lp)
        }
    }

    private fun launch(entry: AppEntry, source: View) {
        try {
            val opts = ActivityOptions.makeScaleUpAnimation(
                source, 0, 0, source.width.coerceAtLeast(1), source.height.coerceAtLeast(1)
            ).toBundle()
            startActivity(entry.intent, opts)
        } catch (e: Exception) {
            Toast.makeText(this, "Cannot open ${entry.label}", Toast.LENGTH_SHORT).show()
        }
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hideSystemBars()
    }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() {
        finish()
        overridePendingTransition(android.R.anim.fade_in, android.R.anim.fade_out)
    }
}
