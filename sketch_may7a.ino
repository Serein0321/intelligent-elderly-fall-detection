#include <project1_inferencing.h>
#include <string.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"

#include "esp_camera.h"
#include "esp_arduino_version.h"
#include "esp_heap_caps.h"

// Seeed Studio XIAO ESP32S3 Sense OV2640 camera pins.
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     10
#define SIOD_GPIO_NUM     40
#define SIOC_GPIO_NUM     39

#define Y9_GPIO_NUM       48
#define Y8_GPIO_NUM       11
#define Y7_GPIO_NUM       12
#define Y6_GPIO_NUM       14
#define Y5_GPIO_NUM       16
#define Y4_GPIO_NUM       18
#define Y3_GPIO_NUM       17
#define Y2_GPIO_NUM       15
#define VSYNC_GPIO_NUM    38
#define HREF_GPIO_NUM     47
#define PCLK_GPIO_NUM     13

#define EI_CAMERA_RAW_FRAME_BUFFER_COLS 320
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS 240
#define EI_CAMERA_FRAME_BYTE_SIZE       1
#define DETECTION_CONFIDENCE_THRESHOLD  0.50f
#define CAMERA_CAPTURE_FAILURE_LIMIT    3

static bool debug_nn = false;
static bool is_initialised = false;
static uint8_t *rgb_frame_buf = nullptr;
static uint8_t *raw_frame_buf = nullptr;
static uint8_t *snapshot_buf = nullptr;
static uint8_t capture_failure_count = 0;

static camera_config_t camera_config = {
	.pin_pwdn = PWDN_GPIO_NUM,
	.pin_reset = RESET_GPIO_NUM,
	.pin_xclk = XCLK_GPIO_NUM,
#if ESP_ARDUINO_VERSION_MAJOR >= 3
	.pin_sccb_sda = SIOD_GPIO_NUM,
	.pin_sccb_scl = SIOC_GPIO_NUM,
#else
	.pin_sscb_sda = SIOD_GPIO_NUM,
	.pin_sscb_scl = SIOC_GPIO_NUM,
#endif
	.pin_d7 = Y9_GPIO_NUM,
	.pin_d6 = Y8_GPIO_NUM,
	.pin_d5 = Y7_GPIO_NUM,
	.pin_d4 = Y6_GPIO_NUM,
	.pin_d3 = Y5_GPIO_NUM,
	.pin_d2 = Y4_GPIO_NUM,
	.pin_d1 = Y3_GPIO_NUM,
	.pin_d0 = Y2_GPIO_NUM,
	.pin_vsync = VSYNC_GPIO_NUM,
	.pin_href = HREF_GPIO_NUM,
	.pin_pclk = PCLK_GPIO_NUM,
	.xclk_freq_hz = 20000000,
	.ledc_timer = LEDC_TIMER_0,
	.ledc_channel = LEDC_CHANNEL_0,
	.pixel_format = PIXFORMAT_JPEG,
	.frame_size = FRAMESIZE_QVGA,
	.jpeg_quality = 18,
	.fb_count = 1,
	.fb_location = CAMERA_FB_IN_PSRAM,
	.grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

bool ei_camera_init(void);
void ei_camera_deinit(void);
bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf);
static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr);
static void rgb888_to_grayscale(const uint8_t *rgb_buf, uint8_t *gray_buf, size_t pixel_count);
static void recover_camera(void);
static const char *to_cn_status(const char *label);
static bool is_target_status(const char *label);
static void print_detection_result(const ei_impulse_result_t *result);

