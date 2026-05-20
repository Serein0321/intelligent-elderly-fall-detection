package com.serein.laonianren;

public class DetectionResult {
    public final boolean detected;
    public final String label;
    public final String statusCn;
    public final float score;
    public final int x;
    public final int y;
    public final int width;
    public final int height;
    public final String message;

    public DetectionResult(boolean detected, String label, String statusCn, float score,
                           int x, int y, int width, int height, String message) {
        this.detected = detected;
        this.label = label == null ? "" : label;
        this.statusCn = statusCn == null ? "" : statusCn;
        this.score = score;
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
        this.message = message == null ? "" : message;
    }

    public static DetectionResult none(String message) {
        return new DetectionResult(false, "", "未检测到", 0f, 0, 0, 0, 0, message);
    }

    public static DetectionResult error(String message) {
        return new DetectionResult(false, "error", "推理失败", 0f, 0, 0, 0, 0, message);
    }

    public String displayText() {
        if (!detected) {
            return message.isEmpty() ? statusCn : statusCn + ": " + message;
        }

        return statusCn + " (" + label + ") score=" + String.format("%.3f", score)
                + " x=" + x + " y=" + y + " w=" + width + " h=" + height;
    }
}