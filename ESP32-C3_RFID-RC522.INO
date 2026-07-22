#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiManager.h>

#define RST_PIN   3
#define SS_PIN    7
#define MAX_RECORDS 50

MFRC522 mfrc522(SS_PIN, RST_PIN);
WebServer server(80);

struct CardRecord {
    char uid[32];
    char type[32];
    unsigned long readTime;
    int recordId;
};

CardRecord cardHistory[MAX_RECORDS];
int recordCount = 0;
int recordIndex = 0;
int nextRecordId = 1;

char lastCardUID[32] = "";
unsigned long lastReadTime = 0;
unsigned long lastUpdateTime = 0;

const char* getCardTypeName(MFRC522::PICC_Type piccType) {
    switch (piccType) {
        case MFRC522::PICC_TYPE_MIFARE_MINI: return "MIFARE Mini";
        case MFRC522::PICC_TYPE_MIFARE_1K: return "MIFARE 1K";
        case MFRC522::PICC_TYPE_MIFARE_4K: return "MIFARE 4K";
        case MFRC522::PICC_TYPE_MIFARE_UL: return "MIFARE Ultralight";
        case MFRC522::PICC_TYPE_MIFARE_PLUS: return "MIFARE Plus";
        case MFRC522::PICC_TYPE_MIFARE_DESFIRE: return "MIFARE DESFire";
        case MFRC522::PICC_TYPE_TNP3XXX: return "TNP3XXX";
        case MFRC522::PICC_TYPE_ISO_14443_4: return "ISO 14443-4";
        case MFRC522::PICC_TYPE_ISO_18092: return "ISO 18092 (NFC)";
        case MFRC522::PICC_TYPE_UNKNOWN: return "Unknown";
        default: return "Unknown";
    }
}

void addCardRecord(const char* uid, const char* type) {
    int index = recordIndex;
    strcpy(cardHistory[index].uid, uid);
    strcpy(cardHistory[index].type, type);
    cardHistory[index].readTime = millis();
    cardHistory[index].recordId = nextRecordId++;
    
    recordIndex = (recordIndex + 1) % MAX_RECORDS;
    if (recordCount < MAX_RECORDS) {
        recordCount++;
    }
}

String getTimeString(unsigned long ms) {
    unsigned long seconds = ms / 1000;
    unsigned long minutes = seconds / 60;
    unsigned long hours = minutes / 60;
    char timeStr[30];
    sprintf(timeStr, "%02lu:%02lu:%02lu", hours % 24, minutes % 60, seconds % 60);
    return String(timeStr);
}

