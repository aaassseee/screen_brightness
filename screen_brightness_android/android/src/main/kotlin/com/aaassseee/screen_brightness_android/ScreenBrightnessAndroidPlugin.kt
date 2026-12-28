package com.aaassseee.screen_brightness_android

import android.app.Activity
import android.app.Application
import android.content.Context
import android.content.Intent
import android.database.ContentObserver
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.PowerManager
import android.provider.Settings
import android.view.View
import android.view.ViewTreeObserver
import android.view.WindowManager
import androidx.annotation.RequiresApi
import com.aaassseee.screen_brightness_android.stream_handler.ScreenBrightnessChangedStreamHandler
import io.flutter.embedding.engine.plugins.FlutterPlugin
import io.flutter.embedding.engine.plugins.activity.ActivityAware
import io.flutter.embedding.engine.plugins.activity.ActivityPluginBinding
import io.flutter.plugin.common.EventChannel
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel
import io.flutter.plugin.common.MethodChannel.MethodCallHandler
import java.lang.reflect.Field
import kotlin.math.abs
import kotlin.math.roundToInt
import androidx.core.net.toUri

/**
 * ScreenBrightnessAndroidPlugin setting screen brightness
 */
class ScreenBrightnessAndroidPlugin : FlutterPlugin, MethodCallHandler, ActivityAware {
    /**
     * The MethodChannel that will handle the communication between Flutter and native Android
     *
     * This local reference serves to register the plugin with the Flutter Engine and unregister it
     * when the Flutter Engine is detached from the Activity
     */
    private lateinit var methodChannel: MethodChannel

    private var context: Context? = null

    private var activity: Activity? = null

    private var registeredApplication: Application? = null

    private var removeWindowFocusListener: (() -> Unit)? = null

    private lateinit var systemScreenBrightnessChangedEventChannel: EventChannel

    private var systemScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler? = null

    private lateinit var applicationScreenBrightnessChangedEventChannel: EventChannel

    private var applicationScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler? = null

    private lateinit var autoBrightnessChangedEventChannel: EventChannel

    private var autoBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler? = null

    private val contextObserver: ContentObserver = object : ContentObserver(Handler(Looper.getMainLooper())) {
        override fun onChange(selfChange: Boolean) {
            super.onChange(selfChange)
            context?.let { syncSystemBrightness(it) }
        }
    }

    /**
     * Keeps [autoBrightnessChangedEventChannel] in sync when the automatic
     * brightness mode is changed outside of this plugin, e.g. from the quick
     * settings tile or the system settings.
     */
    private val autoBrightnessObserver: ContentObserver = object : ContentObserver(Handler(Looper.getMainLooper())) {
        override fun onChange(selfChange: Boolean) {
            super.onChange(selfChange)
            context?.let {
                syncAutoBrightness(it)
                syncSystemBrightness(it)
            }
        }
    }

    /**
     * Re-syncs system brightness and auto-brightness when the activity returns
     * to the foreground, because Android 11+ (e.g. Cached App Freezer) may defer
     * or drop [ContentObserver] callbacks while the app is backgrounded.
     */
    private val activityLifecycleCallbacks = object : Application.ActivityLifecycleCallbacks {
        override fun onActivityCreated(activity: Activity, savedInstanceState: Bundle?) {}

        override fun onActivityStarted(activity: Activity) {}

        override fun onActivityResumed(activity: Activity) {
            if (activity === this@ScreenBrightnessAndroidPlugin.activity) {
                attachWindowFocusListenerIfReady(activity)
                syncExternalSettings()
            }
        }

        override fun onActivityPaused(activity: Activity) {}

        override fun onActivityStopped(activity: Activity) {}

        override fun onActivitySaveInstanceState(activity: Activity, outState: Bundle) {}

        override fun onActivityDestroyed(activity: Activity) {}
    }

    /**
     * The value which will be init when this plugin is attached to the Flutter engine
     *
     * This value refer to the maximum brightness value.
     *
     * By system default the value should be 255.0f, however it vary in some OS, e.g. Miui.
     * Should not be changed in the future
     */
    private var maximumScreenBrightness: Float = 255.0f

    /**
     * The value which will be init when this plugin is attached to the Flutter engine
     *
     * This value refer to the brightness value between 0 and 1 when the application initialized.
     */
    private var systemScreenBrightness: Float? = null

    /**
     * The value which will be set when user called [handleSetApplicationScreenBrightnessMethodCall]
     * or [handleResetApplicationScreenBrightnessMethodCall]
     *
     * This value refer to the brightness value between 0 and 1 when user called [handleSetApplicationScreenBrightnessMethodCall].
     */
    private var applicationScreenBrightness: Float? = null

