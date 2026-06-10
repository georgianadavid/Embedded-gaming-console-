#ifndef GAME_MAGNETIC_H
#define GAME_MAGNETIC_H

#include <Arduino.h>
#include "Adafruit_ST7735.h"

#define HALL_PIN A3
#define MENU_MAIN 0U

extern unsigned int CurrentMenu;
extern bool magGameOver;

void playMagneticGame(Adafruit_ST7735 &lcd);

#endif