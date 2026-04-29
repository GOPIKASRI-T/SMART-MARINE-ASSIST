package com.example.myapplication

import android.os.Bundle
import android.util.Log
import android.webkit.JavascriptInterface
import android.webkit.WebSettings
import android.webkit.WebView
import android.webkit.WebViewClient
import androidx.appcompat.app.AppCompatActivity
import com.google.firebase.database.*

class MainActivity : AppCompatActivity() {

    private lateinit var webView: WebView
    private lateinit var database: FirebaseDatabase
    private lateinit var rootRef: DatabaseReference

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        webView = findViewById(R.id.webview)

        val webSettings: WebSettings = webView.settings
        webSettings.javaScriptEnabled = true
        webSettings.domStorageEnabled = true
        webSettings.allowFileAccess = true
        webSettings.allowContentAccess = true

        database = FirebaseDatabase.getInstance("https://aqualure-pro-default-rtdb.asia-southeast1.firebasedatabase.app")
        rootRef = database.getReference("AquaLurePro/device1")

        webView.addJavascriptInterface(WebAppInterface(), "Android")
        webView.webViewClient = object : WebViewClient() {
            override fun onPageFinished(view: WebView?, url: String?) {
                super.onPageFinished(view, url)
                Log.d("WebView", "Page loaded")
            }
        }
        webView.loadUrl("file:///android_asset/index.html")

        rootRef.addValueEventListener(object : ValueEventListener {
            override fun onDataChange(snapshot: DataSnapshot) {
                val temp = snapshot.child("sensorData/temperature").value?.toString() ?: "0"
                val turbidity = snapshot.child("sensorData/turbidity").value?.toString() ?: "Unknown"
                val ultrasonic = snapshot.child("sensorData/ultrasonicValue").value?.toString() ?: "0"
                val mode = snapshot.child("systemMode/modeName").value?.toString()
                    ?: snapshot.child("controls/mode").value?.toString()
                    ?: "Auto-Adaptive"
                val fishCount = snapshot.child("fishDetection/fishCount").value?.toString() ?: "0"
                val movementStatus = snapshot.child("fishDetection/movementStatus").value?.toString() ?: "Unknown"

                Log.d("FirebaseData", "Temperature: $temp")
                Log.d("FirebaseData", "Turbidity: $turbidity")
                Log.d("FirebaseData", "Ultrasonic: $ultrasonic")
                Log.d("FirebaseData", "Mode: $mode")
                Log.d("FirebaseData", "Fish Count: $fishCount")
                Log.d("FirebaseData", "Movement: $movementStatus")

                webView.post {
                    webView.evaluateJavascript(
                        "updateFromFirebase('$temp','$ultrasonic','$mode','$fishCount','$turbidity','$movementStatus')",
                        null
                    )
                }
            }

            override fun onCancelled(error: DatabaseError) {
                Log.e("FirebaseData", "Error: ${error.message}")
            }
        })
    }

    inner class WebAppInterface {

        @JavascriptInterface
        fun startAttraction() {
            rootRef.child("controls/start").setValue(true)
            rootRef.child("controls/systemStatus").setValue("Running")
        }

        @JavascriptInterface
        fun stopSystem() {
            rootRef.child("controls/start").setValue(false)
            rootRef.child("controls/systemStatus").setValue("Stopped")
        }

        @JavascriptInterface
        fun setLedColor(color: String) {
            rootRef.child("controls/ledColor").setValue(color)
        }

        @JavascriptInterface
        fun setVibration(value: Int) {
            rootRef.child("controls/vibrationIntensity").setValue(value)
        }

        @JavascriptInterface
        fun setLightIntensity(value: Int) {
            rootRef.child("controls/lightIntensity").setValue(value)
        }

        @JavascriptInterface
        fun setFrequency(value: Int) {
            rootRef.child("controls/frequency").setValue(value)
        }

        @JavascriptInterface
        fun setPulseInterval(value: String) {
            rootRef.child("controls/pulseInterval").setValue(value)
        }

        @JavascriptInterface
        fun setMode(mode: String) {
            rootRef.child("controls/mode").setValue(mode)
            rootRef.child("systemMode/modeName").setValue(mode)
        }

        @JavascriptInterface
        fun startCapture() {
            rootRef.child("controls/capture").setValue(true)
            rootRef.child("controls/captureStatus").setValue("Started")
        }

        @JavascriptInterface
        fun emergencyStop() {
            rootRef.child("controls/emergencyStop").setValue(true)
            rootRef.child("controls/start").setValue(false)
            rootRef.child("controls/capture").setValue(false)
            rootRef.child("controls/systemStatus").setValue("Emergency Stop")
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() {
        if (webView.canGoBack()) {
            webView.goBack()
        } else {
            super.onBackPressed()
            super.onBackPressed()
        }
    }
}