    private var isAutoReset: Boolean = true

    private var isAnimate: Boolean = true

    private var lastAutoBrightness: Boolean? = null

    override fun onAttachedToEngine(flutterPluginBinding: FlutterPlugin.FlutterPluginBinding) {
        methodChannel = MethodChannel(
            flutterPluginBinding.binaryMessenger, "github.com/aaassseee/screen_brightness"
        )
        methodChannel.setMethodCallHandler(this)

        systemScreenBrightnessChangedEventChannel = EventChannel(
            flutterPluginBinding.binaryMessenger, "github.com/aaassseee/screen_brightness/system_brightness_changed"
        )

        applicationScreenBrightnessChangedEventChannel = EventChannel(
            flutterPluginBinding.binaryMessenger,
            "github.com/aaassseee/screen_brightness/application_brightness_changed"
        )

        autoBrightnessChangedEventChannel = EventChannel(
            flutterPluginBinding.binaryMessenger,
            "github.com/aaassseee/screen_brightness/auto_brightness_changed"
        )

        maximumScreenBrightness = getScreenMaximumBrightness(flutterPluginBinding.applicationContext)
        systemScreenBrightness = readSystemScreenBrightness(flutterPluginBinding.applicationContext)

        context = flutterPluginBinding.applicationContext
        lastAutoBrightness = getAutoBrightness(flutterPluginBinding.applicationContext)
        flutterPluginBinding.applicationContext.contentResolver.registerContentObserver(
            Settings.System.getUriFor(Settings.System.SCREEN_BRIGHTNESS),
            true,
            contextObserver,
        )
        // Auto brightness is toggled from the system settings or the quick
        // settings tile, so the setting has to be observed on its own.
        flutterPluginBinding.applicationContext.contentResolver.registerContentObserver(
            Settings.System.getUriFor(Settings.System.SCREEN_BRIGHTNESS_MODE),
            true,
            autoBrightnessObserver,
        )
        systemScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler(null)
        systemScreenBrightnessChangedEventChannel.setStreamHandler(systemScreenBrightnessChangedStreamHandler)

        applicationScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler(null)
        applicationScreenBrightnessChangedEventChannel.setStreamHandler(applicationScreenBrightnessChangedStreamHandler)

        autoBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler(null)
        autoBrightnessChangedEventChannel.setStreamHandler(autoBrightnessChangedStreamHandler)
    }

    override fun onAttachedToActivity(binding: ActivityPluginBinding) {
        attachToActivity(binding)
    }

    override fun onMethodCall(call: MethodCall, result: MethodChannel.Result) {
        when (call.method) {
            "getSystemScreenBrightness" -> handleGetSystemScreenBrightnessMethodCall(result)
            "setSystemScreenBrightness" -> handleSetSystemScreenBrightnessMethodCall(call, result)
            "getApplicationScreenBrightness" -> handleGetApplicationScreenBrightnessMethodCall(result)
            "setApplicationScreenBrightness" -> handleSetApplicationScreenBrightnessMethodCall(call, result)
            "resetApplicationScreenBrightness" -> handleResetApplicationScreenBrightnessMethodCall(result)
            "hasApplicationScreenBrightnessChanged" -> handleHasApplicationScreenBrightnessChangedMethodCall(result)
            "isAutoReset" -> handleIsAutoResetMethodCall(result)
            "setAutoReset" -> handleSetAutoResetMethodCall(call, result)
            "isAutoBrightness" -> handleIsAutoBrightnessMethodCall(result)
            "setAutoBrightness" -> handleSetAutoBrightnessMethodCall(call, result)
            "isAnimate" -> handleIsAnimateMethodCall(result)
            "setAnimate" -> handleSetAnimateMethodCall(call, result)
            "canChangeSystemBrightness" -> handleCanChangeSystemBrightness(result)
            else -> result.notImplemented()
        }
    }

    private fun handleGetSystemScreenBrightnessMethodCall(result: MethodChannel.Result) {
        val current = context?.let { readSystemScreenBrightness(it) } ?: systemScreenBrightness
        if (current == null) {
            result.error("-11", "Could not found system screen brightness value", null)
            return
        }
        if (systemScreenBrightness == null) {
            systemScreenBrightness = current
        }
        result.success(current)
    }

