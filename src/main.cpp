#include <Arduino.h>
#include "Config.h"
#include "MatrixControl.h"
#include "MqttNetwork.h"

void setup() {
  Serial.begin(115200); 
  setup_matrix(); 

  Serial.println("Waiting 5s for Matrix to boot...");
  delay(5000);

  Serial.println("Wiping factory schedules...");
  sendAM004Command("<D*>");
  
  Serial.println("Waiting 5s for Matrix to reboot after memory wipe...");
  delay(5000);

  Serial.println("Initializing Clock...");
  sendAM004Command("<SC>24010101120000");
  delay(200);

  sendAM004Command("<RPA>"); 

  last_text = "Connecting...";
  updateDisplay();

  setup_network();
  
  Serial.println("Sending initial Basic Test to Matrix...");
  last_text = "WiFi OK!";
  updateDisplay(); 
  delay(100);
}

void loop() {
  loop_network();
  loop_matrix();
}