void setup()
{
	Serial.begin(115200);
	delay(2000);

	Serial.println();
	Serial.println("XIAO ESP32S3 Sense Edge Impulse fall/stand detector");
	Serial.printf("Model input: %dx%d\r\n", EI_CLASSIFIER_INPUT_WIDTH, EI_CLASSIFIER_INPUT_HEIGHT);

	if (!psramFound()) {
		Serial.println("ERR: PSRAM is not enabled. Enable OPI PSRAM in Arduino Tools menu.");
		while (true) {
			delay(1000);
		}
	}

	rgb_frame_buf = (uint8_t *)heap_caps_malloc(
		EI_CAMERA_RAW_FRAME_BUFFER_COLS * EI_CAMERA_RAW_FRAME_BUFFER_ROWS * 3,
		MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

	raw_frame_buf = (uint8_t *)heap_caps_malloc(
		EI_CAMERA_RAW_FRAME_BUFFER_COLS * EI_CAMERA_RAW_FRAME_BUFFER_ROWS * EI_CAMERA_FRAME_BYTE_SIZE,
		MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

	snapshot_buf = (uint8_t *)heap_caps_malloc(
		EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT * EI_CAMERA_FRAME_BYTE_SIZE,
		MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

	if (rgb_frame_buf == nullptr) {
		Serial.println("ERR: Failed to allocate RGB camera frame buffer in PSRAM.");
		while (true) {
			delay(1000);
		}
	}

	if (raw_frame_buf == nullptr) {
		Serial.println("ERR: Failed to allocate raw camera frame buffer in PSRAM.");
		while (true) {
			delay(1000);
		}
	}

	if (snapshot_buf == nullptr) {
		Serial.println("ERR: Failed to allocate model input image buffer in PSRAM.");
		while (true) {
			delay(1000);
		}
	}

	if (!ei_camera_init()) {
		Serial.println("ERR: Failed to initialize camera.");
		while (true) {
			delay(1000);
		}
	}

	delay(1000);

	Serial.println("Camera initialized. Starting local inference...");
}

void loop()
{
	if (ei_sleep(5) != EI_IMPULSE_OK) {
		return;
	}

	ei::signal_t signal;
	signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
	signal.get_data = &ei_camera_get_data;

	if (!ei_camera_capture(EI_CLASSIFIER_INPUT_WIDTH, EI_CLASSIFIER_INPUT_HEIGHT, snapshot_buf)) {
		Serial.println("ERR: Failed to capture image.");
		capture_failure_count++;
		if (capture_failure_count >= CAMERA_CAPTURE_FAILURE_LIMIT) {
			recover_camera();
			capture_failure_count = 0;
		}
		delay(500);
		return;
	}
	capture_failure_count = 0;

	ei_impulse_result_t result = { 0 };
	EI_IMPULSE_ERROR err = run_classifier(&signal, &result, debug_nn);
	if (err != EI_IMPULSE_OK) {
		Serial.printf("ERR: Failed to run classifier (%d)\r\n", err);
		delay(500);
		return;
	}

	print_detection_result(&result);
}

bool ei_camera_init(void)
{
	if (is_initialised) {
		return true;
	}

	esp_err_t err = esp_camera_init(&camera_config);
	if (err != ESP_OK) {
		Serial.printf("Camera init failed with error 0x%x\r\n", err);
		return false;
	}

	sensor_t *sensor = esp_camera_sensor_get();
	if (sensor == nullptr) {
		Serial.println("Camera sensor not found.");
		esp_camera_deinit();
		return false;
	}

	sensor->set_framesize(sensor, FRAMESIZE_QVGA);
	sensor->set_brightness(sensor, 0);
	sensor->set_contrast(sensor, 0);
	sensor->set_saturation(sensor, 0);
	sensor->set_gainceiling(sensor, (gainceiling_t)2);
	sensor->set_awb_gain(sensor, 1);

	is_initialised = true;
	return true;
}

void ei_camera_deinit(void)
{
	esp_err_t err = esp_camera_deinit();
	if (err != ESP_OK) {
		Serial.println("Camera deinit failed.");
		return;
	}

	is_initialised = false;
}

bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf)
{
	if (!is_initialised) {
		Serial.println("ERR: Camera is not initialized.");
		return false;
	}

	camera_fb_t *fb = esp_camera_fb_get();
	if (!fb) {
		Serial.println("Camera capture failed.");
		return false;
	}

	uint32_t src_width = fb->width == 0 ? EI_CAMERA_RAW_FRAME_BUFFER_COLS : fb->width;
	uint32_t src_height = fb->height == 0 ? EI_CAMERA_RAW_FRAME_BUFFER_ROWS : fb->height;
	if (src_width > EI_CAMERA_RAW_FRAME_BUFFER_COLS || src_height > EI_CAMERA_RAW_FRAME_BUFFER_ROWS) {
		Serial.printf("ERR: Camera frame too large: %ux%u\r\n", src_width, src_height);
		esp_camera_fb_return(fb);
		return false;
	}

	bool converted = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, rgb_frame_buf);
	esp_camera_fb_return(fb);
	if (!converted) {
		Serial.println("JPEG to RGB888 conversion failed.");
		return false;
	}

	rgb888_to_grayscale(
		rgb_frame_buf,
		raw_frame_buf,
		src_width * src_height);

	ei::image::processing::crop_and_interpolate_image(
		raw_frame_buf,
		src_width,
		src_height,
		out_buf,
		img_width,
		img_height,
		EI_CAMERA_FRAME_BYTE_SIZE);

	return true;
}

static void rgb888_to_grayscale(const uint8_t *rgb_buf, uint8_t *gray_buf, size_t pixel_count)
{
	for (size_t i = 0; i < pixel_count; i++) {
		size_t rgb_ix = i * 3;
		uint8_t blue = rgb_buf[rgb_ix + 0];
		uint8_t green = rgb_buf[rgb_ix + 1];
		uint8_t red = rgb_buf[rgb_ix + 2];
		gray_buf[i] = (uint8_t)(((uint16_t)red * 30 + (uint16_t)green * 59 + (uint16_t)blue * 11) / 100);
	}
}

static void recover_camera(void)
{
	Serial.println("WARN: Recovering camera after repeated capture failures.");
	ei_camera_deinit();
	delay(300);
	if (!ei_camera_init()) {
		Serial.println("ERR: Camera recovery failed.");
		return;
	}
	delay(1000);
}

static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr)
{
	size_t pixel_ix = offset;

	for (size_t out_ptr_ix = 0; out_ptr_ix < length; out_ptr_ix++) {
		uint8_t gray = snapshot_buf[pixel_ix++];
		out_ptr[out_ptr_ix] = (gray << 16) + (gray << 8) + gray;
	}

	return 0;
}

