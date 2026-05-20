package com.serein.laonianren;

public final class ServerUrlNormalizer {
    private ServerUrlNormalizer() {
    }

    public static String normalize(String input) {
        String value = input == null ? "" : input.trim();
        if (value.isEmpty()) {
            return "http://YOUR_SERVER_IP_OR_DOMAIN:3001";
        }

        if (!value.startsWith("http://") && !value.startsWith("https://")) {
            value = "http://" + value;
        }

        while (value.endsWith("/")) {
            value = value.substring(0, value.length() - 1);
        }

        return value;
    }

    public static String latestImageUrl(String baseUrl) {
        return normalize(baseUrl) + "/api/images/latest";
    }

    public static String latestMetaUrl(String baseUrl) {
        return normalize(baseUrl) + "/api/images/latest/meta";
    }
}