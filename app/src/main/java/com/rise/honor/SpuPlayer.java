package com.rise.honor;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
public class SpuPlayer {
    private AudioTrack track;
    private Thread thread;
    private volatile boolean running = false;
    private MainActivity activity;
    public SpuPlayer(MainActivity activity) {
        this.activity = activity;
    }
    public void start() {
        if (running) return;
        int minBuf = AudioTrack.getMinBufferSize(44100, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
        track = new AudioTrack.Builder()
                .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
                .setAudioFormat(new AudioFormat.Builder().setSampleRate(44100).setEncoding(AudioFormat.ENCODING_PCM_16BIT).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
                .setBufferSizeInBytes(Math.max(minBuf, 44100 * 2))
                .setTransferMode(AudioTrack.MODE_STREAM)
                .build();
        track.play();
        running = true;
        thread = new Thread(new Runnable() {
            @Override
            public void run() {
                while (running) {
                    try {
                        short[] samples = activity.nativeGetAudioSamples(4096);
                        if (samples != null && samples.length > 0 && track != null) {
                            track.write(samples, 0, samples.length);
                        } else {
                            Thread.sleep(20);
                        }
                    } catch (Throwable ignored) {
                        try { Thread.sleep(20); } catch (Throwable ignored2) {}
                    }
                }
            }
        });
        thread.start();
    }
    public void stop() {
        running = false;
        if (thread != null) {
            try { thread.join(500); } catch (Throwable ignored) {}
            thread = null;
        }
        if (track != null) {
            try { track.stop(); track.release(); } catch (Throwable ignored) {}
            track = null;
        }
    }
}
