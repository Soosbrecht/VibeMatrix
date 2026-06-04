#pragma once
#include <Arduino.h>

namespace Config {
#if defined(ESP8266)
    // --- Wemos D1 Mini Pins ---
    constexpr int RX_PIN = D1; // ESP RX (Receives from Board TX)
    constexpr int TX_PIN = D2; // ESP TX (Sends to Board RX)
#elif defined(ESP32)
    // --- ESP32 Pins ---
    constexpr int RX_PIN = 16; // ESP RX (Receives from Board TX)
    constexpr int TX_PIN = 17; // ESP TX (Sends to Board RX)
#endif

    // --- MQTT Topics ---
    constexpr const char* mqtt_topic_text = "vibematrix/text";
    constexpr const char* mqtt_topic_color = "vibematrix/color";
    constexpr const char* mqtt_topic_animation = "vibematrix/animation";
    constexpr const char* mqtt_topic_speed = "vibematrix/speed";
    constexpr const char* mqtt_topic_brightness = "vibematrix/brightness";
    constexpr const char* mqtt_topic_beep = "vibematrix/beep";
    constexpr const char* mqtt_topic_reset = "vibematrix/reset";
    constexpr const char* mqtt_topic_rssi = "vibematrix/sensor/rssi";
    constexpr const char* mqtt_topic_uptime = "vibematrix/sensor/uptime";
    constexpr const char* mqtt_topic_heap = "vibematrix/sensor/free_heap";
    constexpr const char* mqtt_topic_ip = "vibematrix/sensor/ip";
    constexpr const char* mqtt_topic_status = "vibematrix/status";
    constexpr const char* mqtt_topic_id_set = "vibematrix/command/id_set";
    constexpr const char* mqtt_topic_clock_sync = "vibematrix/command/clock_sync";
    constexpr const char* mqtt_topic_page_raw = "vibematrix/command/page_raw";
    constexpr const char* mqtt_topic_schedule_set = "vibematrix/command/schedule_set";
    constexpr const char* mqtt_topic_graphic_set = "vibematrix/command/graphic_set";
    constexpr const char* mqtt_topic_page_delete = "vibematrix/command/page_delete";
    constexpr const char* mqtt_topic_schedule_delete = "vibematrix/command/schedule_delete";
    constexpr const char* mqtt_topic_page_run = "vibematrix/command/page_run";
    constexpr const char* mqtt_topic_euro_set = "vibematrix/command/euro_set";
    constexpr const char* mqtt_topic_euro_recall = "vibematrix/command/euro_recall";
    constexpr const char* mqtt_topic_cmd_clear = "vibematrix/command/clear";
    constexpr const char* mqtt_topic_cmd_clock = "vibematrix/command/show_clock";
    constexpr const char* mqtt_topic_cmd_date = "vibematrix/command/show_date";
    constexpr const char* mqtt_topic_font = "vibematrix/font";
    constexpr const char* mqtt_topic_pause = "vibematrix/display_time";
    constexpr const char* mqtt_topic_closing = "vibematrix/closing_effect";
    constexpr const char* mqtt_topic_target_page = "vibematrix/target_page";
    constexpr const char* mqtt_topic_run_sequence = "vibematrix/run_sequence";
    constexpr const char* mqtt_topic_cmd_delete_target = "vibematrix/command/delete_target";
}