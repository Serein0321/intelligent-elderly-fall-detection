package com.example.imagedetection.classifier;

import java.util.List;

public class ClassifierResult {
    
    private final List<BoundingBox> boundingBoxes;

    public ClassifierResult(List<BoundingBox> boundingBoxes) {
        this.boundingBoxes = boundingBoxes;
    }

    public List<BoundingBox> getBoundingBoxes() {
        return boundingBoxes;
    }

    public static class BoundingBox {
        private final String label;
        private final float confidence;
        private final float x;
        private final float y;
        private final float width;
        private final float height;

        public BoundingBox(String label, float confidence, float x, float y, float width, float height) {
            this.label = label;
            this.confidence = confidence;
            this.x = x;
            this.y = y;
            this.width = width;
            this.height = height;
        }

        public String getLabel() { return label; }
        public float getConfidence() { return confidence; }
        public float getX() { return x; }
        public float getY() { return y; }
        public float getWidth() { return width; }
        public float getHeight() { return height; }
    }
}