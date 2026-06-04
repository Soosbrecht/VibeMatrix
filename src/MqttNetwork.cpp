#include "MqttNetwork.h"
#include "Config.h"
#include "MatrixControl.h"
#if defined(ESP8266)
  #include <ESP8266WiFi.h>
#elif defined(ESP32)
  #include <WiFi.h>
#endif
#include <PubSubClient.h>
#include <ArduinoOTA.h>
#include <time.h>
#if defined(ESP8266)
  #include <TZ.h>
#endif
#include <FS.h>
#include <LittleFS.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>

using namespace Config;

char mqtt_server[40] = "";
char mqtt_port[6] = "1883";
char mqtt_user[40] = "";
char mqtt_pass[40] = "";

bool shouldSaveConfig = false;
WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastReconnectAttempt = 0;
unsigned long lastSensorPublish = 0;
const unsigned long sensorPublishInterval = 60000;

void saveConfigCallback() {
  Serial.println("Config changed, will save to FS.");
  shouldSaveConfig = true;
}

void configModeCallback(WiFiManager *myWiFiManager) {
  Serial.println("Entered config mode");
  last_text = "AP: " + myWiFiManager->getConfigPortalSSID() + " PW: vibe";
  updateDisplay();
}

void setup_wifi() {
  if (LittleFS.begin()) {
    if (LittleFS.exists("/config.json")) {
      File configFile = LittleFS.open("/config.json", "r");
      if (configFile) {
        size_t size = configFile.size();
        std::unique_ptr<char[]> buf(new char[size]);
        configFile.readBytes(buf.get(), size);
        DynamicJsonDocument json(1024);
        if (!deserializeJson(json, buf.get())) {
          if (json.containsKey("mqtt_server")) strlcpy(mqtt_server, json["mqtt_server"], sizeof(mqtt_server));
          if (json.containsKey("mqtt_port")) strlcpy(mqtt_port, json["mqtt_port"], sizeof(mqtt_port));
          if (json.containsKey("mqtt_user")) strlcpy(mqtt_user, json["mqtt_user"], sizeof(mqtt_user));
          if (json.containsKey("mqtt_pass")) strlcpy(mqtt_pass, json["mqtt_pass"], sizeof(mqtt_pass));
        }
        configFile.close();
      }
    }
  }

  WiFiManagerParameter custom_mqtt_server("server", "MQTT Server IP", mqtt_server, 40);
  WiFiManagerParameter custom_mqtt_port("port", "MQTT Port", mqtt_port, 6);
  WiFiManagerParameter custom_mqtt_user("user", "MQTT Username", mqtt_user, 40);
  WiFiManagerParameter custom_mqtt_pass("pass", "MQTT Password", mqtt_pass, 40);

  WiFiManager wifiManager;
  wifiManager.setSaveConfigCallback(saveConfigCallback);
  wifiManager.setAPCallback(configModeCallback);
  wifiManager.addParameter(&custom_mqtt_server);
  wifiManager.addParameter(&custom_mqtt_port);
  wifiManager.addParameter(&custom_mqtt_user);
  wifiManager.addParameter(&custom_mqtt_pass);

  if (!wifiManager.autoConnect("VibeMatrix-AP", "vibe")) {
    Serial.println("Failed to connect and hit timeout. Rebooting...");
    delay(3000);
    ESP.restart();
    delay(5000);
  }

  Serial.println("\nWiFi connected!");
  WiFi.mode(WIFI_STA);

  strcpy(mqtt_server, custom_mqtt_server.getValue());
  strcpy(mqtt_port, custom_mqtt_port.getValue());
  strcpy(mqtt_user, custom_mqtt_user.getValue());
  strcpy(mqtt_pass, custom_mqtt_pass.getValue());

  if (shouldSaveConfig) {
    DynamicJsonDocument json(1024);
    json["mqtt_server"] = mqtt_server;
    json["mqtt_port"] = mqtt_port;
    json["mqtt_user"] = mqtt_user;
    json["mqtt_pass"] = mqtt_pass;
    File configFile = LittleFS.open("/config.json", "w");
    serializeJson(json, configFile);
    configFile.close();
  }
  
#if defined(ESP8266)
  configTime(TZ_Europe_Berlin, "pool.ntp.org", "time.nist.gov");
#elif defined(ESP32)
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.nist.gov");
#endif
}

