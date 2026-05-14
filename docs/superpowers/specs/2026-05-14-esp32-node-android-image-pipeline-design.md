# ESP32 Node Android 图像上传与本地推理设计

## 背景

当前 ESP32 草图已经可以在 Seeed Studio XIAO ESP32S3 Sense 上使用 Edge Impulse FOMO 模型做本地 `fall` / `stand` 目标检测。Android 项目当前还是默认空壳应用。新的目标是把推理移动到手机端：ESP32 只负责拍照并上传图像，Node.js 云服务器负责保存最新图像，Android 从服务器获取图像并在手机本地预测人物位置和状态。

## 范围

本设计覆盖三个部分：

- ESP32 连接 WiFi、拍摄 JPEG、上传图像。
- Node.js 服务端接收并保存最新 JPEG，提供图片下载和元信息接口。
- Android 端下载图片、显示图片、通过 Edge Impulse Android/C++ 导出包本地推理，并显示检测框、`fall` / `stand` 和置信度。

本设计不包含用户登录、上传密钥、历史图片管理、服务器端推理和云端告警功能。

## 总体架构

```text
ESP32 摄像头
  -> 连接 WiFi: REDMI K80 / <本地填写 WiFi 密码>
  -> 拍摄 QVGA JPEG
  -> HTTP POST 到云服务器:3001

Node.js 服务端
  -> Express 接收 JPEG
  -> 覆盖保存 latest.jpg
  -> 提供 latest.jpg、meta、health 接口

Android 手机端
  -> GET latest.jpg
  -> 显示图片
  -> JNI 调用 Edge Impulse C++ 模型本地推理
  -> 显示人物位置框、fall / stand、score
```

## 服务端设计

服务端使用 Node.js 和 Express，监听端口 `3001`。服务端只负责图片中转和状态查询，不做推理。

接口：

```text
POST /api/images/latest
Content-Type: image/jpeg
Body: JPEG 二进制
作用: 覆盖保存最新图片为 latest.jpg，并记录上传时间和文件大小。

GET /api/images/latest
返回: 最新 JPEG 图片。
如果暂无图片，返回 404。

GET /api/images/latest/meta
返回: JSON 元信息。

GET /health
返回: 服务在线状态。
```

元信息示例：

```json
{
  "available": true,
  "uploadedAt": "2026-05-14T12:00:00.000Z",
  "size": 18342
}
```

按用户要求，服务端不做上传密钥校验。为避免误传入异常数据，服务端仍只接受 `image/jpeg`，并限制单张图片最大 1MB。

## ESP32 端设计

ESP32 端从当前本地推理草图调整为纯上传版本：

```text
setup:
  -> Serial 初始化
  -> 连接 WiFi: REDMI K80 / <本地填写 WiFi 密码>
  -> 初始化 XIAO ESP32S3 Sense OV2640 摄像头

loop:
  -> 拍摄 JPEG
  -> POST 到 http://服务器IP或域名:3001/api/images/latest
  -> 串口打印 HTTP 状态码、图片大小、上传结果
  -> 上传失败后延迟重试
```

ESP32 上传摄像头原始 JPEG，不再转灰度、不再裁剪到 `96x96`，也不再在 ESP32 本地运行 Edge Impulse 推理。这样可以降低 ESP32 内存压力，并让 Android 端同时拥有可显示的原始图片和可推理的输入数据。

服务器地址需要作为 ESP32 草图中的常量配置，例如：

```text
SERVER_URL = "http://你的服务器IP或域名:3001/api/images/latest"
```

## Android 端设计

Android 端负责获取图像、运行本地推理和显示结果。界面先做成实用监控页：

```text
顶部: 服务器地址输入框、开始/停止按钮
中间: 最新图片显示区域，叠加检测框
底部: 连接状态、图片时间、fall / stand、score、坐标
```

数据流程：

```text
启动监控
  -> 定时请求 /api/images/latest/meta
  -> 若有新图，请求 /api/images/latest
  -> 解码 JPEG 为 Bitmap
  -> 显示 Bitmap
  -> 将 Bitmap 传入 JNI
  -> C++ 调用 Edge Impulse run_classifier()
  -> 返回最佳 fall / stand 检测框
  -> Java 层映射坐标并绘制检测框
```

Android 使用现有 `project1-cpp-android-v4-impulse-#2` 导出包，而不是直接手写 `.tflite` 输出解析。这样可以复用 Edge Impulse 的模型输入和 FOMO 后处理逻辑。

JNI 返回结构：

```java
class DetectionResult {
    String label;      // fall 或 stand
    String statusCn;   // 摔倒 或 站立
    float score;
    int x;
    int y;
    int width;
    int height;
}
```

C++ 层推理流程：

```text
Bitmap ARGB_8888
  -> 读取像素
  -> 按模型要求缩放到 96x96
  -> 转成灰度输入
  -> run_classifier()
  -> 遍历 bounding_boxes
  -> 只保留 label 为 fall 或 stand 且 score >= 0.50 的框
  -> 返回置信度最高的框
```

模型坐标是 `96x96`，显示图片通常是 `320x240` 或其他尺寸。检测框需要映射回原图坐标：

```text
原图 x = 模型 x * 原图宽 / 96
原图 y = 模型 y * 原图高 / 96
原图 width = 模型 width * 原图宽 / 96
原图 height = 模型 height * 原图高 / 96
```

## 错误处理

- ESP32 WiFi 断开时自动重连。
- ESP32 上传失败时串口打印错误并延迟重试。
- 服务端没有图片时，`GET /api/images/latest` 返回 404，meta 返回 `available: false`。
- Android 请求失败时显示连接失败状态，并继续下一轮轮询。
- Android 推理没有检测框时显示“未检测到”。

## 验证方式

- 服务端：使用 curl 上传一张 JPEG，确认 `GET /api/images/latest` 能下载同一张图片，`meta` 中时间和大小正确。
- ESP32：通过串口确认 WiFi 连接成功、拍照成功、上传返回 200。
- Android：确认能输入服务器地址、拉取图片、显示图片，并返回 `fall` / `stand` 或“未检测到”。
- 端到端：ESP32 上传后，Android 在下一次轮询中显示最新图片和检测结果。

## 后续扩展

后续可以在不改变主流程的前提下扩展历史图片、上传密钥、HTTPS、告警推送、服务器端备份和多设备编号。