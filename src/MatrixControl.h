#pragma once
#include <Arduino.h>

extern String last_text;
extern String am004_color;
extern String am004_anim;
extern String am004_close;
extern String am004_speed;
extern String am004_font;
extern String am004_pause;
extern bool ring_bell;
extern String am004_target_page;

void setup_matrix();
void loop_matrix();

void sendAM004Command(String dataPacket);
void sendRawAM004(String rawPacket);
void updateDisplay();