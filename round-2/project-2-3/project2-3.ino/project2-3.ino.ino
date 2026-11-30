#include <WiFi.h>
#include <HTTPClient.h>

// ==========================================
// 1. 配置区域：请修改为你自己的信息
// ==========================================
const char* ssid = "shuang";        // 必须连接2.4G频段的Wi-Fi
const char* password = "zhendeshimalea";
String apiKey = "VCERNBWMXT547Z8W";       // 在ThingSpeak的API Keys页面获取



// 全局变量，存储解析后的温湿度
float currentTemp = 0.0;
float currentHumi = 0.0;

// 定时器变量，用于非阻塞上传
unsigned long lastUploadTime = 0;
const unsigned long uploadInterval = 30000; // 上传间隔30秒（ThingSpeak免费账户最快15秒）[reference:1]

void setup() {
  Serial.begin(115200);                  // 用于电脑端调试
  Serial2.begin(115200, SERIAL_8N1, 16, 17); // 与STM32通信，RX=16, TX=17
  
  // 连接Wi-Fi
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
  // 2. 接收并解析STM32发来的串口数据
  // ==========================================
  if (Serial2.available()) {
    // 读取一行数据，直到遇到换行符
    String data = Serial2.readStringUntil('\n');
    data.trim(); // 去除首尾空白字符
    
    // 查找关键标识符 "T:" 和 "H:"
    int tIndex = data.indexOf("T:");
    int hIndex = data.indexOf("H:");
    
    if (tIndex != -1 && hIndex != -1) {
      // 假设数据格式为 "T:25.5 H:60.2" 或 "T:25.5, H:60.2"
      // 截取温度值（从"T:"后两个字符开始，到空格或逗号前）
      int commaIndex = data.indexOf(',');
      int spaceIndex = data.indexOf(' ');
      
      // 根据实际数据格式，选择结束位置（这里以逗号或空格为界）
      int tEnd = (commaIndex != -1) ? commaIndex : spaceIndex;
      if (tEnd == -1) tEnd = data.length(); // 如果没有分隔符，取到末尾
      
      String tStr = data.substring(tIndex + 2, tEnd);
      // 截取湿度值（从"H:"后两个字符开始，到字符串末尾）
      String hStr = data.substring(hIndex + 2);
      
      currentTemp = tStr.toFloat();
      currentHumi = hStr.toFloat();
      
      Serial.print("解析成功 -> 温度: ");
      Serial.print(currentTemp);
      Serial.print(" C, 湿度: ");
      Serial.println(currentHumi);
    }
  }

  // ==========================================
  // 3. 定时向ThingSpeak上传数据
  // ==========================================
  if (millis() - lastUploadTime >= uploadInterval) {
    lastUploadTime = millis();
    
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      
      // 构造GET请求URL
      String url = "http://api.thingspeak.com/update?api_key=" + apiKey + 
                   "&field1=" + String(currentTemp) + 
                   "&field2=" + String(currentHumi);
      
      Serial.print("请求URL: ");
      Serial.println(url); // 打印URL，方便调试
      
      http.begin(url);
      int httpResponseCode = http.GET();
      
      if (httpResponseCode > 0) {
        Serial.print("数据上传成功，HTTP响应码: ");
        Serial.println(httpResponseCode);
      } else {
        Serial.print("上传失败，错误: ");
        Serial.println(httpResponseCode);
      }
      http.end(); // 释放资源
    }
  }
}