void setup_ota() {
  ArduinoOTA.setHostname("VibeMatrix");
  ArduinoOTA.onStart([]() { Serial.println("Start OTA update"); });
  ArduinoOTA.onEnd([]() { Serial.println("\nEnd OTA update"); });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) { Serial.printf("Progress: %u%%\r", (progress / (total / 100))); });
  ArduinoOTA.onError([](ota_error_t error) { Serial.printf("Error[%u]: \n", error); });
  ArduinoOTA.begin();
}

void callback(char* topic, byte* payload, unsigned int length) {
  if (strcmp(topic, mqtt_topic_graphic_set) == 0) {
    String graphicData = "<G"; for (unsigned int i = 0; i < length; i++) graphicData += (char)payload[i];
    sendAM004Command(graphicData); return;
  }
  if (strcmp(topic, mqtt_topic_euro_set) == 0) {
    String euroData = "<F"; for (unsigned int i = 0; i < length; i++) euroData += (char)payload[i];
    sendAM004Command(euroData); return;
  }

  String payloadStr; payloadStr.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) {
    char c = (char)payload[i]; if (c != '\r' && c != '\n') payloadStr += c;
  }
  
  Serial.printf("MQTT message on topic: %s -> %s\n", topic, payloadStr.c_str());
  
  if (strcmp(topic, mqtt_topic_text) == 0) { last_text = payloadStr; updateDisplay(); } 
  else if (strcmp(topic, mqtt_topic_color) == 0) {
    payloadStr.toLowerCase();
    if (payloadStr == "red") am004_color = "<CC>"; else if (payloadStr == "green") am004_color = "<CF>"; else if (payloadStr == "yellow") am004_color = "<CJ>"; else if (payloadStr == "orange") am004_color = "<CI>"; else if (payloadStr == "rainbow") am004_color = "<CS>";
    updateDisplay();
  }
  else if (strcmp(topic, mqtt_topic_animation) == 0) {
    payloadStr.toLowerCase();
    if (payloadStr == "immediate") am004_anim = "<FA>"; else if (payloadStr == "scroll_left") am004_anim = "<FE>"; else if (payloadStr == "scroll_right") am004_anim = "<FF>"; else if (payloadStr == "scroll_up") am004_anim = "<FI>"; else if (payloadStr == "scroll_down") am004_anim = "<FJ>"; else if (payloadStr == "snow") am004_anim = "<FL>"; else if (payloadStr == "twinkle") am004_anim = "<FM>"; else if (payloadStr == "random") am004_anim = "<FP>"; else if (payloadStr == "hold") am004_anim = "<FK>";
    updateDisplay();
  }
  else if (strcmp(topic, mqtt_topic_closing) == 0) {
    payloadStr.toLowerCase();
    if (payloadStr == "immediate") am004_close = "<FA>"; else if (payloadStr == "scroll_left") am004_close = "<FE>"; else if (payloadStr == "scroll_right") am004_close = "<FF>"; else if (payloadStr == "scroll_up") am004_close = "<FI>"; else if (payloadStr == "scroll_down") am004_close = "<FJ>"; else if (payloadStr == "snow") am004_close = "<FL>"; else if (payloadStr == "twinkle") am004_close = "<FM>"; else if (payloadStr == "random") am004_close = "<FP>"; else if (payloadStr == "hold") am004_close = "<FK>";
    updateDisplay();
  }
  else if (strcmp(topic, mqtt_topic_font) == 0) {
    payloadStr.toLowerCase();
    if (payloadStr == "default") am004_font = ""; else if (payloadStr == "5x7_normal") am004_font = "<AA>"; else if (payloadStr == "6x7_bold") am004_font = "<AB>"; else if (payloadStr == "4x7_narrow") am004_font = "<AC>";
    updateDisplay();
  }
  else if (strcmp(topic, mqtt_topic_speed) == 0) {
    int speed = payloadStr.toInt();
    if (speed == 0) am004_speed = "<Mq>"; else if (speed == 1) am004_speed = "<Ma>"; else if (speed == 2) am004_speed = "<MQ>"; else if (speed == 3) am004_speed = "<MA>";
    updateDisplay();
  }
  else if (strcmp(topic, mqtt_topic_pause) == 0) {
    int pause = payloadStr.toInt();
    if (pause == 0) am004_pause = "<WA>"; else if (pause == 1) am004_pause = "<WB>"; else if (pause == 2) am004_pause = "<WC>"; else if (pause == 3) am004_pause = "<WD>"; else if (pause == 4) am004_pause = "<WE>"; else if (pause == 5) am004_pause = "<WF>";
    updateDisplay();
  }
  else if (strcmp(topic, mqtt_topic_brightness) == 0) {
    int b = payloadStr.toInt();
    if (b == 0) sendAM004Command("<BD>"); else if (b == 1) sendAM004Command("<BC>"); else if (b == 2) sendAM004Command("<BB>"); else if (b == 3) sendAM004Command("<BA>");
  }
  else if (strcmp(topic, mqtt_topic_beep) == 0) { ring_bell = true; updateDisplay(); }
  else if (strcmp(topic, mqtt_topic_reset) == 0) { sendAM004Command("<D*>"); last_text = ""; }
  else if (strcmp(topic, mqtt_topic_id_set) == 0) { sendRawAM004("<ID>" + payloadStr + "<E>"); }
  else if (strcmp(topic, mqtt_topic_clock_sync) == 0) {
    time_t now = time(nullptr); struct tm* tm_info = localtime(&now);
    if (tm_info->tm_year > 100) { 
      char timeStr[20]; int am004_wday = tm_info->tm_wday == 0 ? 7 : tm_info->tm_wday;
      snprintf(timeStr, sizeof(timeStr), "<SC>%02d%02d%02d%02d%02d%02d%02d", tm_info->tm_year % 100, am004_wday, tm_info->tm_mon + 1, tm_info->tm_mday, tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec);
      sendAM004Command(String(timeStr)); Serial.println(String("Synced Matrix Clock to NTP: ") + timeStr);
    } else { Serial.println("NTP Time not yet synchronized! Wait a moment and try again."); }
  }
  else if (strcmp(topic, mqtt_topic_page_raw) == 0) { sendAM004Command(payloadStr); }
  else if (strcmp(topic, mqtt_topic_schedule_set) == 0) { sendAM004Command("<T" + payloadStr); }
  else if (strcmp(topic, mqtt_topic_page_delete) == 0) { if (payloadStr.length() >= 2) sendAM004Command("<DL" + payloadStr.substring(0,1) + "P" + payloadStr.substring(1) + ">"); }
  else if (strcmp(topic, mqtt_topic_schedule_delete) == 0) { sendAM004Command("<DT" + payloadStr + ">"); }
  else if (strcmp(topic, mqtt_topic_page_run) == 0) { sendAM004Command("<RP" + payloadStr + ">"); }
  else if (strcmp(topic, mqtt_topic_euro_recall) == 0) { sendAM004Command("<DU>"); }
  else if (strcmp(topic, mqtt_topic_cmd_clear) == 0) { last_text = " "; updateDisplay(); }
  else if (strcmp(topic, mqtt_topic_cmd_clock) == 0) { last_text = "<KT>"; updateDisplay(); }
  else if (strcmp(topic, mqtt_topic_cmd_date) == 0) { last_text = "<KD>"; updateDisplay(); }
  else if (strcmp(topic, mqtt_topic_target_page) == 0) {
    payloadStr.toUpperCase();
    if (payloadStr.length() > 0 && payloadStr[0] >= 'A' && payloadStr[0] <= 'Z') am004_target_page = payloadStr.substring(0, 1);
  }
  else if (strcmp(topic, mqtt_topic_run_sequence) == 0) { payloadStr.toUpperCase(); sendAM004Command("<RP" + payloadStr + ">"); }
  else if (strcmp(topic, mqtt_topic_cmd_delete_target) == 0) { sendAM004Command("<DL1P" + am004_target_page + ">"); last_text = ""; }
}

