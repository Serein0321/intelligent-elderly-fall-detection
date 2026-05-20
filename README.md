# ESP32 图像上传与手机端目标检测系统

本项目实现了一个完整的图像采集、上传和目标检测系统：
- **ESP32 端**：采集图像并上传到服务器
- **服务器端**：接收并存储图像
- **手机端**：从服务器获取图像并进行人物位置和特征（fall、stand）预测

## 系统架构

```
ESP32 (摄像头) ──HTTP POST──> 服务器 ──HTTP GET──> 手机端 (推理)
```

## 目录结构

```
├── esp32_image_upload/     # ESP32 端代码
│   └── esp32_image_upload.ino
├── server/                 # 服务器端代码
│   ├── app.py
│   ├── requirements.txt
│   ├── start_server.sh
│   └── start_server.bat
├── android_app/            # Android 手机端代码
│   └── app/
│       ├── src/main/java/...
│       └── src/main/res/...
└── project1-cpp-android-v4-impulse-#2/  # Edge Impulse 模型文件
```

## 部署指南

### 1. 服务器端部署

1. 进入 server 目录
2. 安装依赖：
   ```bash
   pip install -r requirements.txt
   ```
3. 启动服务器：
   ```bash
   python app.py
   ```
   或运行 `start_server.sh`（Linux/Mac）或 `start_server.bat`（Windows）

服务器将在 `http://localhost:5000` 启动。

### 2. ESP32 端部署

1. 在 Arduino IDE 中打开 `esp32_image_upload.ino`
2. 修改以下配置：
   - `ssid`: WiFi 名称
   - `password`: WiFi 密码
   - `serverUrl`: 服务器地址（如 `http://192.168.1.100:5000/upload`）
3. 上传到 ESP32-CAM 开发板

### 3. Android 端部署

1. 在 Android Studio 中打开 android_app 项目
2. 将 Edge Impulse 模型文件 `tflite_learn_987251_10.tflite` 复制到 `app/src/main/assets/`
3. 修改 `MainActivity.java` 中的 `SERVER_URL` 为你的服务器地址
4. 构建并安装到 Android 设备

## API 接口

| 接口 | 方法 | 说明 |
|------|------|------|
| `/upload` | POST | 上传图像 |
| `/images` | GET | 获取所有图像列表 |
| `/image/{filename}` | GET | 获取指定图像 |
| `/latest` | GET | 获取最新图像 |

## 模型信息

- 输入尺寸：96x96 像素
- 模型类型：FOMO 目标检测
- 类别：3 个（包括 fall、stand 等）
- 检测阈值：0.5

## 使用说明

1. 启动服务器
2. 上传 ESP32 代码，ESP32 将每 5 秒上传一张图像
3. 在手机端点击 "Fetch and Detect" 按钮获取最新图像并进行检测
4. 检测结果将显示人物位置和特征（fall/stand）

## 注意事项

1. 确保 ESP32、服务器和手机在同一局域网内
2. 服务器需要开放 5000 端口
3. Android 9+ 需要允许 HTTP 请求或配置网络安全策略