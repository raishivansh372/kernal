package com.fable.app

/**
 * A single chat message in the Fable conversation.
 *
 * @param text   the message content
 * @param isUser true if sent by the user, false if from Fable
 */
data class ChatMessage(
    val text: String,
    val isUser: Boolean
)
