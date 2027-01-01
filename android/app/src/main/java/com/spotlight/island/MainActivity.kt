package com.spotlight.island

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import com.spotlight.island.ui.MainScreen
import com.spotlight.island.ui.SpotlightTheme

class MainActivity : ComponentActivity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        val repository = (application as SpotlightApp).settingsRepository
        setContent {
            SpotlightTheme {
                MainScreen(repository = repository)
            }
        }
    }
}
