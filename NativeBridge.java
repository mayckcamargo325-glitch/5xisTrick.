package com.lucroffz.optimizer;

import android.webkit.JavascriptInterface;
import android.util.Log;

public class NativeBridge {
    private static final String TAG = "LucroffzBridge";

    static {
        System.loadLibrary("5xis");
    }

    // --- ciclo de vida ---
    public native int     attach(String packageName);
    public native void    detach();
    public native void    start();
    public native void    stop();
    public native boolean isAttached();

    // ============================================================
    // @JavascriptInterface — mesmos nomes usados no index.html
    // ============================================================
    @JavascriptInterface
    public int jsAttach(String pkg) {
        int r = attach(pkg);
        Log.i(TAG, "attach(" + pkg + ") = " + r);
        return r;
    }

    @JavascriptInterface
    public void jsDetach() { detach(); }

    @JavascriptInterface
    public void jsStart() { start(); }

    @JavascriptInterface
    public void jsStop() { stop(); }

    @JavascriptInterface
    public boolean jsIsAttached() { return isAttached(); }

    @JavascriptInterface
    public void setAim(boolean on) { nativeSetAim(on); }

    @JavascriptInterface
    public void setPrecision(boolean on) { nativeSetPrecision(on); }

    @JavascriptInterface
    public void setStickyHead(boolean on) { nativeSetStickyHead(on); }

    @JavascriptInterface
    public void setMagnet(boolean on) { nativeSetMagnet(on); }

    @JavascriptInterface
    public void setCentralize(boolean on) { nativeSetCentralize(on); }

    @JavascriptInterface
    public void setNoRecoil(boolean on) { nativeSetNoRecoil(on); }

    @JavascriptInterface
    public void setBone(int b) { nativeSetBone(b); }

    @JavascriptInterface
    public void setFov(float f) { nativeSetFov(f); }

    @JavascriptInterface
    public void setSmooth(float s) { nativeSetSmooth(s); }

    @JavascriptInterface
    public void setMagnetStrength(float s) { nativeSetMagnetStrength(s); }

    @JavascriptInterface
    public void setSpeed(float mult) { nativeSetSpeed(mult); }

    @JavascriptInterface
    public void setEnemySlow(float sec) { nativeSetEnemySlow(sec); }

    @JavascriptInterface
    public void applySensitivity(String name) { nativeApplySensitivity(name); }

    @JavascriptInterface
    public void pushConfig(String json) { nativePushConfig(json); }

    @JavascriptInterface
    public String getVersion() { return nativeGetVersion(); }

    // ============================================================
    // Implementações nativas com nomes internos
    // ============================================================
    private native void   nativeSetAim(boolean on);
    private native void   nativeSetPrecision(boolean on);
    private native void   nativeSetStickyHead(boolean on);
    private native void   nativeSetMagnet(boolean on);
    private native void   nativeSetCentralize(boolean on);
    private native void   nativeSetNoRecoil(boolean on);
    private native void   nativeSetBone(int b);
    private native void   nativeSetFov(float f);
    private native void   nativeSetSmooth(float s);
    private native void   nativeSetMagnetStrength(float s);
    private native void   nativeSetSpeed(float mult);
    private native void   nativeSetEnemySlow(float sec);
    private native void   nativeApplySensitivity(String name);
    private native void   nativePushConfig(String json);
    private native String nativeGetVersion();
}