void publishAutoDiscovery() {
  String deviceJson = "\"availability_topic\": \"" + String(mqtt_topic_status) + "\", \"device\": {\"identifiers\": [\"vibematrix\"], \"name\": \"VibeMatrix\", \"manufacturer\": \"Custom\"}";
  String payload;
  
  #define PUB_ENT(type, id, name, topic, extra) \
    payload = "{\"name\": \"" name "\", " extra " \"unique_id\": \"vibematrix_" id "\", " + deviceJson + "}"; \
    client.publish("homeassistant/" type "/vibematrix/" id "/config", payload.c_str(), true);

  PUB_ENT("text", "text", "Display Text", mqtt_topic_text, "\"command_topic\": \"" + String(mqtt_topic_text) + "\", \"icon\": \"mdi:message-text\", ");
  PUB_ENT("select", "color", "Text Color", mqtt_topic_color, "\"command_topic\": \"" + String(mqtt_topic_color) + "\", \"options\": [\"red\", \"green\", \"yellow\", \"orange\", \"rainbow\"], \"icon\": \"mdi:palette\", ");
  PUB_ENT("select", "animation", "Animation", mqtt_topic_animation, "\"command_topic\": \"" + String(mqtt_topic_animation) + "\", \"options\": [\"immediate\", \"scroll_left\", \"scroll_right\", \"scroll_up\", \"scroll_down\", \"snow\", \"twinkle\", \"random\", \"hold\"], \"icon\": \"mdi:animation-play\", ");
  PUB_ENT("select", "closing_effect", "Closing Effect", mqtt_topic_closing, "\"command_topic\": \"" + String(mqtt_topic_closing) + "\", \"options\": [\"immediate\", \"scroll_left\", \"scroll_right\", \"scroll_up\", \"scroll_down\", \"snow\", \"twinkle\", \"random\", \"hold\"], \"icon\": \"mdi:animation-outline\", ");
  PUB_ENT("select", "font", "Font Size", mqtt_topic_font, "\"command_topic\": \"" + String(mqtt_topic_font) + "\", \"options\": [\"default\", \"5x7_normal\", \"6x7_bold\", \"4x7_narrow\"], \"icon\": \"mdi:format-font\", ");
  PUB_ENT("number", "speed", "Animation Speed", mqtt_topic_speed, "\"command_topic\": \"" + String(mqtt_topic_speed) + "\", \"min\": 0, \"max\": 3, \"step\": 1, \"icon\": \"mdi:speedometer\", ");
  PUB_ENT("number", "display_time", "Display Pause (0-5s)", mqtt_topic_pause, "\"command_topic\": \"" + String(mqtt_topic_pause) + "\", \"min\": 0, \"max\": 5, \"step\": 1, \"icon\": \"mdi:timer-sand\", ");
  PUB_ENT("number", "brightness", "Brightness", mqtt_topic_brightness, "\"command_topic\": \"" + String(mqtt_topic_brightness) + "\", \"min\": 0, \"max\": 3, \"step\": 1, \"icon\": \"mdi:brightness-6\", ");
  
  PUB_ENT("button", "beep", "Beep", mqtt_topic_beep, "\"command_topic\": \"" + String(mqtt_topic_beep) + "\", \"icon\": \"mdi:volume-high\", \"payload_press\": \"PRESS\", ");
  PUB_ENT("button", "reset", "Hard Reset (Wipes Memory)", mqtt_topic_reset, "\"command_topic\": \"" + String(mqtt_topic_reset) + "\", \"icon\": \"mdi:delete-alert\", \"payload_press\": \"PRESS\", ");
  PUB_ENT("button", "sync_clock", "Sync NTP Clock", mqtt_topic_clock_sync, "\"command_topic\": \"" + String(mqtt_topic_clock_sync) + "\", \"icon\": \"mdi:clock-sync\", \"payload_press\": \"PRESS\", ");
  PUB_ENT("button", "recall_euro", "Recall Euro Characters", mqtt_topic_euro_recall, "\"command_topic\": \"" + String(mqtt_topic_euro_recall) + "\", \"icon\": \"mdi:earth\", \"payload_press\": \"PRESS\", ");
  PUB_ENT("button", "clear_screen", "Clear Screen (Soft)", mqtt_topic_cmd_clear, "\"command_topic\": \"" + String(mqtt_topic_cmd_clear) + "\", \"icon\": \"mdi:monitor-off\", \"payload_press\": \"PRESS\", ");
  PUB_ENT("button", "show_clock", "Show Clock", mqtt_topic_cmd_clock, "\"command_topic\": \"" + String(mqtt_topic_cmd_clock) + "\", \"icon\": \"mdi:clock\", \"payload_press\": \"PRESS\", ");
  PUB_ENT("button", "show_date", "Show Date", mqtt_topic_cmd_date, "\"command_topic\": \"" + String(mqtt_topic_cmd_date) + "\", \"icon\": \"mdi:calendar\", \"payload_press\": \"PRESS\", ");
  PUB_ENT("button", "delete_target", "Delete Target Page", mqtt_topic_cmd_delete_target, "\"command_topic\": \"" + String(mqtt_topic_cmd_delete_target) + "\", \"icon\": \"mdi:file-document-remove\", \"payload_press\": \"PRESS\", ");

  PUB_ENT("select", "target_page", "Target Page (Save Slot)", mqtt_topic_target_page, "\"command_topic\": \"" + String(mqtt_topic_target_page) + "\", \"options\": [\"A\",\"B\",\"C\",\"D\",\"E\",\"F\",\"G\",\"H\",\"I\",\"J\",\"K\",\"L\",\"M\",\"N\",\"O\",\"P\",\"Q\",\"R\",\"S\",\"T\",\"U\",\"V\",\"W\",\"X\",\"Y\",\"Z\"], \"icon\": \"mdi:content-save-cog\", ");
  PUB_ENT("text", "run_sequence", "Run Page Sequence", mqtt_topic_run_sequence, "\"command_topic\": \"" + String(mqtt_topic_run_sequence) + "\", \"icon\": \"mdi:play-box-multiple\", ");

  PUB_ENT("sensor", "rssi", "WiFi Signal", mqtt_topic_rssi, "\"state_topic\": \"" + String(mqtt_topic_rssi) + "\", \"unit_of_measurement\": \"dBm\", \"device_class\": \"signal_strength\", \"entity_category\": \"diagnostic\", ");
  PUB_ENT("sensor", "uptime", "Uptime", mqtt_topic_uptime, "\"state_topic\": \"" + String(mqtt_topic_uptime) + "\", \"unit_of_measurement\": \"s\", \"device_class\": \"duration\", \"entity_category\": \"diagnostic\", ");
  PUB_ENT("sensor", "free_heap", "Free Memory", mqtt_topic_heap, "\"state_topic\": \"" + String(mqtt_topic_heap) + "\", \"unit_of_measurement\": \"B\", \"device_class\": \"data_size\", \"entity_category\": \"diagnostic\", ");
  PUB_ENT("sensor", "ip", "IP Address", mqtt_topic_ip, "\"state_topic\": \"" + String(mqtt_topic_ip) + "\", \"entity_category\": \"diagnostic\", ");
}

