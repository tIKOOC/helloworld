#include <WiFi.h>
#include <WebSocketsClient.h>
#include <driver/i2s.h>

// WiFi credentials - UPDATE THESE
const char* ssid = "GGWP";
const char* password = "12345678";

// WebSocket server details
const char* websocket_server = "192.168.103.142";
const int websocket_port = 3000;
const char* websocket_path = "/esp32";

WebSocketsClient webSocket;

// I2S configuration for audio capture
#define I2S_WS 25
#define I2S_SD 33
#define I2S_SCK 32
#define I2S_PORT I2S_NUM_0
#define I2S_SAMPLE_RATE 16000
#define I2S_SAMPLE_BITS 16
#define I2S_READ_LEN (16 * 1024)
#define RECORD_TIME 5
#define I2S_CHANNEL_NUM 1

bool isRecording = false;
bool isConnected = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("🚀 ESP32 Audio WebSocket Client Starting...");
  
  // Initialize WiFi
  connectToWiFi();
  
  // Initialize I2S for audio recording
  setupI2S();
  
  // Initialize WebSocket
  setupWebSocket();
}

void loop() {
  webSocket.loop();
  
  if (isConnected) {
    recordAndSendAudio();
  } else {
    Serial.println("⚠️ WebSocket not connected, retrying...");
    delay(1000);
  }
}

void connectToWiFi() {
  Serial.print("🔌 Connecting to WiFi: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.print("✅ WiFi Connected! IP: ");
  Serial.println(WiFi.localIP());
}

void setupI2S() {
  Serial.println("🎤 Setting up I2S microphone...");
  
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = I2S_SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };
  
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_SD
  };
  
  esp_err_t result = i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  if (result != ESP_OK) {
    Serial.printf("❌ Failed to install I2S driver: %d\n", result);
    return;
  }
  
  result = i2s_set_pin(I2S_PORT, &pin_config);
  if (result != ESP_OK) {
    Serial.printf("❌ Failed to set I2S pins: %d\n", result);
    return;
  }
  
  Serial.println("✅ I2S microphone initialized");
}

void setupWebSocket() {
  Serial.printf("🔗 Connecting to WebSocket: ws://%s:%d%s\n", 
                websocket_server, websocket_port, websocket_path);
  
  webSocket.begin(websocket_server, websocket_port, websocket_path);
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(5000);
}

void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.printf("❌ WebSocket disconnected (reason: %u)\n", type);
      isConnected = false;
      break;
      
    case WStype_CONNECTED:
      Serial.printf("✅ WebSocket connected to: %s\n", payload);
      isConnected = true;
      break;
      
    case WStype_TEXT:
      Serial.printf("📨 Received text: %s\n", payload);
      break;
      
    case WStype_BIN:
      Serial.printf("📦 Received binary data (%u bytes)\n", length);
      break;
      
    case WStype_ERROR:
      Serial.printf("🚨 WebSocket error: %s\n", payload);
      isConnected = false;
      break;
      
    default:
      break;
  }
}

void recordAndSendAudio() {
  static uint32_t lastSendTime = 0;
  uint32_t currentTime = millis();
  
  // Send audio every 100ms (adjust as needed)
  if (currentTime - lastSendTime >= 100) {
    size_t bytesRead = 0;
    uint8_t i2s_read_buff[512]; // Small buffer for streaming
    
    esp_err_t result = i2s_read(I2S_PORT, (void*)i2s_read_buff, sizeof(i2s_read_buff), &bytesRead, 100);
    
    if (result == ESP_OK && bytesRead > 0) {
      // Send audio data via WebSocket
      webSocket.sendBIN(i2s_read_buff, bytesRead);
      
      // Debug output occasionally
      static uint32_t packetCount = 0;
      packetCount++;
      if (packetCount % 50 == 0) {
        Serial.printf("📊 Sent %u audio packets (%u bytes each)\n", packetCount, bytesRead);
      }
    } else {
      Serial.printf("⚠️ I2S read failed: %d, bytes: %u\n", result, bytesRead);
    }
    
    lastSendTime = currentTime;
  }
}