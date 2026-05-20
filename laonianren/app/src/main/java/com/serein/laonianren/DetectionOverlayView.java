package com.serein.laonianren;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.View;

public class DetectionOverlayView extends View {
    private final Paint boxPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint labelPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private DetectionResult result;
    private int bitmapWidth;
    private int bitmapHeight;

    public DetectionOverlayView(Context context) {
        super(context);
        init();
    }

    public DetectionOverlayView(Context context, AttributeSet attrs) {
        super(context, attrs);
        init();
    }

    private void init() {
        boxPaint.setColor(Color.rgb(245, 158, 11));
        boxPaint.setStyle(Paint.Style.STROKE);
        boxPaint.setStrokeWidth(5f);

        textPaint.setColor(Color.WHITE);
        textPaint.setTextSize(36f);
        textPaint.setFakeBoldText(true);

        labelPaint.setColor(Color.argb(220, 17, 24, 39));
        labelPaint.setStyle(Paint.Style.FILL);
    }

    public void setDetection(DetectionResult result, int bitmapWidth, int bitmapHeight) {
        this.result = result;
        this.bitmapWidth = bitmapWidth;
        this.bitmapHeight = bitmapHeight;
        invalidate();
    }

    public void clear() {
        this.result = null;
        this.bitmapWidth = 0;
        this.bitmapHeight = 0;
        invalidate();
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);

        if (result == null || !result.detected || bitmapWidth <= 0 || bitmapHeight <= 0) {
            return;
        }

        float scale = Math.min(getWidth() / (float) bitmapWidth, getHeight() / (float) bitmapHeight);
        float displayedWidth = bitmapWidth * scale;
        float displayedHeight = bitmapHeight * scale;
        float offsetX = (getWidth() - displayedWidth) / 2f;
        float offsetY = (getHeight() - displayedHeight) / 2f;

        RectF box = new RectF(
                offsetX + result.x * scale,
                offsetY + result.y * scale,
                offsetX + (result.x + result.width) * scale,
                offsetY + (result.y + result.height) * scale);

        canvas.drawRect(box, boxPaint);

        String label = result.statusCn + " " + String.format("%.2f", result.score);
        float textWidth = textPaint.measureText(label);
        float labelLeft = Math.max(0f, box.left);
        float labelTop = Math.max(0f, box.top - 48f);
        RectF labelBackground = new RectF(labelLeft, labelTop, labelLeft + textWidth + 24f, labelTop + 44f);
        canvas.drawRoundRect(labelBackground, 6f, 6f, labelPaint);
        canvas.drawText(label, labelLeft + 12f, labelTop + 32f, textPaint);
    }
}