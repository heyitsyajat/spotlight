// Spotlight for Android — root build file.
// The Android app is fully independent from the Windows application in ../src.
plugins {
    alias(libs.plugins.android.application) apply false
    alias(libs.plugins.kotlin.android) apply false
    alias(libs.plugins.kotlin.compose) apply false
}
