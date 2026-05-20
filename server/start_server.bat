@echo off

REM 检查是否安装了 Python
python --version >nul 2>&1
if %errorlevel% neq 0 (
    echo Python 未安装，请先安装 Python
    pause
    exit /b 1
)

REM 安装依赖
echo 安装依赖...
pip install -r requirements.txt

REM 创建上传目录
if not exist uploads (
    mkdir uploads
)

REM 启动服务器
echo 启动服务器...
python app.py