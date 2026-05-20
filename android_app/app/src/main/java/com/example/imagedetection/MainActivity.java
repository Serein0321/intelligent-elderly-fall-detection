package com.example.imagedetection;

import androidx.appcompat.app.AppCompatActivity;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.TextView;
import android.os.AsyncTask;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import com.example.imagedetection.classifier.Classifier;
import com.example.imagedetection.classifier.ClassifierResult;

public class MainActivity extends AppCompatActivity {

    private static final String SERVER_URL = "http://your-server-ip:5000/latest";
    
    private ImageView imageView;
    private TextView resultTextView;
    private Button fetchButton;
    private Classifier classifier;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        imageView = findViewById(R.id.imageView);
        resultTextView = findViewById(R.id.resultTextView);
        fetchButton = findViewById(R.id.fetchButton);

        // 初始化分类器
        classifier = new Classifier(this);

        fetchButton.setOnClickListener(v -> fetchAndDetect());
    }

    private void fetchAndDetect() {
        new FetchImageTask().execute();
    }

    private class FetchImageTask extends AsyncTask<Void, Void, Bitmap> {
        
        @Override
        protected Bitmap doInBackground(Void... params) {
            try {
                URL url = new URL(SERVER_URL);
                HttpURLConnection connection = (HttpURLConnection) url.openConnection();
                connection.setDoInput(true);
                connection.connect();
                InputStream input = connection.getInputStream();
                return BitmapFactory.decodeStream(input);
            } catch (Exception e) {
                e.printStackTrace();
                return null;
            }
        }

        @Override
        protected void onPostExecute(Bitmap bitmap) {
            if (bitmap != null) {
                imageView.setImageBitmap(bitmap);
                
                // 运行推理
                runInference(bitmap);
            } else {
                resultTextView.setText("Failed to fetch image");
            }
        }
    }

    private void runInference(Bitmap bitmap) {
        try {
            ClassifierResult result = classifier.classify(bitmap);
            
            StringBuilder sb = new StringBuilder();
            sb.append("Detection Results:\n\n");
            
            for (ClassifierResult.BoundingBox box : result.getBoundingBoxes()) {
                sb.append("Label: ").append(box.getLabel())
                  .append("\nConfidence: ").append(String.format("%.2f", box.getConfidence() * 100)).append("%")
                  .append("\nPosition: (").append(box.getX()).append(", ")
                  .append(box.getY()).append(") - (").append(box.getWidth()).append(", ")
                  .append(box.getHeight()).append(")\n\n");
            }
            
            resultTextView.setText(sb.toString());
            
        } catch (Exception e) {
            e.printStackTrace();
            resultTextView.setText("Inference error: " + e.getMessage());
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (classifier != null) {
            classifier.close();
        }
    }
}