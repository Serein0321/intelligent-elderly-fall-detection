from flask import Flask, request, send_from_directory, jsonify
import os
from datetime import datetime

app = Flask(__name__)

# 配置
UPLOAD_FOLDER = 'uploads'
ALLOWED_EXTENSIONS = {'jpg', 'jpeg', 'png'}

app.config['UPLOAD_FOLDER'] = UPLOAD_FOLDER

# 确保上传目录存在
os.makedirs(UPLOAD_FOLDER, exist_ok=True)

def allowed_file(filename):
    return '.' in filename and \
           filename.rsplit('.', 1)[1].lower() in ALLOWED_EXTENSIONS

@app.route('/upload', methods=['POST'])
def upload_image():
    try:
        # 获取图像数据
        image_data = request.get_data()
        
        if not image_data:
            return jsonify({"error": "No image data"}), 400
        
        # 生成唯一文件名
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        filename = f"image_{timestamp}.jpg"
        filepath = os.path.join(app.config['UPLOAD_FOLDER'], filename)
        
        # 保存图像
        with open(filepath, 'wb') as f:
            f.write(image_data)
        
        print(f"Image saved: {filename}")
        return jsonify({
            "success": True,
            "filename": filename,
            "size": len(image_data)
        }), 200
        
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.route('/images', methods=['GET'])
def list_images():
    try:
        images = sorted(os.listdir(app.config['UPLOAD_FOLDER']), reverse=True)
        return jsonify({"images": images}), 200
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.route('/image/<filename>', methods=['GET'])
def get_image(filename):
    try:
        return send_from_directory(app.config['UPLOAD_FOLDER'], filename)
    except Exception as e:
        return jsonify({"error": str(e)}), 404

@app.route('/latest', methods=['GET'])
def get_latest_image():
    try:
        images = sorted(os.listdir(app.config['UPLOAD_FOLDER']), reverse=True)
        if not images:
            return jsonify({"error": "No images found"}), 404
        
        latest = images[0]
        filepath = os.path.join(app.config['UPLOAD_FOLDER'], latest)
        return send_from_directory(app.config['UPLOAD_FOLDER'], latest)
    except Exception as e:
        return jsonify({"error": str(e)}), 500

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000, debug=True)