static const char *to_cn_status(const char *label)
{
	if (strcmp(label, "fall") == 0) {
		return "摔倒";
	}
	if (strcmp(label, "stand") == 0) {
		return "站立";
	}
	if (strcmp(label, "Squat") == 0) {
		return "蹲下";
	}
	return label;
}

static bool is_target_status(const char *label)
{
	return strcmp(label, "fall") == 0 || strcmp(label, "stand") == 0;
}

static void print_detection_result(const ei_impulse_result_t *result)
{
	const ei_impulse_result_bounding_box_t *best_box = nullptr;

#if EI_CLASSIFIER_OBJECT_DETECTION == 1
	for (uint32_t i = 0; i < result->bounding_boxes_count; i++) {
		const ei_impulse_result_bounding_box_t *box = &result->bounding_boxes[i];
		if (box->value < DETECTION_CONFIDENCE_THRESHOLD || !is_target_status(box->label)) {
			continue;
		}
		if (best_box == nullptr || box->value > best_box->value) {
			best_box = box;
		}
	}

	Serial.printf("time_ms={dsp:%d,classification:%d,anomaly:%d}",
				  result->timing.dsp,
				  result->timing.classification,
				  result->timing.anomaly);

	if (best_box == nullptr) {
		Serial.println(", status=未检测到, x=-1, y=-1, width=0, height=0, score=0.000");
		return;
	}

	Serial.printf(", status=%s, label=%s, x=%u, y=%u, width=%u, height=%u, score=%.3f\r\n",
				  to_cn_status(best_box->label),
				  best_box->label,
				  best_box->x,
				  best_box->y,
				  best_box->width,
				  best_box->height,
				  best_box->value);
#else
	Serial.println("ERR: This sketch expects an object detection model.");
#endif
}

#if !defined(EI_CLASSIFIER_SENSOR) || EI_CLASSIFIER_SENSOR != EI_CLASSIFIER_SENSOR_CAMERA
#error "Invalid model for current sensor. This sketch requires a camera model."
#endif
