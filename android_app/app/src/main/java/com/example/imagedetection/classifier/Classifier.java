package com.example.imagedetection.classifier;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Color;
import org.tensorflow.lite.support.image.TensorImage;
import org.tensorflow.lite.task.vision.detector.Detection;
import org.tensorflow.lite.task.vision.detector.ObjectDetector;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.List;

public class Classifier {

    private ObjectDetector objectDetector;

    public Classifier(Context context) {
        try {
            objectDetector = ObjectDetector.createFromFileAndOptions(
                context,
                "tflite_learn_987251_10.tflite",
                ObjectDetector.ObjectDetectorOptions.builder()
                    .setMaxResults(10)
                    .setScoreThreshold(0.5f)
                    .build()
            );
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    public ClassifierResult classify(Bitmap bitmap) {
        if (objectDetector == null) {
            return new ClassifierResult(new ArrayList<>());
        }

        // 调整图像大小为 96x96
        Bitmap resizedBitmap = Bitmap.createScaledBitmap(bitmap, 96, 96, true);
        
        // 转换为 TensorImage
        TensorImage tensorImage = TensorImage.fromBitmap(resizedBitmap);
        
        // 运行推理
        List<Detection> detections = objectDetector.detect(tensorImage);
        
        // 处理结果
        List<ClassifierResult.BoundingBox> boundingBoxes = new ArrayList<>();
        for (Detection detection : detections) {
            String label = detection.getCategories().get(0).getLabel();
            float confidence = detection.getCategories().get(0).getScore();
            
            // 获取边界框（相对于 96x96 图像）
            float x = detection.getBoundingBox().left;
            float y = detection.getBoundingBox().top;
            float width = detection.getBoundingBox().width();
            float height = detection.getBoundingBox().height();
            
            boundingBoxes.add(new ClassifierResult.BoundingBox(label, confidence, x, y, width, height));
        }
        
        return new ClassifierResult(boundingBoxes);
    }

    public void close() {
        if (objectDetector != null) {
            objectDetector.close();
        }
    }
}