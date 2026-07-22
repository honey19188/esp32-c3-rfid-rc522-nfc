# ESP32-C3 RFID-RC522 NFC读取器

基于ESP32-C3和RFID-RC522模块实现的NFC芯片数据读取器，支持网页实时显示。

## 硬件连接

| RC522引脚 | ESP32-C3引脚 | 说明 |
|-----------|-------------|------|
| SDA       | GPIO 7 (SS) | 片选信号 |
| SCK       | GPIO 4      | SPI时钟 |
| MOSI      | GPIO 6      | 主设备输出，从设备输入 |
| MISO      | GPIO 5      | 主设备输入，从设备输出 |
| RST       | GPIO 3      | 复位信号 |
| 3.3V      | 3.3V        | 电源（请勿使用5V） |
| GND       | GND         | 地线 |

## 软件依赖

在Arduino IDE中安装以下库：

1. **ESP32开发板支持**：在"首选项"中添加开发板管理URL
2. **MFRC522库**：在"库管理器"中搜索并安装
3. **WiFiManager库**：在"库管理器"中搜索并安装

## 使用方法

1. 将代码上传到ESP32-C3开发板
2. 首次启动时，ESP32-C3会创建一个名为"ESP-Config"的WiFi热点（密码：12345678）
3. 连接该热点后，会自动弹出配网页面，输入您的WiFi密码
4. 配网成功后，在串口监视器中查看ESP32-C3的IP地址
5. 在浏览器中访问该IP地址，即可看到NFC读取界面
6. 将NFC/RFID卡片靠近RC522读卡器，网页会实时显示卡片UID

## 功能特性

- ✅ 自动WiFi配网（WiFiManager）
- ✅ 配网超时自动重启（180秒）
- ✅ RFID-RC522卡片UID读取
- ✅ 自动识别NFC卡片类型（MIFARE 1K/4K/Ultralight等）
- ✅ 支持记录最多50条读卡历史
- ✅ 支持导出记录为CSV文件
- ✅ 网页实时显示读取数据
- ✅ 美观的响应式界面设计
- ✅ API接口支持（/api/rfid, /api/history, /api/export）
- ✅ 配网重置功能（访问 /reset）

## API接口

### GET /api/rfid

返回当前读取到的卡片信息：

```json
{
    "uid": "A1 B2 C3 D4",
    "type": "MIFARE 1K",
    "time": "12:34:56"
}
```

### GET /api/history

返回历史记录列表（最多50条）：

```json
{
    "count": 10,
    "records": [
        {
            "id": 1,
            "uid": "A1 B2 C3 D4",
            "type": "MIFARE 1K",
            "time": "12:34:56"
        }
    ]
}
```

### GET /api/export

导出历史记录为CSV文件下载。

### POST /api/clear

清空所有历史记录。

### GET /reset

清除已保存的WiFi配置并重启设备，重新进入配网模式。