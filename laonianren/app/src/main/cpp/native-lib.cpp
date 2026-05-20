#include <jni.h>
#include <android/bitmap.h>
#include <android/log.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "edge-impulse-sdk/classifier/ei_run_classifier.h"
#include "edge-impulse-sdk/dsp/image/image.hpp"

namespace {

constexpr float kConfidenceThreshold = 0.50f;
static std::vector<uint8_t> g_model_input;

const char *to_cn_status(const char *label)
{
    if (std::strcmp(label, "fall") == 0) {
        return "摔倒";
    }
    if (std::strcmp(label, "stand") == 0) {
        return "站立";
    }
    return label;
}

bool is_target_status(const char *label)
{
    return std::strcmp(label, "fall") == 0 || std::strcmp(label, "stand") == 0;
}

int get_signal_data(size_t offset, size_t length, float *out_ptr)
{
    if (offset + length > g_model_input.size()) {
        return -1;
    }

    for (size_t i = 0; i < length; i++) {
        uint8_t gray = g_model_input[offset + i];
        out_ptr[i] = static_cast<float>((gray << 16) + (gray << 8) + gray);
    }

    return 0;
}

jstring new_string(JNIEnv *env, const std::string &value)
{
    return env->NewStringUTF(value.c_str());
}

jobject make_result(JNIEnv *env, bool detected, const std::string &label, const std::string &status_cn,
                    float score, int x, int y, int width, int height, const std::string &message)
{
    jclass result_class = env->FindClass("com/serein/laonianren/DetectionResult");
    if (result_class == nullptr) {
        return nullptr;
    }

    jmethodID constructor = env->GetMethodID(
        result_class,
        "<init>",
        "(ZLjava/lang/String;Ljava/lang/String;FIIIILjava/lang/String;)V");
    if (constructor == nullptr) {
        return nullptr;
    }

    jstring j_label = new_string(env, label);
    jstring j_status = new_string(env, status_cn);
    jstring j_message = new_string(env, message);

    jobject result = env->NewObject(
        result_class,
        constructor,
        static_cast<jboolean>(detected),
        j_label,
        j_status,
        static_cast<jfloat>(score),
        static_cast<jint>(x),
        static_cast<jint>(y),
        static_cast<jint>(width),
        static_cast<jint>(height),
        j_message);

    env->DeleteLocalRef(j_label);
    env->DeleteLocalRef(j_status);
    env->DeleteLocalRef(j_message);
    env->DeleteLocalRef(result_class);
    return result;
}

bool bitmap_to_model_input(JNIEnv *env, jobject bitmap, AndroidBitmapInfo *info, std::string *error)
{
    if (AndroidBitmap_getInfo(env, bitmap, info) != ANDROID_BITMAP_RESULT_SUCCESS) {
        *error = "无法读取 Bitmap 信息";
        return false;
    }

    if (info->format != ANDROID_BITMAP_FORMAT_RGBA_8888) {
        *error = "Bitmap 必须是 ARGB_8888 / RGBA_8888 格式";
        return false;
    }

    void *pixels = nullptr;
    if (AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS) {
        *error = "无法锁定 Bitmap 像素";
        return false;
    }

    std::vector<uint8_t> grayscale(info->width * info->height);
    const auto *bytes = static_cast<const uint8_t *>(pixels);

    for (uint32_t y = 0; y < info->height; y++) {
        const uint8_t *row = bytes + y * info->stride;
        for (uint32_t x = 0; x < info->width; x++) {
            const uint8_t *pixel = row + x * 4;
            uint8_t red = pixel[0];
            uint8_t green = pixel[1];
            uint8_t blue = pixel[2];
            grayscale[y * info->width + x] = static_cast<uint8_t>(
                (static_cast<uint16_t>(red) * 30 + static_cast<uint16_t>(green) * 59 + static_cast<uint16_t>(blue) * 11) / 100);
        }
    }

    AndroidBitmap_unlockPixels(env, bitmap);

    g_model_input.assign(EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT, 0);
    ei::image::processing::crop_and_interpolate_image(
        grayscale.data(),
        info->width,
        info->height,
        g_model_input.data(),
        EI_CLASSIFIER_INPUT_WIDTH,
        EI_CLASSIFIER_INPUT_HEIGHT,
        1);

    return true;
}

} // namespace

extern "C" JNIEXPORT jobject JNICALL
Java_com_serein_laonianren_NativeFallDetector_detectNative(JNIEnv *env, jobject, jobject bitmap)
{
    if (bitmap == nullptr) {
        return make_result(env, false, "", "未检测到", 0.0f, 0, 0, 0, 0, "没有图片");
    }

    AndroidBitmapInfo info{};
    std::string error;
    if (!bitmap_to_model_input(env, bitmap, &info, &error)) {
        return make_result(env, false, "error", "推理失败", 0.0f, 0, 0, 0, 0, error);
    }

    ei::signal_t signal;
    signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
    signal.get_data = &get_signal_data;

    ei_impulse_result_t result = {0};
    EI_IMPULSE_ERROR classifier_error = run_classifier(&signal, &result, false);
    if (classifier_error != EI_IMPULSE_OK) {
        return make_result(env, false, "error", "推理失败", 0.0f, 0, 0, 0, 0,
                           "run_classifier failed: " + std::to_string(classifier_error));
    }

#if EI_CLASSIFIER_OBJECT_DETECTION == 1
    const ei_impulse_result_bounding_box_t *best_box = nullptr;
    for (uint32_t i = 0; i < result.bounding_boxes_count; i++) {
        const ei_impulse_result_bounding_box_t *box = &result.bounding_boxes[i];
        if (box->value < kConfidenceThreshold || !is_target_status(box->label)) {
            continue;
        }
        if (best_box == nullptr || box->value > best_box->value) {
            best_box = box;
        }
    }

    if (best_box == nullptr) {
        return make_result(env, false, "", "未检测到", 0.0f, 0, 0, 0, 0, "没有检测到 fall / stand");
    }

    int mapped_x = static_cast<int>(best_box->x * info.width / static_cast<float>(EI_CLASSIFIER_INPUT_WIDTH));
    int mapped_y = static_cast<int>(best_box->y * info.height / static_cast<float>(EI_CLASSIFIER_INPUT_HEIGHT));
    int mapped_width = static_cast<int>(best_box->width * info.width / static_cast<float>(EI_CLASSIFIER_INPUT_WIDTH));
    int mapped_height = static_cast<int>(best_box->height * info.height / static_cast<float>(EI_CLASSIFIER_INPUT_HEIGHT));

    mapped_x = std::max(0, std::min(mapped_x, static_cast<int>(info.width) - 1));
    mapped_y = std::max(0, std::min(mapped_y, static_cast<int>(info.height) - 1));
    mapped_width = std::max(1, std::min(mapped_width, static_cast<int>(info.width) - mapped_x));
    mapped_height = std::max(1, std::min(mapped_height, static_cast<int>(info.height) - mapped_y));

    return make_result(env, true, best_box->label, to_cn_status(best_box->label), best_box->value,
                       mapped_x, mapped_y, mapped_width, mapped_height, "");
#else
    return make_result(env, false, "error", "推理失败", 0.0f, 0, 0, 0, 0, "当前模型不是目标检测模型");
#endif
}