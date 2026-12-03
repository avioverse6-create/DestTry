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
    private enum class Stage { MENU, WARNING, WAKE, ALARM, BOTTLE, BEDROOM, MIRROR_EVENT, SICKNESS, BLACKOUT, SECOND_WAKE, MONSTER_DEATH }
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
    private var equipmentCollected = false
    private var flashlightOn = false
    private var selectedInventoryItem = -1
    private var medicationUsed = false
    private var medicationEffectStarted = 0L
    private var wakeStarted = 0L
    private var mirrorEventStarted = 0L
    private var panicStarted = 0L
    private var sicknessStarted = 0L
    private var blackoutStarted = 0L
    private var secondWakeStarted = 0L
    private var monsterDeathStarted = 0L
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
            Stage.MIRROR_EVENT -> {
                val elapsed = (System.currentTimeMillis() - mirrorEventStarted).coerceAtLeast(0L)
                paint.color = Color.argb(225, 2, 2, 4)
                canvas.drawRect(0f, 0f, w, h, paint)
                // Deliberate post-process-style overlay: moving tape bands, not frame-rate stutters.
                for (i in 0..22) {
                    val y = ((i * 47f + (elapsed * (0.035f + (i % 3) * 0.012f))) % h)
                    paint.color = Color.argb(if (i % 4 == 0) 48 else 22, 210, 220, 225)
                    canvas.drawRect(0f, y, w, y + if (i % 4 == 0) 3f else 1f, paint)
                }
                val shift = ((elapsed / 90L) % 13L).toFloat() - 6f
                paint.color = Color.argb(75, 190, 25, 35)
                canvas.drawRect(w * .08f + shift, h * .25f, w * .92f + shift, h * .255f, paint)
                paint.color = Color.argb(65, 30, 120, 190)
                canvas.drawRect(w * .04f - shift, h * .71f, w * .96f - shift, h * .716f, paint)
                text(canvas, "ЭТО НЕ ТВОЁ ОТРАЖЕНИЕ", w / 2, h * .39f, min(w, h) * .045f, Color.rgb(220, 215, 210))
                text(canvas, "ЗАКРОЙ ДВЕРЬ. НЕ ОБОРАЧИВАЙСЯ.", w / 2, h * .48f, min(w, h) * .032f, Color.rgb(190, 70, 65))
                if (elapsed < 2800L) {
                    text(canvas, "…", w / 2, h * .62f, 34f, Color.LTGRAY)
                    postInvalidateDelayed(45)
                } else {
                    button(canvas, RectF(w * .34f, h * .72f, w * .66f, h * .83f), "ЗАХЛОПНУТЬ ДВЕРЬ", 15f)
                }
            }
            Stage.SICKNESS -> {
                val elapsed = System.currentTimeMillis() - sicknessStarted
                val pulse = (kotlin.math.sin(elapsed / 105.0) * .5 + .5).toFloat()
                paint.color = Color.argb((35 + pulse * 55).toInt(), 70, 5, 10)
                canvas.drawRect(0f, 0f, w, h, paint)
                paint.color = Color.argb(45, 205, 210, 220)
                for (i in 0..10) {
                    val radius = (i * min(w, h) * .075f + elapsed * .035f) % (min(w, h) * .8f)
                    canvas.drawCircle(w * .5f, h * .5f, radius, paint)
                }
                text(canvas, "В ГОЛОВЕ ЗВЕНИТ…", w * .5f, h * .47f, 23f, Color.rgb(220, 205, 195))
                text(canvas, "ТЫ НЕ ДОЛЖЕН БЫЛ ЭТО БРАТЬ", w * .5f, h * .54f, 13f, Color.rgb(175, 95, 90))
                if (elapsed >= 2300L) {
                    MainActivity.nativeBeginSecondWake()
                    blackoutStarted = System.currentTimeMillis()
                    stage = Stage.BLACKOUT
                }
                postInvalidateDelayed(35)
            }
            Stage.BLACKOUT -> {
                paint.color = Color.BLACK
                canvas.drawRect(0f, 0f, w, h, paint)
                text(canvas, "03:33", w * .5f, h * .52f, 26f, Color.rgb(75, 75, 80))
                if (System.currentTimeMillis() - blackoutStarted >= 1700L) {
                    secondWakeStarted = System.currentTimeMillis()
                    MainActivity.nativeEndSecondWake()
                    stage = Stage.SECOND_WAKE
                }
                postInvalidateDelayed(35)
            }
            Stage.SECOND_WAKE -> {
                val elapsed = (System.currentTimeMillis() - secondWakeStarted).coerceAtLeast(0L)
                val open = (elapsed / 1900f).coerceIn(0f, 1f)
                paint.color = Color.BLACK
                canvas.drawRect(0f, 0f, w, h * (0.5f - open * .52f), paint)
                canvas.drawRect(0f, h * (0.5f + open * .52f), w, h, paint)
                val flicker = if ((elapsed / 115L) % 7L == 0L) 0.35f else 1f
                text(canvas, "03:33", w * .5f, h * .50f, min(w, h) * .075f,
                    Color.argb((155 * flicker).toInt(), 130, 170, 175))
                if (elapsed < 2200L) {
                    postInvalidateDelayed(35)
                } else {
                    stage = Stage.BEDROOM
                    hint = "Вы снова очнулись. В доме темно. Найдите кладовую и восстановите электричество."
                }
            }
            Stage.BEDROOM -> {
                if (panicStarted > 0L) {
                    val panicElapsed = System.currentTimeMillis() - panicStarted
                    if (panicElapsed < 5200L) {
                        val pulse = (kotlin.math.sin(panicElapsed / 155.0) * .5 + .5).toFloat()
                        paint.color = Color.argb((18 + pulse * 34).toInt(), 95, 4, 8)
                        canvas.drawRect(0f, 0f, w, h, paint)
                        text(canvas, "СЕРДЦЕ БЬЁТСЯ СЛИШКОМ БЫСТРО", w * .5f, h * .93f, 12f, Color.rgb(205, 155, 150))
                        postInvalidateDelayed(45)
                    } else {
                        panicStarted = 0L
                    }
                }
                if (medicationEffectStarted > 0L) {
                    val elapsed = System.currentTimeMillis() - medicationEffectStarted
                    if (elapsed < 2600L) {
                        val strength = (1f - elapsed / 2600f).coerceIn(0f, 1f)
                        paint.color = Color.argb((strength * 38f).toInt(), 145, 180, 190)
                        canvas.drawRect(0f, 0f, w, h, paint)
                        text(canvas, "ЗВОН В ГОЛОВЕ СТИХАЕТ", w * .5f, h * .90f, 12f,
                            Color.argb((strength * 220f).toInt(), 190, 215, 220))
                        postInvalidateDelayed(45)
                    } else {
                        medicationEffectStarted = 0L
                    }
                }
                val objectiveBearing = MainActivity.nativeGetStorageBearing()
                if (objectiveBearing < 900f) {
                    panel(canvas, RectF(w * .035f, h * .055f, w * .205f, h * .205f), 150)
                    text(canvas, "КЛАДОВАЯ", w * .12f, h * .09f, 10f, Color.LTGRAY)
                    val arrowX = w * .12f
                    val arrowY = h * .145f
                    canvas.save()
                    canvas.rotate(Math.toDegrees(objectiveBearing.toDouble()).toFloat(), arrowX, arrowY)
                    val arrow = android.graphics.Path().apply {
                        moveTo(arrowX, arrowY - h * .035f)
                        lineTo(arrowX - h * .018f, arrowY + h * .018f)
                        lineTo(arrowX, arrowY + h * .008f)
                        lineTo(arrowX + h * .018f, arrowY + h * .018f)
                        close()
                    }
                    paint.color = Color.rgb(225, 205, 155)
                    canvas.drawPath(arrow, paint)
                    canvas.restore()
                }
                text(canvas, "СПАЛЬНЯ", w * .5f, h * .08f, 15f, Color.LTGRAY)
                panel(canvas, RectF(w * .34f, h * .12f, w * .66f, h * .20f), 125)
                text(canvas, hint, w * .5f, h * .17f, 14f)
                button(canvas, RectF(w * .78f, h * .43f, w * .97f, h * .57f), "ДЕЙСТВИЕ", 13f)
                paint.color = Color.argb(125, 12, 14, 18)
                canvas.drawCircle(w * .94f, h * .12f, h * .055f, paint)
                text(canvas, "≡", w * .94f, h * .14f, 25f)
                if (equipmentCollected) {
                    paint.color = Color.argb(if (flashlightOn) 225 else 125, 12, 14, 18)
                    canvas.drawCircle(w * .82f, h * .12f, h * .055f, paint)
                    text(canvas, if (flashlightOn) "●" else "◉", w * .82f, h * .14f, 22f,
                        if (flashlightOn) Color.rgb(255, 225, 155) else Color.LTGRAY)
                }
                if (inventoryOpen) {
                    panel(canvas, RectF(w * .66f, h * .22f, w * .96f, h * .78f), 235)
                    text(canvas, "КАРМАНЫ", w * .81f, h * .32f, 16f)
                    if (equipmentCollected) {
                        val itemLabels = listOf("ПИСТОЛЕТ", "ПАТРОНЫ", "ФОНАРИК",
                            if (medicationUsed) "ЛЕКАРСТВО — ПУСТО" else "ЛЕКАРСТВО", "СИГАРЕТЫ")
                        for (i in itemLabels.indices) {
                            val rowY = h * (0.405f + i * 0.055f)
                            if (selectedInventoryItem == i) {
                                paint.color = Color.argb(150, 100, 92, 75)
                                canvas.drawRoundRect(RectF(w * .69f, rowY - h * .027f,
                                    w * .93f, rowY + h * .018f), 7f, 7f, paint)
                            }
                            text(canvas, itemLabels[i], w * .81f, rowY, 12f,
                                if (selectedInventoryItem == i) Color.WHITE else Color.LTGRAY)
                        }
                        button(canvas, RectF(w * .70f, h * .69f, w * .92f, h * .755f), "ИСПОЛЬЗОВАТЬ", 11f)
                    } else {
                        text(canvas, "Пока пусто", w * .81f, h * .44f, 14f, Color.LTGRAY)
                        text(canvas, "Предметы появятся", w * .81f, h * .50f, 12f, Color.LTGRAY)
                        text(canvas, "здесь после подбора.", w * .81f, h * .55f, 12f, Color.LTGRAY)
                    }
                    text(canvas, "КОСНИТЕСЬ ≡, ЧТОБЫ ЗАКРЫТЬ", w * .81f, h * .765f, 8f, Color.GRAY)
                }
                paint.color = Color.argb(65, 230, 230, 240)
                paint.style = Paint.Style.STROKE
                paint.strokeWidth = 3f
                canvas.drawCircle(w * .13f, h * .78f, h * .13f, paint)
                canvas.drawCircle(w * .13f + moveX * h * .07f, h * .78f - moveY * h * .07f, h * .045f, paint)
                canvas.drawCircle(w * .88f, h * .72f, h * .08f, paint)
                paint.style = Paint.Style.FILL
                text(canvas, "ОСМОТРЕТЬСЯ", w * .88f, h * .86f, 10f, Color.LTGRAY)
                val monsterState = MainActivity.nativeGetRedCactusState()
                when (monsterState) {
                    1 -> {
                        val pulse = (kotlin.math.sin(System.currentTimeMillis() / 175.0) * .5 + .5).toFloat()
                        paint.color = Color.argb((12 + pulse * 22).toInt(), 90, 0, 5)
                        canvas.drawRect(0f, 0f, w, h, paint)
                        text(canvas, "ГДЕ-ТО РЯДОМ СЛЫШНЫ ШАГИ", w * .5f, h * .94f, 13f,
                            Color.rgb(205, 165, 155))
                        postInvalidateDelayed(85)
                    }
                    2 -> {
                        val pulse = (kotlin.math.sin(System.currentTimeMillis() / 95.0) * .5 + .5).toFloat()
                        paint.color = Color.argb((24 + pulse * 42).toInt(), 120, 0, 8)
                        canvas.drawRect(0f, 0f, w, h, paint)
                        text(canvas, "НЕ ДВИГАЙСЯ", w * .5f, h * .40f, 24f, Color.rgb(235, 70, 65))
                        text(canvas, "НЕ СМОТРИ ЕМУ В ГЛАЗА", w * .5f, h * .47f, 16f, Color.WHITE)
                        postInvalidateDelayed(65)
                    }
                    3 -> {
                        paint.color = Color.argb(95, 205, 210, 220)
                        for (i in 0..8) {
                            val y = ((i * 97L + System.currentTimeMillis() / 8L) % h.toLong()).toFloat()
                            canvas.drawRect(0f, y, w, y + h * .012f, paint)
                        }
                        text(canvas, "СИГНАЛ СОРВАЛСЯ", w * .5f, h * .30f, 18f, Color.WHITE)
                        postInvalidateDelayed(75)
                    }
                    4 -> {
                        monsterDeathStarted = System.currentTimeMillis()
                        stage = Stage.MONSTER_DEATH
                        MainActivity.nativeSetPlayerInput(0f, 0f, 0f, 0f)
                        postInvalidateDelayed(35)
                    }
                    5 -> postInvalidateDelayed(110)
                }
            }
            Stage.MONSTER_DEATH -> {
                val elapsed = System.currentTimeMillis() - monsterDeathStarted
                paint.color = Color.BLACK
                canvas.drawRect(0f, 0f, w, h, paint)
                if (elapsed < 5200L) {
                    // A cramped death-room tableau: bed, wardrobe and a corridor with a tall silhouette.
                    paint.color = Color.rgb(19, 20, 23)
                    canvas.drawRect(w * .08f, h * .10f, w * .92f, h * .76f, paint)
                    paint.color = Color.rgb(30, 30, 32)
                    val corridor = android.graphics.Path().apply {
                        moveTo(w * .34f, h * .20f); lineTo(w * .66f, h * .20f)
                        lineTo(w * .84f, h * .77f); lineTo(w * .16f, h * .77f); close()
                    }
                    canvas.drawPath(corridor, paint)
                    paint.color = Color.rgb(8, 9, 12)
                    canvas.drawRect(w * .40f, h * .20f, w * .60f, h * .69f, paint)
                    paint.color = Color.rgb(42, 38, 35)
                    canvas.drawRoundRect(RectF(w * .10f, h * .58f, w * .34f, h * .79f), 8f, 8f, paint)
                    canvas.drawRect(w * .70f, h * .18f, w * .88f, h * .72f, paint)
                    val lightStrength = if (elapsed < 3100L) 1f else
                        (1f - (elapsed - 3100L) / 1900f).coerceIn(0f, 1f)
                    if (lightStrength > 0f) {
                        paint.color = Color.argb((45f * lightStrength).toInt(), 220, 220, 190)
                        val beam = android.graphics.Path().apply {
                            moveTo(w * .46f, h); lineTo(w * .54f, h)
                            lineTo(w * .63f, h * .23f); lineTo(w * .37f, h * .23f); close()
                        }
                        canvas.drawPath(beam, paint)
                        paint.color = Color.argb((210f * lightStrength).toInt(), 5, 6, 8)
                        canvas.drawOval(RectF(w * .477f, h * .29f, w * .523f, h * .43f), paint)
                        canvas.drawRoundRect(RectF(w * .455f, h * .40f, w * .545f, h * .68f), 18f, 18f, paint)
                        canvas.drawRect(w * .465f, h * .62f, w * .485f, h * .78f, paint)
                        canvas.drawRect(w * .515f, h * .62f, w * .535f, h * .78f, paint)
                    }
                    text(canvas, "ТЫ НЕ ОДИН В ЭТОЙ КОМНАТЕ", w * .5f, h * .91f, 13f, Color.LTGRAY)
                } else if (elapsed < 6800L) {
                    paint.color = Color.argb(210, 4, 0, 3)
                    canvas.drawRect(0f, 0f, w, h, paint)
                    text(canvas, "НЕ СМОТРИ", w * .5f, h * .48f, 28f, Color.rgb(175, 35, 40))
                    text(canvas, "03:33", w * .5f, h * .56f, 17f, Color.GRAY)
                } else {
                    MainActivity.nativeResetGame()
                    equipmentCollected = false
                    flashlightOn = false
                    medicationUsed = false
                    selectedInventoryItem = -1
                    inventoryOpen = false
                    medicationEffectStarted = 0L
                    panicStarted = 0L
                    hint = "Пора идти на кухню."
                    stage = Stage.MENU
                }
                postInvalidateDelayed(45)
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
                    } else if (event.actionMasked == MotionEvent.ACTION_DOWN && inventoryOpen &&
                        x >= w * .68f && x <= w * .94f && y >= h * .37f && y <= h * .67f) {
                        selectedInventoryItem = ((y / h - .377f) / .055f).toInt().coerceIn(0, 4)
                        hint = "Выбран предмет: " + listOf("пистолет", "патроны", "фонарик", "лекарство", "сигареты")[selectedInventoryItem]
                    } else if (event.actionMasked == MotionEvent.ACTION_DOWN && inventoryOpen &&
                        x >= w * .68f && x <= w * .94f && y >= h * .68f && y <= h * .77f) {
                        if (selectedInventoryItem == 3) {
                            when (MainActivity.nativeUseMedication()) {
                                15 -> {
                                    medicationUsed = true
                                    medicationEffectStarted = System.currentTimeMillis()
                                    selectedInventoryItem = -1
                                    hint = "Вы приняли препарат. Звон в голове стал тише."
                                    postInvalidateDelayed(45)
                                }
                                16 -> hint = "Вы уже приняли это лекарство."
                                18 -> hint = "Сначала восстановите электричество в кладовой."
                                else -> hint = "Лекарства нет в инвентаре."
                            }
                        } else {
                            hint = "Выберите лекарство, чтобы использовать его."
                        }
                    } else if (event.actionMasked == MotionEvent.ACTION_DOWN &&
                        x >= w * .75f && x <= w * .88f && y < h * .22f) {
                        when (MainActivity.nativeToggleFlashlight()) {
                            10 -> { flashlightOn = true; hint = "Фонарик включён." }
                            11 -> { flashlightOn = false; hint = "Фонарик выключен." }
                            else -> hint = "Сначала найдите фонарик в тумбочке."
                        }
                    } else if (event.actionMasked == MotionEvent.ACTION_DOWN &&
                        x > w * .76f && y >= h * .40f && y <= h * .60f) {
                        val action = MainActivity.nativeInteract()
                        if (action == 5) {
                            stage = Stage.MIRROR_EVENT
                            mirrorEventStarted = System.currentTimeMillis()
                            postInvalidateDelayed(45)
                        } else {
                            hint = when (action) {
                                1 -> "Коридорный свет загорелся."
                                2 -> "Из крана потекла вода."
                                3 -> "Вы закрыли кран."
                                4 -> "Свет в коридоре погас."
                                6 -> "Отражение снова исчезло."
                                7 -> "Вы открыли тумбочку. Внутри лежат необходимые вещи."
                                8 -> "Вы закрыли тумбочку."
                                9 -> {
                                    equipmentCollected = true
                                    sicknessStarted = System.currentTimeMillis()
                                    stage = Stage.SICKNESS
                                    "Вы забрали вещи. Внезапно вам становится плохо…"
                                }
                                13 -> "Электричество вернулось. Теперь откройте инвентарь и используйте лекарство."
                                14 -> "Электричество уже работает."
                                else -> "Рядом нет предмета, с которым можно взаимодействовать."
                            }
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
                        Stage.MIRROR_EVENT -> if (System.currentTimeMillis() - mirrorEventStarted >= 2800L) {
                            MainActivity.nativeEscapeMirror()
                            stage = Stage.BEDROOM
                            panicStarted = System.currentTimeMillis()
                            hint = "Дверь ванной захлопнулась. Не оборачивайтесь. Осмотритесь в спальне."
                        }
                        Stage.SICKNESS, Stage.BLACKOUT, Stage.SECOND_WAKE, Stage.MONSTER_DEATH -> Unit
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
