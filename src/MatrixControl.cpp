#include "MatrixControl.h"
#include "Config.h"

#if defined(ESP8266)
  #include <SoftwareSerial.h>
  // Use INVERTED logic! The matrix expects RS232 levels.
  SoftwareSerial matrixSerial(Config::RX_PIN, Config::TX_PIN, true);
#elif defined(ESP32)
  #include <HardwareSerial.h>
  HardwareSerial matrixSerial(1); // ESP32 uses built-in Hardware UART 1
#endif

String last_text = "Ready!";
String am004_color = "";     
String am004_anim = "<FA>";  // Changed Default to Immediate
String am004_close = "<FK>"; 
String am004_speed = "<MA>"; 
String am004_font = "";      
String am004_pause = "<WA>"; 
bool ring_bell = false;      
String am004_target_page = "A"; 

void sendAM004Command(String dataPacket) {
  String idStr = "<ID00>"; 
  byte checksum = 0;
  for (unsigned int i = 0; i < dataPacket.length(); i++) {
    checksum ^= (byte)dataPacket[i];
  }
  char csStr[3];
  snprintf(csStr, sizeof(csStr), "%02X", checksum);
  String fullPacket = idStr + dataPacket + String(csStr) + "<E>";
  matrixSerial.print(fullPacket);
  Serial.println("Sent AM004 Packet: " + fullPacket);
}

void sendRawAM004(String rawPacket) {
  matrixSerial.print(rawPacket);
}

void updateDisplay() {
  if (last_text.length() == 0) return;
  String bell_str = ring_bell ? "<BB>" : "";
  ring_bell = false; 
  String packet = "<L1><P" + am004_target_page + ">" + am004_anim + am004_speed + am004_pause + am004_close + am004_font + am004_color + bell_str + last_text;
  sendAM004Command(packet);
  sendAM004Command("<RP" + am004_target_page + ">"); 
}

void setup_matrix() {
#if defined(ESP8266)
  matrixSerial.begin(9600);
#elif defined(ESP32)
  matrixSerial.begin(9600, SERIAL_8N1, Config::RX_PIN, Config::TX_PIN, true); // 'true' applies RS232 logic inversion natively!
#endif
}

void loop_matrix() {
  if (matrixSerial.available()) {
    Serial.print("Matrix Reply: ");
    while (matrixSerial.available()) Serial.write(matrixSerial.read());
    Serial.println();
  }
}