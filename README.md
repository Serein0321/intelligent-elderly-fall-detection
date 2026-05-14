# intelligent-elderly-fall-detection

ESP32, Node.js, and Android project for elderly fall detection.

## Project Parts

- `sketch_may7a.ino`: ESP32 camera sketch for Seeed Studio XIAO ESP32S3 Sense.
- `project1_inferencing/`: Edge Impulse Arduino inference library.
- `project1-cpp-android-v4-impulse-#2/`: Edge Impulse Android/C++ export for phone-side inference.
- `server/`: Node.js image relay server on port `3001`.
- `laonianren/`: Android app project.
- `docs/superpowers/specs/`: Design notes for the ESP32, server, and Android image pipeline.

## Server

```powershell
cd server
npm install
npm start
```

The server listens on port `3001` and exposes:

- `POST /api/images/latest`: upload the latest JPEG image.
- `GET /api/images/latest`: download the latest JPEG image.
- `GET /api/images/latest/meta`: get image metadata.
- `GET /health`: health check.

Runtime uploads are stored under `server/uploads/` and are ignored by Git.

## Notes

Do not commit local WiFi passwords, Android SDK paths, generated build outputs, or uploaded images.# intelligent-elderly-fall-detection
