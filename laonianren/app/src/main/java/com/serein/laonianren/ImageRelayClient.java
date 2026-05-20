package com.serein.laonianren;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.IOException;

import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.Response;
import okhttp3.ResponseBody;

public class ImageRelayClient {
    private final OkHttpClient httpClient;
    private final String baseUrl;

    public ImageRelayClient(String baseUrl) {
        this(new OkHttpClient(), baseUrl);
    }

    ImageRelayClient(OkHttpClient httpClient, String baseUrl) {
        this.httpClient = httpClient;
        this.baseUrl = ServerUrlNormalizer.normalize(baseUrl);
    }

    public Metadata fetchMetadata() throws IOException, JSONException {
        Request request = new Request.Builder()
                .url(ServerUrlNormalizer.latestMetaUrl(baseUrl))
                .get()
                .build();

        try (Response response = httpClient.newCall(request).execute()) {
            if (!response.isSuccessful()) {
                throw new IOException("Meta request failed: HTTP " + response.code());
            }

            ResponseBody body = response.body();
            if (body == null) {
                throw new IOException("Meta response is empty.");
            }

            JSONObject json = new JSONObject(body.string());
            return new Metadata(
                    json.optBoolean("available", false),
                    json.optString("uploadedAt", ""),
                    json.optLong("size", 0L));
        }
    }

    public Bitmap fetchLatestImage() throws IOException {
        Request request = new Request.Builder()
                .url(ServerUrlNormalizer.latestImageUrl(baseUrl))
                .get()
                .build();

        try (Response response = httpClient.newCall(request).execute()) {
            if (!response.isSuccessful()) {
                throw new IOException("Image request failed: HTTP " + response.code());
            }

            ResponseBody body = response.body();
            if (body == null) {
                throw new IOException("Image response is empty.");
            }

            byte[] imageBytes = body.bytes();
            Bitmap bitmap = BitmapFactory.decodeByteArray(imageBytes, 0, imageBytes.length);
            if (bitmap == null) {
                throw new IOException("Image response is not a valid bitmap.");
            }

            return bitmap;
        }
    }

    public static final class Metadata {
        public final boolean available;
        public final String uploadedAt;
        public final long size;

        Metadata(boolean available, String uploadedAt, long size) {
            this.available = available;
            this.uploadedAt = uploadedAt == null ? "" : uploadedAt;
            this.size = size;
        }
    }
}