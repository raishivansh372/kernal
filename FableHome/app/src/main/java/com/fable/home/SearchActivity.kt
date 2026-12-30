package com.fable.home

import android.app.Activity
import android.content.Intent
import android.os.Bundle
import android.text.Editable
import android.text.TextWatcher
import android.view.View
import android.view.inputmethod.InputMethodManager
import android.widget.EditText
import android.widget.GridLayout
import android.widget.Toast

class SearchActivity : Activity() {

    private lateinit var grid: GridLayout
    private lateinit var input: EditText
    private var apps: List<AppEntry> = emptyList()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_search)
        hideSystemBars()
        grid = findViewById(R.id.search_grid)
        input = findViewById(R.id.search_input)

        apps = AppsRepository.load(this)

        findViewById<View>(R.id.search_root).setOnClickListener { finish() }

        input.addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) {}
            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {}
            override fun afterTextChanged(s: Editable?) {
                filterApps(s?.toString().orEmpty())
            }
        })
        filterApps("")
        input.requestFocus()
        input.post {
            val imm = getSystemService(INPUT_METHOD_SERVICE) as? InputMethodManager
            imm?.showSoftInput(input, InputMethodManager.SHOW_IMPLICIT)
        }
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hideSystemBars()
    }

    private fun filterApps(query: String) {
        grid.removeAllViews()
        val q = query.trim().lowercase()
        val list = if (q.isEmpty()) apps else apps.filter { it.label.lowercase().contains(q) }
        val widthDp = resources.displayMetrics.widthPixels / resources.displayMetrics.density
        val iconDp = (widthDp * 0.156f).toInt().coerceIn(52, 66)
        for (entry in list) {
            val icon = AppIconView(this).apply { bind(entry, true, iconDp) }
            icon.setOnClickListener {
                try {
                    startActivity(entry.intent)
                    finish()
                    overridePendingTransition(android.R.anim.fade_in, android.R.anim.fade_out)
                } catch (e: Exception) {
                    Toast.makeText(this, "Cannot open ${entry.label}", Toast.LENGTH_SHORT).show()
                }
            }
            val lp = GridLayout.LayoutParams()
            lp.width = 0
            lp.height = android.view.ViewGroup.LayoutParams.WRAP_CONTENT
            lp.columnSpec = GridLayout.spec(GridLayout.UNDEFINED, 1f)
            lp.rowSpec = GridLayout.spec(GridLayout.UNDEFINED)
            lp.setMargins(dp(3), dp(2), dp(3), dp(8))
            grid.addView(icon, lp)
        }
    }
}
