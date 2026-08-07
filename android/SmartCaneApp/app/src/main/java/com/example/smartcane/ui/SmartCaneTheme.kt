package com.example.smartcane.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

private val SmartCaneColorScheme = lightColorScheme(
    primary = Color(0xFF1D4ED8),
    onPrimary = Color.White,
    secondary = Color(0xFF0F766E),
    tertiary = Color(0xFF7C3AED),
    background = Color(0xFFF8FAFC),
    surface = Color.White,
    surfaceVariant = Color(0xFFEFF6FF),
    error = Color(0xFFDC2626)
)

@Composable
fun SmartCaneTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = SmartCaneColorScheme,
        typography = MaterialTheme.typography,
        content = content
    )
}