const char* htmlPage = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32-C3 RFID 读卡器</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            max-width: 800px;
            margin: 0 auto;
            padding: 20px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            color: white;
        }
        .container {
            background: rgba(255, 255, 255, 0.15);
            backdrop-filter: blur(10px);
            border-radius: 20px;
            padding: 30px;
            box-shadow: 0 8px 32px rgba(0, 0, 0, 0.2);
        }
        h1 {
            text-align: center;
            margin-bottom: 30px;
            font-size: 28px;
        }
        .card {
            background: rgba(255, 255, 255, 0.2);
            border-radius: 15px;
            padding: 25px;
            margin-bottom: 20px;
            transition: all 0.3s ease;
        }
        .card:hover {
            background: rgba(255, 255, 255, 0.25);
            transform: translateY(-2px);
        }
        .card-title {
            font-size: 14px;
            color: rgba(255, 255, 255, 0.8);
            margin-bottom: 10px;
            text-transform: uppercase;
            letter-spacing: 1px;
        }
        .card-value {
            font-size: 28px;
            font-weight: bold;
            word-break: break-all;
        }
        .status-indicator {
            display: inline-block;
            width: 12px;
            height: 12px;
            border-radius: 50%;
            background-color: #4CAF50;
            animation: pulse 2s infinite;
        }
        @keyframes pulse {
            0% { opacity: 1; }
            50% { opacity: 0.5; }
            100% { opacity: 1; }
        }
        .status-text {
            margin-left: 10px;
            font-size: 14px;
        }
        .info-box {
            background: rgba(0, 0, 0, 0.2);
            border-radius: 10px;
            padding: 15px;
            margin-top: 20px;
            font-size: 13px;
            line-height: 1.6;
        }
        .last-read {
            font-size: 12px;
            color: rgba(255, 255, 255, 0.7);
            margin-top: 10px;
        }
        .history-table {
            width: 100%;
            border-collapse: collapse;
            margin-top: 15px;
            font-size: 14px;
        }
        .history-table th, .history-table td {
            padding: 12px;
            text-align: left;
            border-bottom: 1px solid rgba(255, 255, 255, 0.2);
        }
        .history-table th {
            background: rgba(0, 0, 0, 0.2);
            font-weight: bold;
        }
        .history-table tr:hover {
            background: rgba(255, 255, 255, 0.1);
        }
        .btn {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            border: none;
            color: white;
            padding: 12px 24px;
            border-radius: 25px;
            cursor: pointer;
            font-size: 14px;
            margin: 5px;
            transition: all 0.3s ease;
        }
        .btn:hover {
            transform: translateY(-2px);
            box-shadow: 0 4px 15px rgba(0, 0, 0, 0.3);
        }
        .btn-danger {
            background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%);
        }
        .btn-success {
            background: linear-gradient(135deg, #27ae60 0%, #229954 100%);
        }
        .btn-group {
            text-align: center;
            margin-top: 15px;
        }
        .record-count {
            text-align: center;
            color: rgba(255, 255, 255, 0.8);
            font-size: 12px;
            margin-top: 10px;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🔐 RFID NFC 读卡器</h1>
        
        <div class="card">
            <div class="card-title">状态</div>
            <div>
                <span class="status-indicator"></span>
                <span class="status-text">等待读卡</span>
            </div>
        </div>
        
        <div class="card">
            <div class="card-title">当前卡片</div>
            <div id="uid" class="card-value">-- 等待刷卡 --</div>
            <div id="type" class="last-read"></div>
            <div id="time" class="last-read"></div>
        </div>
        
        <div class="card">
            <div class="card-title">读取记录</div>
            <div class="btn-group">
                <button class="btn btn-success" onclick="exportCSV()">📥 导出 CSV</button>
                <button class="btn btn-danger" onclick="clearRecords()">🗑️ 清空记录</button>
            </div>
            <div class="record-count">已记录 <span id="recordCount">0</span> / 50 条</div>
            <table class="history-table">
                <thead>
                    <tr>
                        <th>序号</th>
                        <th>UID</th>
                        <th>卡片类型</th>
                        <th>时间</th>
                    </tr>
                </thead>
                <tbody id="historyBody">
                </tbody>
            </table>
        </div>
        
        <div class="info-box">
            <strong>使用说明：</strong><br>
            • 将 NFC/RFID 卡片靠近 RC522 读卡器<br>
            • 卡片 UID 将显示在上方<br>
            • 数据每 0.5 秒自动更新<br>
            • 最多保存 50 条记录，新记录会覆盖旧记录
        </div>
    </div>
    
    <script>
        function updateUID() {
            var xhr = new XMLHttpRequest();
            xhr.onreadystatechange = function() {
                if (xhr.readyState == 4 && xhr.status == 200) {
                    var data = JSON.parse(xhr.responseText);
                    document.getElementById('uid').textContent = data.uid;
                    document.getElementById('type').textContent = data.type ? '卡片类型: ' + data.type : '';
                    document.getElementById('time').textContent = '最后读取: ' + data.time;
                }
            };
            xhr.open('GET', '/api/rfid', true);
            xhr.send();
        }
        
        function updateHistory() {
            var xhr = new XMLHttpRequest();
            xhr.onreadystatechange = function() {
                if (xhr.readyState == 4 && xhr.status == 200) {
                    var data = JSON.parse(xhr.responseText);
                    document.getElementById('recordCount').textContent = data.count;
                    var tbody = document.getElementById('historyBody');
                    tbody.innerHTML = '';
                    data.records.forEach(function(record) {
                        var row = tbody.insertRow();
                        row.insertCell(0).textContent = record.id;
                        row.insertCell(1).textContent = record.uid;
                        row.insertCell(2).textContent = record.type;
                        row.insertCell(3).textContent = record.time;
                    });
                }
            };
            xhr.open('GET', '/api/history', true);
            xhr.send();
        }
        
        function exportCSV() {
            window.location.href = '/api/export';
        }
        
        function clearRecords() {
            if (confirm('确定要清空所有记录吗？')) {
                var xhr = new XMLHttpRequest();
                xhr.onreadystatechange = function() {
                    if (xhr.readyState == 4 && xhr.status == 200) {
                        updateHistory();
                    }
                };
                xhr.open('POST', '/api/clear', true);
                xhr.send();
            }
        }
        
        setInterval(function() {
            updateUID();
            updateHistory();
        }, 500);
        updateUID();
        updateHistory();
    </script>
</body>
</html>
)HTML";

char lastCardType[32] = "";

void handleRoot() {
    server.send(200, "text/html", htmlPage);
}

void handleAPI() {
    String json = "{\"uid\":\"" + String(lastCardUID) + "\",\"type\":\"" + String(lastCardType) + "\",\"time\":\"";
    if (lastReadTime > 0) {
        json += getTimeString(lastReadTime);
    } else {
        json += "从未";
    }
    json += "\"}";
    server.send(200, "application/json", json);
}

void handleHistory() {
    String json = "{\"count\":" + String(recordCount) + ",\"records\":[";
    for (int i = 0; i < recordCount; i++) {
        int idx = (recordIndex - recordCount + i + MAX_RECORDS) % MAX_RECORDS;
        if (i > 0) json += ",";
        json += "{\"id\":" + String(cardHistory[idx].recordId);
        json += ",\"uid\":\"" + String(cardHistory[idx].uid) + "\"";
        json += ",\"type\":\"" + String(cardHistory[idx].type) + "\"";
        json += ",\"time\":\"" + getTimeString(cardHistory[idx].readTime) + "\"}";
    }
    json += "]}";
    server.send(200, "application/json", json);
}

void handleExport() {
    String csv = "\xEF\xBB\xBF序号,UID,卡片类型,时间\n";
    for (int i = 0; i < recordCount; i++) {
        int idx = (recordIndex - recordCount + i + MAX_RECORDS) % MAX_RECORDS;
        csv += String(cardHistory[idx].recordId) + ",";
        csv += String(cardHistory[idx].uid) + ",";
        csv += String(cardHistory[idx].type) + ",";
        csv += getTimeString(cardHistory[idx].readTime) + "\n";
    }
    server.sendHeader("Content-Disposition", "attachment; filename=rfid_records.csv");
    server.send(200, "text/csv; charset=utf-8", csv);
}

void handleClear() {
    recordCount = 0;
    recordIndex = 0;
    nextRecordId = 1;
    server.send(200, "application/json", "{\"status\":\"ok\"}");
}

void handleReset() {
    WiFiManager wifiManager;
    wifiManager.resetSettings();
    server.send(200, "text/html", "<html><head><meta charset='UTF-8'></head><body style='background:#1e1e2f;color:#fff;display:flex;justify-content:center;align-items:center;height:100vh;flex-direction:column;'><h2>🔄 配置已清除</h2><p>设备将重启并进入配网模式</p></body></html>");
    delay(500);
    ESP.restart();
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n启动 ESP32-C3 RFID Reader");

    SPI.begin(4, 5, 6, 7);
    mfrc522.PCD_Init();
    Serial.println("RC522 初始化完成");

    WiFiManager wifiManager;
    wifiManager.setConfigPortalTimeout(180);
    if (!wifiManager.autoConnect("ESP-Config", "12345678")) {
        Serial.println("配网失败或超时，重启...");
        ESP.restart();
        delay(1000);
    }

    Serial.println("Wi-Fi 已连接！");
    Serial.print("IP 地址: ");
    Serial.println(WiFi.localIP());

    server.on("/", handleRoot);
    server.on("/api/rfid", handleAPI);
    server.on("/api/history", handleHistory);
    server.on("/api/export", handleExport);
    server.on("/api/clear", HTTP_POST, handleClear);
    server.on("/reset", handleReset);
    server.begin();

    Serial.println("HTTP 服务器已启动");
    Serial.print("请访问: http://");
    Serial.println(WiFi.localIP());
}

void loop() {
    server.handleClient();

    if (!mfrc522.PICC_IsNewCardPresent()) {
        return;
    }

    if (!mfrc522.PICC_ReadCardSerial()) {
        return;
    }

    char uidStr[32] = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
        if (mfrc522.uid.uidByte[i] < 0x10) {
            strcat(uidStr, "0");
        }
        char hexByte[3];
        sprintf(hexByte, "%X", mfrc522.uid.uidByte[i]);
        strcat(uidStr, hexByte);
        if (i < mfrc522.uid.size - 1) {
            strcat(uidStr, " ");
        }
    }

    MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
    const char* typeName = getCardTypeName(piccType);

    strcpy(lastCardUID, uidStr);
    strcpy(lastCardType, typeName);
    lastReadTime = millis();

    addCardRecord(uidStr, typeName);

    Serial.print("卡片UID: ");
    Serial.print(uidStr);
    Serial.print(" 类型: ");
    Serial.println(typeName);

    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
}