package com.desttry.game

import android.app.Activity
import android.opengl.GLSurfaceView
import android.os.Bundle
import android.view.View
import android.view.WindowManager
import android.content.pm.ActivityInfo
import android.widget.FrameLayout
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class MainActivity : Activity() {
    private lateinit var gameView: GLSurfaceView
    private lateinit var overlay: GameOverlay

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        window.decorView.systemUiVisibility = (
            View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or View.SYSTEM_UI_FLAG_LAYOUT_STABLE or
            View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
        )

        gameView = GLSurfaceView(this).apply {
            setEGLContextClientVersion(3)
            setRenderer(PrototypeRenderer())
            renderMode = GLSurfaceView.RENDERMODE_CONTINUOUSLY
            preserveEGLContextOnPause = true
        }
        overlay = GameOverlay(this)
        val root = FrameLayout(this)
        root.addView(gameView, FrameLayout.LayoutParams(-1, -1))
        root.addView(overlay, FrameLayout.LayoutParams(-1, -1))
        setContentView(root)
    }

    override fun onPause() {
        if (::gameView.isInitialized) gameView.onPause()
        super.onPause()
    }

    override fun onResume() {
        super.onResume()
        if (::gameView.isInitialized) gameView.onResume()
    }

    private class PrototypeRenderer : GLSurfaceView.Renderer {
        override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) = nativeSurfaceCreated()
        override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) = nativeSurfaceChanged(width, height)
        override fun onDrawFrame(gl: GL10?) = nativeRenderFrame()
    }

    companion object {
        init { System.loadLibrary("game_native") }
        @JvmStatic private external fun nativeSurfaceCreated()
        @JvmStatic private external fun nativeSurfaceChanged(width: Int, height: Int)
        @JvmStatic private external fun nativeRenderFrame()
        @JvmStatic external fun nativeSetPlayerInput(x: Float, y: Float, lookX: Float, lookY: Float)
        @JvmStatic external fun nativeInteract(): Int
        @JvmStatic external fun nativeEscapeMirror()
        @JvmStatic external fun nativeToggleFlashlight(): Int
        @JvmStatic external fun nativeBeginSecondWake()
        @JvmStatic external fun nativeEndSecondWake()
        @JvmStatic external fun nativeUseMedication(): Int
        @JvmStatic external fun nativeGetStorageBearing(): Float
        @JvmStatic external fun nativeGetRedCactusState(): Int
        @JvmStatic external fun nativeResetGame()
    }
}
