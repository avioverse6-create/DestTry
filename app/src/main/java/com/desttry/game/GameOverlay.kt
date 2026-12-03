package com.desttry.game

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.view.MotionEvent
import android.view.View
import kotlin.math.min

/** Touch interaction and cinematic sequence controller for 03:33. */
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
    private var joystickPointerId = MotionEvent.INVALID_POINTER_ID
    private var lookPointerId = MotionEvent.INVALID_POINTER_ID
    private var joystickOriginX = 0f
    private var joystickOriginY = 0f
    private var lookLastX = 0f
    private var lookLastY = 0f
    private var inventoryOpen = false
    private var wakeStarted = 0L
    private var alarmOff = false
    private var drankWater = false
    private var hint = "Пора идти на кухню."

    private fun text(c: Canvas, value: String, x: Float, y: Float, size: Float, color: Int = Color.WHITE) {
        paint.color = color
        paint.textSize = size
        paint.typeface = android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.NORMAL)
        paint.textAlign = Paint.Align.CENTER
        c.drawText(value, x, y, paint)
    }
    private fun panel(c: Canvas, rect: RectF, alpha: Int = 190) {
        paint.color = Color.argb(alpha, 8, 10, 15)
        c.drawRoundRect(rect, 16f, 16f, paint)
        paint.color = Color.argb(145, 210, 210, 220)
        paint.style = Paint.Style.STROKE
        paint.strokeWidth = 1.4f
        c.drawRoundRect(rect, 16f, 16f, paint)
        paint.style = Paint.Style.FILL
    }
    private fun button(c: Canvas, rect: RectF, label: String, size: Float = 18f) {
        panel(c, rect, 225)
        text(c, label, rect.centerX(), rect.centerY() + size * .34f, size)
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val w = width.toFloat()
        val h = height.toFloat()
        when (stage) {
            Stage.MENU -> {
                text(canvas, "03:33", w / 2, h * .37f, min(w, h) * .13f)
                text(canvas, "НЕ ВСЁ, ЧТО ТЫ ВИДИШЬ, СУЩЕСТВУЕТ", w / 2, h * .45f, 15f, Color.LTGRAY)
                button(canvas, RectF(w * .39f, h * .58f, w * .61f, h * .70f), "ИГРАТЬ", 22f)
            }
            Stage.WARNING -> {
                panel(canvas, RectF(w * .10f, h * .11f, w * .90f, h * .89f), 240)
                text(canvas, "ПРЕДУПРЕЖДЕНИЕ", w / 2, h * .24f, 24f, Color.rgb(220, 65, 65))
                text(canvas, "Игра содержит интенсивные сцены ужаса,", w / 2, h * .35f, 17f)
                text(canvas, "громкие внезапные звуки, вспышки и искажения.", w / 2, h * .41f, 17f)
                text(canvas, "При фоточувствительной эпилепсии возможен риск приступа.", w / 2, h * .49f, 14f)
                text(canvas, "При необходимости уменьшите вспышки и громкость.", w / 2, h * .56f, 15f)
                button(canvas, RectF(w * .34f, h * .69f, w * .66f, h * .80f), "ПРОДОЛЖИТЬ", 17f)
            }
            Stage.WAKE -> {
                val elapsed = (System.currentTimeMillis() - wakeStarted).coerceAtLeast(0L)
                val progress = (elapsed / 2400f).coerceIn(0f, 1f)
                paint.color = Color.BLACK
                canvas.drawRect(0f, 0f, w, h * (0.5f - progress * .5f), paint)
                canvas.drawRect(0f, h * (0.5f + progress * .5f), w, h, paint)
                text(canvas, "Вы медленно приходите в себя…", w / 2, h * .91f, 16f, Color.LTGRAY)
                if (progress < 1f) postInvalidateDelayed(32)
                else text(canvas, "КОСНИТЕСЬ, ЧТОБЫ ОТКРЫТЬ ГЛАЗА", w / 2, h * .96f, 11f, Color.GRAY)
            }
            Stage.ALARM -> {
                panel(canvas, RectF(w * .30f, h * .17f, w * .70f, h * .78f), 230)
                text(canvas, "ТУМБОЧКА", w / 2, h * .27f, 14f, Color.LTGRAY)
                text(canvas, "03:33", w / 2, h * .46f, min(w, h) * .15f, Color.rgb(255, 95, 70))
                text(canvas, if (alarmOff) "ТИШИНА" else "БУДИЛЬНИК ЗВОНИТ", w / 2, h * .55f, 15f, Color.LTGRAY)
                button(canvas, RectF(w * .36f, h * .63f, w * .64f, h * .73f), if (alarmOff) "ВЗЯТЬ БУТЫЛКУ" else "ВЫКЛЮЧИТЬ", 15f)
            }
            Stage.BOTTLE -> {
                text(canvas, "На тумбочке стоит бутылка воды.", w / 2, h * .78f, 17f)
                text(canvas, if (drankWater) "Вы делаете последний глоток." else "Крышка тихо щёлкает.", w / 2, h * .84f, 14f, Color.LTGRAY)
                button(canvas, RectF(w * .35f, h * .87f, w * .65f, h * .96f), if (drankWater) "ВСТАТЬ С КРОВАТИ" else "ОТКРЫТЬ И ВЫПИТЬ", 14f)
            }
            Stage.BEDROOM -> {
                text(canvas, "СПАЛЬНЯ", w * .5f, h * .08f, 15f, Color.LTGRAY)
                panel(canvas, RectF(w * .34f, h * .12f, w * .66f, h * .20f), 125)
                text(canvas, hint, w * .5f, h * .17f, 14f)
                button(canvas, RectF(w * .78f, h * .43f, w * .97f, h * .57f), "ДЕЙСТВИЕ", 13f)
                paint.color = Color.argb(125, 12, 14, 18)
                canvas.drawCircle(w * .94f, h * .12f, h * .055f, paint)
                text(canvas, "≡", w * .94f, h * .14f, 25f)
                if (inventoryOpen) {
                    panel(canvas, RectF(w * .66f, h * .22f, w * .96f, h * .68f), 235)
                    text(canvas, "КАРМАНЫ", w * .81f, h * .32f, 16f)
                    text(canvas, "Пока пусто", w * .81f, h * .44f, 14f, Color.LTGRAY)
                    text(canvas, "Предметы появятся", w * .81f, h * .50f, 12f, Color.LTGRAY)
                    text(canvas, "здесь после подбора.", w * .81f, h * .55f, 12f, Color.LTGRAY)
                    text(canvas, "КОСНИТЕСЬ ≡, ЧТОБЫ ЗАКРЫТЬ", w * .81f, h * .63f, 9f, Color.GRAY)
                }
                paint.color = Color.argb(65, 230, 230, 240)
                paint.style = Paint.Style.STROKE
                paint.strokeWidth = 3f
                canvas.drawCircle(w * .13f, h * .78f, h * .13f, paint)
                canvas.drawCircle(w * .13f + moveX * h * .07f, h * .78f - moveY * h * .07f, h * .045f, paint)
                canvas.drawCircle(w * .88f, h * .72f, h * .08f, paint)
                paint.style = Paint.Style.FILL
                text(canvas, "ОСМОТРЕТЬСЯ", w * .88f, h * .86f, 10f, Color.LTGRAY)
            }
        }
    }

    private fun beginGameplayPointer(event: MotionEvent, index: Int) {
        val x = event.getX(index)
        val y = event.getY(index)
        val w = width.toFloat()
        val h = height.toFloat()
        val id = event.getPointerId(index)
        if (x < w * .32f && y > h * .48f && joystickPointerId == MotionEvent.INVALID_POINTER_ID) {
            joystickPointerId = id
            joystickOriginX = x
            joystickOriginY = y
            moveX = 0f
            moveY = 0f
        } else if (x >= w * .55f && y > h * .25f && lookPointerId == MotionEvent.INVALID_POINTER_ID) {
            lookPointerId = id
            lookLastX = x
            lookLastY = y
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        val w = width.toFloat()
        val h = height.toFloat()
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                val index = event.actionIndex
                if (stage == Stage.BEDROOM) {
                    val x = event.getX(index)
                    val y = event.getY(index)
                    if (event.actionMasked == MotionEvent.ACTION_DOWN && x > w * .87f && y < h * .22f) {
                        inventoryOpen = !inventoryOpen
                    } else if (event.actionMasked == MotionEvent.ACTION_DOWN &&
                        x > w * .76f && y >= h * .40f && y <= h * .60f) {
                        hint = when (MainActivity.nativeInteract()) {
                            1 -> "Коридорный свет загорелся."
                            2 -> "Из крана потекла вода."
                            3 -> "Вы закрыли кран."
                            4 -> "Свет в коридоре погас."
                            5 -> "В зеркале появилось нечто. Не приближайтесь."
                            6 -> "Отражение снова исчезло."
                            else -> "Рядом нет предмета, с которым можно взаимодействовать."
                        }
                    } else if (!inventoryOpen) {
                        beginGameplayPointer(event, index)
                    }
                } else if (event.actionMasked == MotionEvent.ACTION_DOWN) {
                    when (stage) {
                        Stage.MENU -> if (event.y in (h * .55f)..(h * .74f)) stage = Stage.WARNING
                        Stage.WARNING -> if (event.y in (h * .66f)..(h * .84f)) {
                            stage = Stage.WAKE
                            wakeStarted = System.currentTimeMillis()
                            postInvalidateDelayed(32)
                        }
                        Stage.WAKE -> if (System.currentTimeMillis() - wakeStarted >= 1800L) stage = Stage.ALARM
                        Stage.ALARM -> if (event.y > h * .60f && event.x in (w * .30f)..(w * .70f)) {
                            if (!alarmOff) alarmOff = true else stage = Stage.BOTTLE
                        }
                        Stage.BOTTLE -> if (event.y > h * .84f) {
                            if (!drankWater) drankWater = true else {
                                stage = Stage.BEDROOM
                                hint = "Выйдите в коридор. Осматривайте стены и предметы — с ними можно взаимодействовать."
                            }
                        }
                        else -> Unit
                    }
                }
                invalidate()
                return true
            }
            MotionEvent.ACTION_MOVE -> {
                var lookDx = 0f
                var lookDy = 0f
                for (i in 0 until event.pointerCount) {
                    val id = event.getPointerId(i)
                    val x = event.getX(i)
                    val y = event.getY(i)
                    if (id == joystickPointerId) {
                        moveX = ((x - joystickOriginX) / (h * .13f)).coerceIn(-1f, 1f)
                        moveY = ((joystickOriginY - y) / (h * .13f)).coerceIn(-1f, 1f)
                    } else if (id == lookPointerId) {
                        lookDx += ((x - lookLastX) / (w * .12f)).coerceIn(-1f, 1f)
                        lookDy += ((lookLastY - y) / (h * .12f)).coerceIn(-1f, 1f)
                        lookLastX = x
                        lookLastY = y
                    }
                }
                MainActivity.nativeSetPlayerInput(moveX, moveY, lookDx, lookDy)
                invalidate()
                return true
            }
            MotionEvent.ACTION_POINTER_UP, MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                val index = event.actionIndex.coerceIn(0, event.pointerCount - 1)
                val releasedId = if (event.pointerCount > 0) event.getPointerId(index) else MotionEvent.INVALID_POINTER_ID
                if (releasedId == joystickPointerId || event.actionMasked == MotionEvent.ACTION_CANCEL) {
                    joystickPointerId = MotionEvent.INVALID_POINTER_ID
                    moveX = 0f
                    moveY = 0f
                }
                if (releasedId == lookPointerId || event.actionMasked == MotionEvent.ACTION_CANCEL) {
                    lookPointerId = MotionEvent.INVALID_POINTER_ID
                }
                if (event.actionMasked == MotionEvent.ACTION_UP || event.actionMasked == MotionEvent.ACTION_CANCEL) {
                    joystickPointerId = MotionEvent.INVALID_POINTER_ID
                    lookPointerId = MotionEvent.INVALID_POINTER_ID
                    moveX = 0f
                    moveY = 0f
                }
                MainActivity.nativeSetPlayerInput(moveX, moveY, 0f, 0f)
                invalidate()
                return true
            }
        }
        return true
    }
}
