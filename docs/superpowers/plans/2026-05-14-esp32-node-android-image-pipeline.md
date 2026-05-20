# ESP32 Node Android Image Pipeline Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build an end-to-end fall detection pipeline where ESP32 uploads camera JPEG frames to a Node.js server and Android downloads each frame for on-device Edge Impulse inference.

**Architecture:** The Node.js server remains a small image relay on port `3001`. ESP32 captures QVGA JPEG images and posts them directly to the server. Android polls the server, displays the latest image, passes it to native C++ through JNI, and renders the best `fall` / `stand` detection.

**Tech Stack:** Arduino ESP32 camera APIs, Node.js Express, Java Android app, Android NDK CMake, Edge Impulse C++ SDK.

---

## File Map

- Modify `README.md`: remove duplicate title and document how to run the three project parts.
- Modify `server/server.js`: export the app for tests while keeping CLI startup behavior.
- Create `server/test/server.test.js`: Node built-in integration tests for health, upload, download, metadata, and missing image behavior.
- Modify `server/package.json`: add a `test` script.
- Replace `sketch_may7a.ino`: ESP32 WiFi camera upload sketch.
- Modify `laonianren/app/build.gradle`: enable external native build and add OkHttp.
- Modify `laonianren/gradle/libs.versions.toml`: add OkHttp dependency version.
- Modify `laonianren/app/src/main/AndroidManifest.xml`: add internet permission and cleartext HTTP allowance.
- Replace `laonianren/app/src/main/res/layout/activity_main.xml`: monitoring UI.
- Create Java classes under `laonianren/app/src/main/java/com/serein/laonianren/`: image client, detection model, overlay view, native bridge, and activity logic.
- Create `laonianren/app/src/main/cpp/CMakeLists.txt`: native build config for Edge Impulse SDK.
- Create `laonianren/app/src/main/cpp/native-lib.cpp`: Bitmap preprocessing, `run_classifier()`, result conversion.
- Update Android unit tests for result mapping and server URL normalization.

## Task 1: Server Testability and Integration Tests

**Files:**
- Modify: `server/server.js`
- Modify: `server/package.json`
- Create: `server/test/server.test.js`

- [ ] Export `app`, paths, and helper functions from `server/server.js`.
- [ ] Keep `node server.js` startup working with port `3001`.
- [ ] Add `npm test` using Node's built-in test runner.
- [ ] Test `GET /health` returns `{ ok: true }`.
- [ ] Test `GET /api/images/latest` returns 404 when no image exists.
- [ ] Test JPEG upload, metadata, and download round trip.

Run: `cd server; npm test`

Expected: all Node tests pass.

## Task 2: ESP32 Upload Sketch

**Files:**
- Replace: `sketch_may7a.ino`

- [ ] Use `WiFi.h`, `HTTPClient.h`, and `esp_camera.h`.
- [ ] Configure SSID as `REDMI K80` and leave password as a clearly marked local value in the sketch for Arduino upload.
- [ ] Configure XIAO ESP32S3 Sense camera pins.
- [ ] Capture QVGA JPEG frames.
- [ ] POST JPEG bytes to `http://YOUR_SERVER_IP_OR_DOMAIN:3001/api/images/latest`.
- [ ] Print WiFi, capture, upload status, HTTP code, and byte size to Serial.
- [ ] Reconnect WiFi automatically after disconnection.

Manual verification: upload to ESP32, open Serial Monitor, confirm WiFi connected and HTTP 200 after the real server URL is configured.

## Task 3: Android Networking and UI

**Files:**
- Modify: `laonianren/gradle/libs.versions.toml`
- Modify: `laonianren/app/build.gradle`
- Modify: `laonianren/app/src/main/AndroidManifest.xml`
- Replace: `laonianren/app/src/main/res/layout/activity_main.xml`
- Create: `laonianren/app/src/main/java/com/serein/laonianren/ImageRelayClient.java`
- Create: `laonianren/app/src/main/java/com/serein/laonianren/ServerUrlNormalizer.java`
- Modify: `laonianren/app/src/main/java/com/serein/laonianren/MainActivity.java`

- [ ] Add OkHttp dependency.
- [ ] Add internet permission and allow cleartext traffic for `http://server:3001`.
- [ ] Build a monitoring layout with server input, start/stop button, latest image, and status text.
- [ ] Implement URL normalization so users can enter either `1.2.3.4:3001` or `http://1.2.3.4:3001`.
- [ ] Poll `/api/images/latest/meta` and `/api/images/latest` on a background executor.
- [ ] Decode JPEG into `Bitmap` and update the UI on the main thread.

Run: `cd laonianren; .\gradlew.bat testDebugUnitTest`

Expected: Java unit tests pass.

## Task 4: Android Native Edge Impulse Inference

**Files:**
- Modify: `laonianren/app/build.gradle`
- Create: `laonianren/app/src/main/cpp/CMakeLists.txt`
- Create: `laonianren/app/src/main/cpp/native-lib.cpp`
- Create: `laonianren/app/src/main/java/com/serein/laonianren/DetectionResult.java`
- Create: `laonianren/app/src/main/java/com/serein/laonianren/NativeFallDetector.java`
- Create: `laonianren/app/src/main/java/com/serein/laonianren/DetectionOverlayView.java`
- Modify: `laonianren/app/src/main/java/com/serein/laonianren/MainActivity.java`

- [ ] Configure CMake and NDK build for `nativefall` shared library.
- [ ] Include Edge Impulse headers and model files from `project1-cpp-android-v4-impulse-#2`.
- [ ] Add Edge Impulse SDK source files using recursive CMake globbing, excluding unsupported examples and generated build folders.
- [ ] Convert Android `Bitmap` pixels to 96x96 grayscale model input.
- [ ] Implement `ei::signal_t` callback and call `run_classifier()`.
- [ ] Return the highest confidence `fall` or `stand` detection with score >= `0.50`.
- [ ] Map model-space coordinates to original bitmap coordinates before drawing.

Run: `cd laonianren; .\gradlew.bat assembleDebug`

Expected: Android app compiles and includes the native library.

## Task 5: Documentation and Final Verification

**Files:**
- Modify: `README.md`

- [ ] Document server run commands.
- [ ] Document ESP32 constants that must be edited before flashing.
- [ ] Document Android build/run steps.
- [ ] Search the repository for the real WiFi password and remove it from docs before finalizing.
- [ ] Run `cd server; npm test`.
- [ ] Run `cd laonianren; .\gradlew.bat testDebugUnitTest`.
- [ ] Run `cd laonianren; .\gradlew.bat assembleDebug`.

Expected: tests/builds pass, or any environment-specific blocker is recorded clearly.