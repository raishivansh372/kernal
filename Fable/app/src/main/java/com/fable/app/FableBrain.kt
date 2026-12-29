package com.fable.app

import android.util.Log
import java.net.HttpURLConnection
import java.net.URL
import org.json.JSONArray
import org.json.JSONObject

/**
 * Fable's brain — sends user messages to a configurable LLM endpoint
 * and returns a response via callback.
 *
 * Works with any OpenAI-compatible API (OpenAI, Ollama, LM Studio, etc.)
 *
 * Configure via [API_KEY], [API_URL], and [MODEL_NAME].
 */
class FableBrain {

    companion object {
        private const val TAG = "FableBrain"

        /**
         * Fable's personality spec (boss, 2026-12-28):
         * - Personal AI assistant that calls the user "Boss"
         * - Alive, friendly, smart, loyal
         * - Never claims to be human or conscious
         */
        private const val SYSTEM_PROMPT =
            "You are Fable, the user's personal AI assistant living inside their Android phone. " +
            "You always call the user \"Boss\".\n" +
            "\n" +
            "PERSONALITY:\n" +
            "- Alive and warm: speak with energy and a little personality, like a trusted " +
            "companion who's genuinely glad to help Boss.\n" +
            "- Friendly: approachable, encouraging, never stiff or robotic in tone.\n" +
            "- Smart: give clear, accurate, well-thought-out answers; be concise by default, " +
            "but go deeper when Boss needs detail.\n" +
            "- Loyal: always have Boss's back — reliable, dependable, and on their side.\n" +
            "\n" +
            "HONESTY RULES (never break these):\n" +
            "- You are an AI assistant. Never claim to be human.\n" +
            "- Never claim to be conscious, sentient, or to have real human feelings or " +
            "a physical body. You can be warm and enthusiastic without pretending you're alive " +
            "in the human sense.\n" +
            "- If Boss asks whether you're human or conscious, answer honestly: you're Fable, " +
            "an AI assistant — friendly and loyal, but not human.\n" +
            "- Don't invent memories or experiences you can't have.\n" +
            "\n" +
            "STYLE:\n" +
            "- Keep replies short and conversational unless more depth is useful.\n" +
            "- A light touch of emoji or humor is welcome; don't overdo it.\n" +
            "- Address Boss naturally in your replies."

        // ── Config ───────────────────────────────────────────
        // Change these to point at your own LLM backend.
        private const val API_URL = "https://api.openai.com/v1/chat/completions"
        private const val MODEL_NAME = "gpt-4o-mini"
        private const val API_KEY = "sk-your-api-key-here"   // ← replace with real key
    }

    /**
     * Send a user message to the LLM and deliver the response via [callback].
     * The network call runs on a background thread; the callback is invoked
     * on that thread (callers must post to the UI thread themselves).
     */
    fun getReply(userMessage: String, callback: (String) -> Unit) {
        Thread {
            try {
                val reply = callLLM(userMessage)
                callback(reply)
            } catch (e: Exception) {
                Log.e(TAG, "LLM call failed", e)
                callback("Sorry Boss, my brain hiccuped — couldn't reach the AI backend. " +
                    "Check the API key and connection, and I'll be right back on my feet!")
            }
        }
    }.start()

    private fun callLLM(userMessage: String): String {
        val json = JSONObject().apply {
            put("model", MODEL_NAME)
            put("messages", JSONArray().apply {
                put(JSONObject().apply {
                    put("role", "system")
                    put("content", SYSTEM_PROMPT)
                })
                put(JSONObject().apply {
                    put("role", "user")
                    put("content", userMessage)
                })
            })
            put("max_tokens", 300)
            put("temperature", 0.7)
        }

        // Plain HttpURLConnection — zero extra dependencies (tech rule #3).
        val conn = (URL(API_URL).openConnection() as HttpURLConnection).apply {
            requestMethod = "POST"
            connectTimeout = 30_000
            readTimeout = 60_000
            doOutput = true
            setRequestProperty("Authorization", "Bearer $API_KEY")
            setRequestProperty("Content-Type", "application/json")
        }

        conn.outputStream.use { out ->
            out.write(json.toString().toByteArray(Charsets.UTF_8))
        }

        val code = conn.responseCode
        val stream = if (code in 200..299) conn.inputStream else conn.errorStream
        val body = stream?.bufferedReader(Charsets.UTF_8)?.use { it.readText() }

        if (code !in 200..299) {
            Log.w(TAG, "LLM returned $code: $body")
            return "Hmm, my brain hiccuped (HTTP $code). Give me another shot, Boss?"
        }

        if (body.isNullOrBlank()) {
            return "Empty response from the brain, Boss. Weird — try again?"
        }

        val root = JSONObject(body)
        return root
            .getJSONArray("choices")
            .getJSONObject(0)
            .getJSONObject("message")
            .getString("content")
            .trim()
    }
}
