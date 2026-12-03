package com.desttry.game

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.view.MotionEvent
import android.view.View
import kotlin.math.min

/**
 * Temporary interaction/HUD layer for the first playable sequence.
 * All visual elements are intentionally UI, not final 3D environment assets.
 */
class GameOverlay(context: Context) : View(context) {
    private enum class Stage { MENU, WARNING, WAKE, ALARM, BOTTLE, BEDROOM }
    private var stage = Stage.MENU
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private var downX = 0f
    private var downY = 0f
    private var lastX = 0f
    private var lastY = 0f
    private var moveX = 0f
    private var moveY = 0f
    private var lookX = 0f
    private var lookY = 0f
    private var joystickActive = false
    private var lookActive = false

    private fun text(c: Canvas, value: String, x: Float, y: Float, size: Float, color: Int = Color.WHITE) {
        paint.color = color
        paint.textSize = size
        paint.typeface = android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.NORMAL)
        paint.textAlign = Paint.Align.CENTER
        c.drawText(value, x, y, paint)
    }

    private fun panel(c: Canvas, rect: RectF, alpha: Int = 190) {
        paint.color = Color.argb(alpha, 8, 10, 15)
        c.drawRoundRect(rect, 18f, 18f, paint)
        paint.color = Color.argb(150, 210, 210, 220)
        paint.style = Paint.Style.STROKE
        paint.strokeWidth = 1.5f
        c.drawRoundRect(rect, 18f, 18f, paint)
        paint.style = Paint.Style.FILL
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val w = width.toFloat()
        val h = height.toFloat()
        when (stage) {
            Stage.MENU -> {
                text(canvas, "03:33", w / 2, h * .37f, min(w, h) * .13f)
                text(canvas, "НЕ ВСЁ, ЧТО ТЫ ВИДИШЬ, СУЩЕСТВУЕТ", w / 2, h * .45f, 15f, Color.LTGRAY)
                val r = RectF(w * .39f, h * .58f, w * .61f, h * .70f)
                panel(canvas, r, 220)
                text(canvas, "ИГРАТЬ", w / 2, h * .655f, 22f)
            }
            Stage.WARNING -> {
                panel(canvas, RectF(w * .12f, h * .13f, w * .88f, h * .87f), 235)
                text(canvas, "ПРЕДУПРЕЖДЕНИЕ", w / 2, h * .25f, 24f, Color.rgb(220, 65, 65))
                text(canvas, "Игра содержит интенсивные сцены ужаса,", w / 2, h * .36f, 17f)
                text(canvas, "громкие внезапные звуки, вспышки и искажения.", w / 2, h * .42f, 17f)
                text(canvas, "При фоточувствительной эпилепсии будьте особенно осторожны.", w / 2, h * .49f, 15f)
                text(canvas, "Настройте громкость. Можно уменьшить вспышки в настройках.", w / 2, h * .56f, 15f)
                panel(canvas, RectF(w * .39f, h * .68f, w * .61f, h * .78f), 220)
                text(canvas, "ПРОДОЛЖИТЬ", w / 2, h * .745f, 18f)
            }
            Stage.WAKE -> {
                text(canvas, "…", w / 2, h * .46f, 52f, Color.GRAY)
                text(canvas, "Вы медленно открываете глаза", w / 2, h * .88f, 17f, Color.LTGRAY)
                text(canvas, "КОСНИТЕСЬ, ЧТОБЫ ПРОСНУТЬСЯ", w / 2, h * .94f, 12f, Color.GRAY)
            }
            Stage.ALARM -> {
                panel(canvas, RectF(w * .34f, h * .22f, w * .66f, h * .72f), 225)
                text(canvas, "03:33", w / 2, h * .43f, min(w, h) * .13f, Color.rgb(255, 95, 70))
                text(canvas, "БУДИЛЬНИК ЗВОНИТ", w / 2, h * .51f, 15f, Color.LTGRAY)
                text(canvas, "КОСНИТЕСЬ, ЧТОБЫ ВЫКЛЮЧИТЬ", w / 2, h * .63f, 14f)
            }
            Stage.BOTTLE -> {
                text(canvas, "Вы берёте бутылку воды с тумбочки.", w / 2, h * .82f, 17f)
                text(canvas, "КОСНИТЕСЬ, ЧТОБЫ ОТКРЫТЬ И СДЕЛАТЬ ГЛОТОК", w / 2, h * .90f, 13f)
            }
            Stage.BEDROOM -> {
                text(canvas, "СПАЛЬНЯ", w * .5f, h * .09f, 15f, Color.LTGRAY)
                text(canvas, "Пора идти на кухню.", w * .5f, h * .83f, 17f)
                // Temporary mobile controls; gameplay input is forwarded to the native layer.
                paint.color = Color.argb(65, 230, 230, 240)
                paint.style = Paint.Style.STROKE
                paint.strokeWidth = 3f
                canvas.drawCircle(w * .13f, h * .78f, h * .13f, paint)
                canvas.drawCircle(w * .13f + moveX * h * .07f, h * .78f - moveY * h * .07f, h * .045f, paint)
                canvas.drawCircle(w * .88f, h * .72f, h * .08f, paint)
                paint.style = Paint.Style.FILL
                text(canvas, "СМОТРЕТЬ", w * .88f, h * .86f, 11f, Color.LTGRAY)
            }
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        val w = width.toFloat()
        val h = height.toFloat()
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                downX = event.x; downY = event.y
                lastX = event.x; lastY = event.y
                if (stage == Stage.BEDROOM) {
                    joystickActive = event.x < w * .32f && event.y > h * .48f
                    lookActive = event.x >= w * .55f
                }
                if (stage != Stage.BEDROOM) {
                    when (stage) {
                        Stage.MENU -> if (event.y > h * .52f) stage = Stage.WARNING
                        Stage.WARNING -> if (event.y > h * .62f) stage = Stage.WAKE
                        Stage.WAKE -> stage = Stage.ALARM
                        Stage.ALARM -> stage = Stage.BOTTLE
                        Stage.BOTTLE -> stage = Stage.BEDROOM
                        else -> Unit
                    }
                }
                invalidate()
                return true
            }
            MotionEvent.ACTION_MOVE -> {
                val dx = (event.x - lastX) / (w * .12f)
                val dy = (lastY - event.y) / (h * .12f)
                if (joystickActive) {
                    moveX = ((event.x - downX) / (h * .13f)).coerceIn(-1f, 1f)
                    moveY = ((downY - event.y) / (h * .13f)).coerceIn(-1f, 1f)
                }
                if (lookActive) {
                    lookX = dx.coerceIn(-1f, 1f)
                    lookY = dy.coerceIn(-1f, 1f)
                }
                MainActivity.nativeSetPlayerInput(moveX, moveY, lookX, lookY)
                lastX = event.x; lastY = event.y
                invalidate()
                return true
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                joystickActive = false
                lookActive = false
                moveX = 0f; moveY = 0f; lookX = 0f; lookY = 0f
                MainActivity.nativeSetPlayerInput(0f, 0f, 0f, 0f)
                invalidate()
                return true
            }
        }
        return true
    }
}
