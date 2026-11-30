#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// ===================== 1. 需要填写的连接信息 =====================
const char* WIFI_SSID     = "ssss";
const char* WIFI_PASSWORD = "12345678";

// EMQX Cloud 部署概览中的 MQTT 连接地址（不带 mqtt:// 或 https://）
const char* MQTT_HOST = "q31e3e6a.ala.cn-hangzhou.emqxsl.cn";
const uint16_t MQTT_PORT = 8883;  // Serverless 的 MQTT over TLS 端口

// 填写 EMQX「访问控制 -> 客户端认证」中创建的用户名和密码
const char* MQTT_USERNAME = "ssss";
const char* MQTT_PASSWORD = "wxy052800";

// ===================== 2. MQTT 主题 =====================
const char* TOPIC_TELEMETRY = "devices/temp01/telemetry";
const char* TOPIC_COMMAND   = "devices/temp01/command";

// ===================== 3. DigiCert Global Root G2 CA 证书 =====================
// 来自你上传的 emqxsl-ca.crt；用于验证 EMQX TLS 服务器证书
static const char* ROOT_CA PROGMEM = R"CERT(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)CERT";

// ===================== 4. 网络与 MQTT 对象 =====================
WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);

// ===================== 5. STM32 串口与温湿度数据 =====================
// ESP32 RX2=GPIO16（接 STM32 PA9/TX）
// ESP32 TX2=GPIO17（接 STM32 PA10/RX）
char uartLine[100];
size_t uartIndex = 0;
float currentTemp = 0.0f;
float currentHumi = 0.0f;
bool hasSensorData = false;

unsigned long lastPublishTime = 0;
const unsigned long PUBLISH_INTERVAL = 30000;
unsigned long lastMqttAttempt = 0;
const unsigned long MQTT_RETRY_INTERVAL = 5000;

// ===================== 6. MQTT 收到命令时的回调 =====================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  if (strcmp(topic, TOPIC_COMMAND) != 0 || length == 0) return;

  // 只接受单字符命令 0、1、2
  char cmd = (char)payload[0];
  if (cmd != '0' && cmd != '1' && cmd != '2') {
    Serial.println("收到无效命令，忽略");
    return;
  }

  Serial.print("收到 MQTT 控制命令：");
  Serial.println(cmd);
  Serial2.write(cmd);  // 转发给 STM32，保持原有 UART 协议
}

// ===================== 7. 连接 Wi-Fi =====================
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("正在连接 Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }

  Serial.println();
  Serial.print("Wi-Fi 已连接，IP：");
  Serial.println(WiFi.localIP());
}

// ===================== 8. 连接 EMQX Broker =====================
void reconnectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqttClient.connected()) return;
  if (millis() - lastMqttAttempt < MQTT_RETRY_INTERVAL) return;
  lastMqttAttempt = millis();

  // 生成本设备唯一 Client ID，避免与 MQTTX 或其他设备冲突
  uint64_t chipId = ESP.getEfuseMac();
  char clientId[40];
  snprintf(clientId, sizeof(clientId), "ESP32-temp01-%04X%08X",
           (uint16_t)(chipId >> 32), (uint32_t)chipId);

  Serial.print("正在连接 EMQX...");
  if (mqttClient.connect(clientId, MQTT_USERNAME, MQTT_PASSWORD)) {
    Serial.println("连接成功");
    if (mqttClient.subscribe(TOPIC_COMMAND, 0)) {
      Serial.print("已订阅：");
      Serial.println(TOPIC_COMMAND);
    } else {
      Serial.println("订阅 command 主题失败");
    }
  } else {
    Serial.print("MQTT 连接失败，状态码：");
    Serial.println(mqttClient.state());
  }
}

// ===================== 9. 解析 STM32 发来的串口行 =====================
void parseUartLine(char* line) {
  char* t = strstr(line, "T:");
  char* h = strstr(line, "H:");
  if (t == nullptr || h == nullptr) return;

  currentTemp = atof(t + 2);
  currentHumi = atof(h + 2);
  hasSensorData = true;

  Serial.print("STM32 温度：");
  Serial.print(currentTemp, 1);
  Serial.print(" C，湿度：");
  Serial.print(currentHumi, 1);
  Serial.println(" %");
}

void readStm32Uart() {
  while (Serial2.available() > 0) {
    char c = (char)Serial2.read();

    if (c == '\n') {
      uartLine[uartIndex] = '\0';
      parseUartLine(uartLine);
      uartIndex = 0;
    } else if (c != '\r') {
      if (uartIndex < sizeof(uartLine) - 1) {
        uartLine[uartIndex++] = c;
      } else {
        // 行过长，丢弃本行，避免数组越界
        uartIndex = 0;
      }
    }
  }
}

// ===================== 10. MQTT 发布温湿度 =====================
void publishTelemetry() {
  if (!mqttClient.connected() || !hasSensorData) return;

  char payload[96];
  snprintf(payload, sizeof(payload),
           "{\"temperature\":%.1f,\"humidity\":%.1f}",
           currentTemp, currentHumi);

  if (mqttClient.publish(TOPIC_TELEMETRY, payload)) {
    Serial.print("温湿度已发布到 ");
    Serial.print(TOPIC_TELEMETRY);
    Serial.print("：");
    Serial.println(payload);
  } else {
    Serial.println("温湿度 MQTT 发布失败");
  }
}

// ===================== 11. 初始化 =====================
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17);

  // 避免串口读取等待过久；本程序采用逐字符非阻塞解析
  Serial2.setTimeout(100);

  secureClient.setCACert(ROOT_CA);
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setKeepAlive(30);
  mqttClient.setSocketTimeout(10);
  mqttClient.setBufferSize(512);

  connectWiFi();
  Serial.println("ESP32 MQTT 程序启动完成");
}

// ===================== 12. 主循环 =====================
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long lastWiFiRetry = 0;
    if (millis() - lastWiFiRetry >= 5000) {
      lastWiFiRetry = millis();
      Serial.println("Wi-Fi 断开，尝试重连...");
      WiFi.reconnect();
    }
  } else {
    reconnectMqtt();
  }

  if (mqttClient.connected()) {
    mqttClient.loop();  // 必须经常调用，才能及时处理订阅消息
  }

  readStm32Uart();

  if (millis() - lastPublishTime >= PUBLISH_INTERVAL) {
    lastPublishTime = millis();
    publishTelemetry();
  }
}
