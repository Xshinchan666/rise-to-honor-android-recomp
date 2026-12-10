package com.rise.honor;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Rect;
import android.view.View;
public class GameView extends View {
    private Bitmap bitmap;
    private int[] pixels;
    private MainActivity activity;
    private boolean running = false;
    public GameView(Context context, MainActivity activity) {
        super(context);
        this.activity = activity;
        bitmap = Bitmap.createBitmap(640, 448, Bitmap.Config.ARGB_8888);
        pixels = new int[640 * 448];
    }
    public void start() {
        running = true;
        post(updateRunnable);
    }
    public void stop() {
        running = false;
        removeCallbacks(updateRunnable);
    }
    private final Runnable updateRunnable = new Runnable() {
        @Override
        public void run() {
            if (!running) return;
            try {
                int[] frame = activity.nativeGetFrame();
                if (frame != null && frame.length == 640 * 448) {
                    bitmap.setPixels(frame, 0, 640, 0, 0, 640, 448);
                    invalidate();
                }
            } catch (Throwable ignored) {
            }
            postDelayed(this, 100);
        }
    };
    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        if (bitmap != null) {
            canvas.drawBitmap(bitmap, null, new Rect(0, 0, getWidth(), getHeight()), null);
        }
    }
}
