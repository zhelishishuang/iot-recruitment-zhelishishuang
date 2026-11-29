#include <WiFi.h>
#include <HTTPClient.h>

// ==========================================
// 1. 配置区域：请修改为你自己的信息
// ==========================================
const char* ssid = "shuang";        
const char* password = "zhendeshimalea";

// 写入用的 Key（上传温湿度）
String writeApiKey = "VCERNBWMXT547Z8W"; 
// 读取用的 Key（获取控制指令，在 API Keys 页面找 Read API Key）
String readApiKey = "ZUV1GWLSSKT0SM80";   
// 你的 Channel ID（就是一串数字，在 Channel Settings 里看）
String channelID = "3564532";      

// 声明串口2，用于与STM32通信 (RX=16, TX=17)
// 如果你之前删掉了 HardwareSerial Serial2(2); 这行，那就保持删掉的状态。
// 新版ESP32库默认有 Serial2，直接用即可。

// 全局变量
float currentTemp = 0.0;
float currentHumi = 0.0;

// 上传数据的定时器（任务三）
unsigned long lastUploadTime = 0;
const unsigned long uploadInterval = 30000; // 上传间隔 30 秒

// ⚠️ 新增：读取指令的定时器与状态机（任务四）
unsigned long lastReadTime = 0;
const unsigned long readInterval = 20000;   // 读取间隔 20 秒（防止频繁请求被云端封禁）
char lastCmd = ' ';                         // 记录上一次的指令，防止重复执行

void setup() {
  Serial.begin(115200);                  
  Serial2.begin(115200, SERIAL_8N1, 16, 17); 
  
  WiFi.begin(ssid, password);
  Serial.print("正在连接Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi连接成功！");
}

void loop() {
  // ==========================================
  // 任务A：解析STM32发来的串口数据（保持不变）
  // ==========================================
  if (Serial2.available()) {
    String data = Serial2.readStringUntil('\n');
    data.trim(); 
    
    int tIndex = data.indexOf("T:");
    int hIndex = data.indexOf("H:");
    
    if (tIndex != -1 && hIndex != -1) {
      int commaIndex = data.indexOf(',');
      int spaceIndex = data.indexOf(' ');
      int tEnd = (commaIndex != -1) ? commaIndex : spaceIndex;
      if (tEnd == -1) tEnd = data.length(); 
      
      String tStr = data.substring(tIndex + 2, tEnd);
      String hStr = data.substring(hIndex + 2);
      
      currentTemp = tStr.toFloat();
      currentHumi = hStr.toFloat();
    }
  }

  // ==========================================
  // 任务B：每 30 秒向 ThingSpeak 上传温湿度（保持不变）
  // ==========================================
  if (millis() - lastUploadTime >= uploadInterval) {
    lastUploadTime = millis();
    
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      String url = "http://api.thingspeak.com/update?api_key=" + writeApiKey + 
                   "&field1=" + String(currentTemp) + 
                   "&field2=" + String(currentHumi);
      
      http.begin(url);
      int httpResponseCode = http.GET();
      if (httpResponseCode > 0) {
        Serial.println("数据上传成功");
      }
      http.end(); 
    }
  }

  // ==========================================
  // ⚠️ 任务C：每 20 秒向云端读取指令并下发给 STM32（新增）
  // ==========================================
  if (millis() - lastReadTime >= readInterval) {
    lastReadTime = millis();
    
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      // 获取 Field 3 的最新一条数据
      String url = "http://api.thingspeak.com/channels/" + channelID + "/fields/3/last.json?api_key=" + readApiKey;
      
      http.begin(url);
      int httpResponseCode = http.GET();
      
      if (httpResponseCode == 200) {
        String payload = http.getString(); 
        // 云端返回的格式类似：{"field3":"1",...}
        
        // 解析出 "field3" 后面的值
        int idx = payload.indexOf("\"field3\":\"");
        if (idx != -1) {
          char currentCmd = payload.charAt(idx + 10); // 提取 '1' 或 '0'
          
          // 状态机：只有指令发生变化时，才发给 STM32
          if (currentCmd != lastCmd) {
            Serial2.print(currentCmd); // 发给STM32
            lastCmd = currentCmd;      // 更新状态记忆
            Serial.print("发现新指令，下发给STM32: ");
            Serial.println(currentCmd);
          }
        }
      } else {
        Serial.print("读取云端指令失败，HTTP响应码: ");
        Serial.println(httpResponseCode);
      }
      http.end();
    }
  }
}