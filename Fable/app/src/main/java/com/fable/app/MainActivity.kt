package com.fable.app

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.speech.RecognitionListener
import android.speech.RecognizerIntent
import android.speech.SpeechRecognizer
import android.speech.tts.TextToSpeech
import android.widget.EditText
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import java.util.Calendar
import java.util.Locale

class MainActivity : AppCompatActivity(),
    RecognitionListener,
    TextToSpeech.OnInitListener {

    private lateinit var recyclerView: RecyclerView
    private lateinit var inputField: EditText
    private lateinit var micButton: android.widget.Button
    private lateinit var sendButton: android.widget.Button
    private lateinit var adapter: ChatAdapter
    private val messages = mutableListOf<ChatMessage>()

    private var speechRecognizer: SpeechRecognizer? = null
    private var textToSpeech: TextToSpeech? = null
    private var isListening = false

    private val fableBrain = FableBrain()

    /** True once TTS is ready, so greetings aren't spoken too early. */
    private var ttsReady = false

    companion object {
        private const val REQ_CODE_PERMISSIONS = 100
        private const val REQ_AUDIO = 101
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        recyclerView = findViewById(R.id.chatRecyclerView)
        inputField = findViewById(R.id.inputField)
        micButton = findViewById(R.id.micButton)
        sendButton = findViewById(R.id.sendButton)

        adapter = ChatAdapter(messages)
        val layoutManager = LinearLayoutManager(this)
        layoutManager.stackFromEnd = true
        recyclerView.layoutManager = layoutManager
        recyclerView.adapter = adapter

        textToSpeech = TextToSpeech(this, this)
        speechRecognizer = SpeechRecognizer.createSpeechRecognizer(this)
        speechRecognizer?.setRecognitionListener(this)

        sendButton.setOnClickListener { sendMessage() }
        micButton.setOnClickListener { toggleListening() }

        requestRequiredPermissions()

        // Fable feels alive: greet Boss as soon as the app opens.
        sayGreeting()

        // Start the foreground service so Fable survives in the background
        val serviceIntent = Intent(this, FableService::class.java)
        ContextCompat.startForegroundService(this, serviceIntent)
    }

    // ── Messaging ────────────────────────────────────────────────

    /**
     * Fable's "alive" touch: a warm, time-aware greeting shown in chat
     * (and spoken aloud once TTS is ready).
     */
    private fun sayGreeting() {
        val hour = Calendar.getInstance().get(Calendar.HOUR_OF_DAY)
        val greeting = when {
            hour in 5..11  -> getString(R.string.greeting_morning)
            hour in 12..16 -> getString(R.string.greeting_afternoon)
            hour in 17..21 -> getString(R.string.greeting_evening)
            else           -> getString(R.string.greeting_night)
        }
        adapter.addMessage(ChatMessage(greeting, isUser = false))
        recyclerView.smoothScrollToPosition(adapter.itemCount - 1)
        speak(greeting)
    }

    /** Speak aloud only when TTS has finished initializing. */
    private fun speak(text: String) {
        if (ttsReady) {
            textToSpeech?.speak(text, TextToSpeech.QUEUE_FLUSH, null, "fable_${System.currentTimeMillis()}")
        }
    }

    private fun sendMessage() {
        val text = inputField.text.toString().trim()
        if (text.isEmpty()) return

        adapter.addMessage(ChatMessage(text, isUser = true))
        recyclerView.smoothScrollToPosition(adapter.itemCount - 1)
        inputField.setText("")

        // Show thinking indicator
        val thinkingMsg = adapter.itemCount
        adapter.addMessage(ChatMessage(getString(R.string.thinking), isUser = false))
        recyclerView.smoothScrollToPosition(adapter.itemCount - 1)

        // Get Fable's response asynchronously
        fableBrain.getReply(text) { reply ->
            runOnUiThread {
                // Replace the "thinking" placeholder with the real reply
                messages[thinkingMsg] = ChatMessage(reply, isUser = false)
                adapter.notifyItemChanged(thinkingMsg)
                recyclerView.smoothScrollToPosition(adapter.itemCount - 1)

                // Speak the reply
                speak(reply)
            }
        }
    }

    // ── Voice Input (STT) ─────────────────────────────────────────

    private fun toggleListening() {
        if (isListening) {
            speechRecognizer?.stopListening()
            isListening = false
        } else {
            val intent = Intent(RecognizerIntent.ACTION_RECOGNIZE_SPEECH).apply {
                putExtra(RecognizerIntent.EXTRA_LANGUAGE_MODEL, RecognizerIntent.LANGUAGE_MODEL_FREE_FORM)
                putExtra(RecognizerIntent.EXTRA_LANGUAGE, Locale.getDefault())
                putExtra(RecognizerIntent.EXTRA_PROMPT, "Say something to Fable…")
            }
            speechRecognizer?.startListening(intent)
            isListening = true
        }
    }

    override fun onReadyForSpeech(params: Bundle?) {
        inputField.setText(getString(R.string.listening))
    }

    override fun onResults(results: Bundle?) {
        isListening = false
        val matches = results?.getStringArrayList(SpeechRecognizer.RESULTS_RECOGNITION)
        val spoken = matches?.firstOrNull() ?: ""
        inputField.setText(spoken)
        if (spoken.isNotEmpty()) sendMessage()
    }

    override fun onError(error: Int) {
        isListening = false
        inputField.setText("")
    }

    override fun onBeginningOfSpeech() {}
    override fun onBufferReceived(buffer: ByteArray?) {}
    override fun onEndOfSpeech() {}
    override fun onEvent(eventType: Int, params: Bundle?) {}
    override fun onPartialResults(partialResults: Bundle?) {}
    override fun onRmsChanged(rmsdB: Float) {}

    // ── TTS Init ──────────────────────────────────────────────────

    override fun onInit(status: Int) {
        if (status == TextToSpeech.SUCCESS) {
            textToSpeech?.language = Locale.US
            ttsReady = true
            // Re-speak the greeting if TTS became ready after onCreate.
            if (messages.isEmpty()) sayGreeting()
        }
    }

    // ── Permissions ───────────────────────────────────────────────

    private fun requestRequiredPermissions() {
        val needed = mutableListOf<String>()
        if (ContextCompat.checkSelfPermission(this, Manifest.permission.RECORD_AUDIO)
            != PackageManager.PERMISSION_GRANTED
        ) needed.add(Manifest.permission.RECORD_AUDIO)

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            if (ContextCompat.checkSelfPermission(this, Manifest.permission.POST_NOTIFICATIONS)
                != PackageManager.PERMISSION_GRANTED
            ) needed.add(Manifest.permission.POST_NOTIFICATIONS)
        }

        if (needed.isNotEmpty()) {
            ActivityCompat.requestPermissions(this, needed.toTypedArray(), REQ_CODE_PERMISSIONS)
        }
    }

    override fun onDestroy() {
        speechRecognizer?.destroy()
        textToSpeech?.shutdown()
        super.onDestroy()
    }
}