    private fun handleSetSystemScreenBrightnessMethodCall(
        call: MethodCall, result: MethodChannel.Result
    ) {
        val context = context
        if (context == null) {
            result.error("-10", "Unexpected error on activity binding", null)
            return
        }

        val brightness: Float? = (call.argument("brightness") as? Double)?.toFloat()
        if (brightness == null || brightness.isNaN()) {
            result.error("-2", "Unexpected error on null brightness", null)
            return
        }

        val clampedBrightness = clampBrightness(brightness)
        val targetInt = (maximumScreenBrightness * clampedBrightness)
            .roundToInt()
            .coerceIn(0, maximumScreenBrightness.toInt())
        val isSet = setSystemScreenBrightness(context, targetInt)
        if (!isSet) {
            result.error("-1", "Unable to change system screen brightness", null)
            return
        }

        val appliedBrightness = clampBrightness(targetInt / maximumScreenBrightness)
        systemScreenBrightness = appliedBrightness
        handleSystemScreenBrightnessChanged(appliedBrightness)
        if (applicationScreenBrightness == null) {
            handleApplicationScreenBrightnessChanged(appliedBrightness)
        }
        result.success(null)
    }

    private fun handleSystemScreenBrightnessChanged(brightness: Float) {
        systemScreenBrightnessChangedStreamHandler?.addScreenBrightnessToEventSink(brightness.toDouble())
    }

    private fun handleGetApplicationScreenBrightnessMethodCall(result: MethodChannel.Result) {
        val activity = activity
        if (activity == null) {
            result.error("-10", "Unexpected error on activity binding", null)
            return
        }

        val layoutParams: WindowManager.LayoutParams = activity.window.attributes
        val windowBrightness = layoutParams.screenBrightness
        if (!windowBrightness.isNaN() && windowBrightness >= 0f) {
            result.success(clampBrightness(windowBrightness))
            return
        }

        try {
            result.success(getSystemScreenBrightness(activity.applicationContext))
        } catch (e: Settings.SettingNotFoundException) {
            e.printStackTrace()
            result.error("-11", "Could not found application screen brightness", null)
        }
    }

    private fun handleSetApplicationScreenBrightnessMethodCall(
        call: MethodCall, result: MethodChannel.Result
    ) {
        if (activity == null) {
            result.error("-10", "Unexpected error on activity binding", null)
            return
        }

        val brightness: Float? = (call.argument("brightness") as? Double)?.toFloat()
        if (brightness == null || brightness.isNaN()) {
            result.error("-2", "Unexpected error on null brightness", null)
            return
        }

        val clampedBrightness = clampBrightness(brightness)
        val isSet = setWindowsAttributesBrightness(clampedBrightness)
        if (!isSet) {
            result.error("-1", "Unable to change application screen brightness", null)
            return
        }

        applicationScreenBrightness = clampedBrightness
        handleApplicationScreenBrightnessChanged(clampedBrightness)
        result.success(null)
    }

    private fun handleResetApplicationScreenBrightnessMethodCall(result: MethodChannel.Result) {
        val act = activity
        if (act == null) {
            result.error("-10", "Unexpected error on activity binding", null)
            return
        }

        if (applicationScreenBrightness != null) {
            val isSet = setWindowsAttributesBrightness(WindowManager.LayoutParams.BRIGHTNESS_OVERRIDE_NONE)
            if (!isSet) {
                result.error("-1", "Unable to reset application screen brightness", null)
                return
            }
            applicationScreenBrightness = null
        }

        val currentBrightness = readSystemScreenBrightness(act.applicationContext) ?: systemScreenBrightness
        if (currentBrightness != null) {
            if (systemScreenBrightness == null) {
                systemScreenBrightness = currentBrightness
            }
            handleApplicationScreenBrightnessChanged(currentBrightness)
        }
        result.success(null)
    }

    private fun handleApplicationScreenBrightnessChanged(brightness: Float) {
        applicationScreenBrightnessChangedStreamHandler?.addScreenBrightnessToEventSink(brightness.toDouble())
    }

    private fun handleHasApplicationScreenBrightnessChangedMethodCall(result: MethodChannel.Result) {
        result.success(applicationScreenBrightness != null)
    }

    private fun handleIsAutoResetMethodCall(result: MethodChannel.Result) {
        result.success(isAutoReset)
    }

    private fun handleSetAutoResetMethodCall(call: MethodCall, result: MethodChannel.Result) {
        val isAutoReset: Boolean? = call.argument("isAutoReset") as? Boolean
        if (isAutoReset == null) {
            result.error("-2", "Unexpected error on null isAutoReset", null)
            return
        }

        this.isAutoReset = isAutoReset
        result.success(null)
    }

    private fun handleIsAutoBrightnessMethodCall(result: MethodChannel.Result) {
        val ctx = context
        if (ctx == null) {
            result.error("-10", "Unexpected error on activity binding", null)
            return
        }
        // null means the setting is not available on this device, report it as
        // unknown instead of failing the whole call.
        result.success(getAutoBrightness(ctx))
    }

