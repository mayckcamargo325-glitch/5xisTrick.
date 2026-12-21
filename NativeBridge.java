package com.lucroffz.optimizer;

import android.util.Log;

public class NativeBridge {
    private static final String TAG = "LucroffzBridge";

    static {
        System.loadLibrary("5xis");
    }

    public native int  attach(String packageName);
    public native void detach();
    public native void start();
    public native void stop();
    public native boolean isAttached();

    public native void setAim(boolean on);
    public native void setPrecision(boolean on);
    public native void setStickyHead(boolean on);
    public native void setMagnet(boolean on);
    public native void setCentralize(boolean on);
    public native void setNoRecoil(boolean on);
    public native void setBone(int boneIndex);
    public native void setFov(float fovDegrees);
    public native void setSmooth(float seconds);
    public native void setMagnetStrength(float strength);
    public native void applySensitivity(String famousName);
    public native void pushConfig(String json);
    public native String getVersion();

    @JavascriptInterface
    public int jsAttach(String pkg) { return attach(pkg); }

    @JavascriptInterface
    public void jsDetach() { detach(); }

    @JavascriptInterface
    public void jsStart() { start(); }

    @JavascriptInterface
    public void jsStop() { stop(); }

    @JavascriptInterface
    public boolean jsIsAttached() { return isAttached(); }

    @JavascriptInterface
    public void jsSetAim(boolean on) { setAim(on); }

    @JavascriptInterface
    public void jsSetBone(int b) { setBone(b); }

    @JavascriptInterface
    public void jsSetSmooth(float s) { setSmooth(s); }

    @JavascriptInterface
    public void jsSetFov(float f) { setFov(f); }

    @JavascriptInterface
    public void jsApplySensitivity(String name) { applySensitivity(name); }

    @JavascriptInterface
    public void jsPushConfig(String json) { pushConfig(json); }

    @JavascriptInterface
    public String jsGetVersion() { return getVersion(); }
}
