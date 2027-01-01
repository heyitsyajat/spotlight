package com.spotlight.island

import android.app.Application
import com.spotlight.island.settings.SettingsRepository

class SpotlightApp : Application() {

    lateinit var settingsRepository: SettingsRepository
        private set

    override fun onCreate() {
        super.onCreate()
        settingsRepository = SettingsRepository(this)
    }
}