    private fun getAutoBrightness(context: Context): Boolean? {
        return try {
            Settings.System.getInt(
                context.contentResolver, Settings.System.SCREEN_BRIGHTNESS_MODE
            ) == Settings.System.SCREEN_BRIGHTNESS_MODE_AUTOMATIC
        } catch (_: Settings.SettingNotFoundException) {
            null
        }
    }

    private fun handleSetAutoBrightnessMethodCall(call: MethodCall, result: MethodChannel.Result) {
        val ctx = context
        if (ctx == null) {
            result.error("-10", "Unexpected error on activity binding", null)
            return
        }

        val isAuto: Boolean? = call.argument("isAutoBrightness") as? Boolean
        if (isAuto == null) {
            result.error("-2", "Unexpected error on null isAutoBrightness", null)
            return
        }

        if (!canWriteSystemSetting(ctx)) {
            requestWriteSettingsPermission(ctx)
            result.error("-1", "Unable to change auto brightness mode", null)
            return
        }
        val mode = if (isAuto) Settings.System.SCREEN_BRIGHTNESS_MODE_AUTOMATIC else Settings.System.SCREEN_BRIGHTNESS_MODE_MANUAL
        val isSet = try {
            Settings.System.putInt(ctx.contentResolver, Settings.System.SCREEN_BRIGHTNESS_MODE, mode)
        } catch (_: SecurityException) {
            false
        }
        if (!isSet) {
            result.error("-1", "Unable to change auto brightness mode", null)
            return
        }
        result.success(null)
    }

    private fun handleIsAnimateMethodCall(result: MethodChannel.Result) {
        result.success(isAnimate)
    }

    private fun handleSetAnimateMethodCall(call: MethodCall, result: MethodChannel.Result) {
        val isAnimate: Boolean? = call.argument("isAnimate") as? Boolean
        if (isAnimate == null) {
            result.error("-2", "Unexpected error on null isAnimate", null)
            return
        }

        this.isAnimate = isAnimate
        result.success(null)
    }

    private fun handleCanChangeSystemBrightness(result: MethodChannel.Result) {
        val context = context
        if (context == null) {
            result.error("-10", "Unexpected error on activity binding", null)
            return
        }

        result.success(canWriteSystemSetting(context))
    }

    override fun onDetachedFromActivityForConfigChanges() {
        detachFromActivity()
    }

    override fun onReattachedToActivityForConfigChanges(binding: ActivityPluginBinding) {
        attachToActivity(binding)
    }

    override fun onDetachedFromActivity() {
        detachFromActivity()
    }

    override fun onDetachedFromEngine(binding: FlutterPlugin.FlutterPluginBinding) {
        detachFromActivity()
        context?.contentResolver?.unregisterContentObserver(contextObserver)
        context?.contentResolver?.unregisterContentObserver(autoBrightnessObserver)
        context = null
        systemScreenBrightness = null
        lastAutoBrightness = null
        methodChannel.setMethodCallHandler(null)
        systemScreenBrightnessChangedEventChannel.setStreamHandler(null)
        systemScreenBrightnessChangedStreamHandler = null
        applicationScreenBrightnessChangedEventChannel.setStreamHandler(null)
        applicationScreenBrightnessChangedStreamHandler = null
        autoBrightnessChangedEventChannel.setStreamHandler(null)
        autoBrightnessChangedStreamHandler = null
    }

    private fun attachToActivity(binding: ActivityPluginBinding) {
        detachFromActivity()
        val act = binding.activity
        activity = act
        act.application?.let { app ->
            app.registerActivityLifecycleCallbacks(activityLifecycleCallbacks)
            registeredApplication = app
        }
        attachWindowFocusListenerIfReady(act)
        applicationScreenBrightness?.let { setWindowsAttributesBrightness(it) }
        syncExternalSettings()
    }

    private fun detachFromActivity() {
        removeWindowFocusListener?.invoke()
        removeWindowFocusListener = null
        registeredApplication?.unregisterActivityLifecycleCallbacks(activityLifecycleCallbacks)
        registeredApplication = null
        activity = null
    }