void reconnect() {
  if (millis() - lastReconnectAttempt > 5000) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "VibeMatrix-" + String(random(0xffff), HEX);
    
    ArduinoOTA.handle(); 
    bool connected = false;
    if (String(mqtt_user).length() > 0) {
      connected = client.connect(clientId.c_str(), mqtt_user, mqtt_pass, mqtt_topic_status, 0, true, "offline");
    } else {
      connected = client.connect(clientId.c_str(), mqtt_topic_status, 0, true, "offline");
    }

    if (connected) {
      Serial.println("connected");
      client.publish(mqtt_topic_status, "online", true);
      
      const char* subs[] = {mqtt_topic_text, mqtt_topic_color, mqtt_topic_animation, mqtt_topic_closing, mqtt_topic_pause, mqtt_topic_font, mqtt_topic_speed, mqtt_topic_brightness, mqtt_topic_beep, mqtt_topic_reset, mqtt_topic_id_set, mqtt_topic_clock_sync, mqtt_topic_page_raw, mqtt_topic_schedule_set, mqtt_topic_graphic_set, mqtt_topic_page_delete, mqtt_topic_schedule_delete, mqtt_topic_page_run, mqtt_topic_euro_set, mqtt_topic_euro_recall, mqtt_topic_cmd_clear, mqtt_topic_cmd_clock, mqtt_topic_cmd_date, mqtt_topic_target_page, mqtt_topic_run_sequence, mqtt_topic_cmd_delete_target};
      for(auto& t : subs) client.subscribe(t);
      
      publishAutoDiscovery();
    } else {
      Serial.printf("failed, rc=%d - will try again in 5 seconds\n", client.state());
    }
    lastReconnectAttempt = millis(); 
  }
}

void setup_network() {
  setup_wifi();
  setup_ota();
  client.setBufferSize(2048);
  client.setServer(mqtt_server, atoi(mqtt_port));
  client.setCallback(callback);
}

void loop_network() {
  ArduinoOTA.handle();
  if (!client.connected()) {
    reconnect();
  } else {
    client.loop();
    if (millis() - lastSensorPublish > sensorPublishInterval) {
      lastSensorPublish = millis();
      client.publish(mqtt_topic_rssi, String(WiFi.RSSI()).c_str());
      client.publish(mqtt_topic_uptime, String(millis() / 1000).c_str());
      client.publish(mqtt_topic_heap, String(ESP.getFreeHeap()).c_str());
      client.publish(mqtt_topic_ip, WiFi.localIP().toString().c_str());
    }
  }
}