    private fun attachWindowFocusListenerIfReady(act: Activity) {
        if (removeWindowFocusListener != null) {
            return
        }
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.JELLY_BEAN_MR2) {
            return
        }
        // Use peekDecorView() so we never install the decor view prematurely during Activity.onCreate.
        val decorView = act.window?.peekDecorView() ?: return
        removeWindowFocusListener = attachWindowFocusListener(decorView)
    }

    @RequiresApi(Build.VERSION_CODES.JELLY_BEAN_MR2)
    private fun attachWindowFocusListener(decorView: View): (() -> Unit)? {
        val observer = decorView.viewTreeObserver
        if (!observer.isAlive) {
            return null
        }
        val listener = ViewTreeObserver.OnWindowFocusChangeListener { hasFocus ->
            if (hasFocus) {
                syncExternalSettings()
            }
        }
        observer.addOnWindowFocusChangeListener(listener)
        return {
            val currentObserver = decorView.viewTreeObserver
            if (currentObserver.isAlive) {
                currentObserver.removeOnWindowFocusChangeListener(listener)
            }
        }
    }

    private fun syncExternalSettings() {
        val ctx = context ?: return
        syncSystemBrightness(ctx)
        syncAutoBrightness(ctx)
    }

    private fun syncSystemBrightness(context: Context) {
        val newBrightness = readSystemScreenBrightness(context) ?: return
        val previousBrightness = systemScreenBrightness
        if (previousBrightness != null && abs(newBrightness - previousBrightness) < 1e-4f) {
            return
        }
        systemScreenBrightness = newBrightness
        handleSystemScreenBrightnessChanged(newBrightness)
        if (applicationScreenBrightness == null) {
            handleApplicationScreenBrightnessChanged(newBrightness)
        }
    }

    private fun syncAutoBrightness(context: Context) {
        val isAutoBrightness = getAutoBrightness(context) ?: return
        if (lastAutoBrightness == isAutoBrightness) {
            return
        }
        lastAutoBrightness = isAutoBrightness
        autoBrightnessChangedStreamHandler?.addAutoBrightnessToEventSink(isAutoBrightness)
    }

    private fun readSystemScreenBrightness(context: Context): Float? {
        return try {
            getSystemScreenBrightness(context)
        } catch (_: Settings.SettingNotFoundException) {
            null
        }
    }

    private fun getSystemScreenBrightness(context: Context): Float {
        return clampBrightness(
            Settings.System.getInt(
                context.contentResolver, Settings.System.SCREEN_BRIGHTNESS
            ) / maximumScreenBrightness
        )
    }

    private fun setSystemScreenBrightness(context: Context, brightnessValue: Int): Boolean {
        if (!canWriteSystemSetting(context)) {
            requestWriteSettingsPermission(context)
            return false
        }

        return try {
            Settings.System.putInt(
                context.contentResolver, Settings.System.SCREEN_BRIGHTNESS, brightnessValue
            )
        } catch (_: SecurityException) {
            false
        }
    }

    private fun requestWriteSettingsPermission(context: Context) {
        try {
            Intent(
                Settings.ACTION_MANAGE_WRITE_SETTINGS, "package:${context.packageName}".toUri()
            ).let {
                it.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                context.startActivity(it)
            }
        } catch (_: Exception) {
            // Some Android form factors (TV, Wear, Automotive, ChromeOS) have no
            // handler activity for ACTION_MANAGE_WRITE_SETTINGS.
        }
    }

    private fun getScreenMaximumBrightness(context: Context): Float {
        try {
            val resId = context.resources.getIdentifier(
                "config_screenBrightnessSettingMaximum", "integer", "android"
            )
            if (resId != 0) {
                val max = context.resources.getInteger(resId)
                if (max > 0) {
                    return max.toFloat()
                }
            }
        } catch (_: Exception) {
            // Fall through to PowerManager reflection / default 255.
        }

        try {
            val powerManager: PowerManager =
                context.getSystemService(Context.POWER_SERVICE) as PowerManager? ?: throw ClassNotFoundException()
            val fields: Array<Field> = powerManager.javaClass.declaredFields
            for (field in fields) {
                if (field.name.equals("BRIGHTNESS_ON")) {
                    field.isAccessible = true
                    val max = (field[powerManager] as Int).toFloat()
                    if (max > 0f) {
                        return max
                    }
                }
            }

            return 255.0f
        } catch (_: Exception) {
            return 255.0f
        }
    }

    private fun setWindowsAttributesBrightness(brightness: Float): Boolean {
        val act = activity ?: return false
        return try {
            val layoutParams: WindowManager.LayoutParams = act.window.attributes
            layoutParams.screenBrightness = brightness
            act.window.attributes = layoutParams
            true
        } catch (_: Exception) {
            false
        }
    }

    private fun clampBrightness(brightness: Float): Float {
        return brightness.coerceIn(0f, 1f)
    }

    private fun canWriteSystemSetting(context: Context): Boolean {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            Settings.System.canWrite(context)
        } else {
            true
        }
    }
}
