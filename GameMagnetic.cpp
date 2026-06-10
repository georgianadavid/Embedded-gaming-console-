#include "GameMagnetic.h"
#include "LcdUtils.h"

extern Adafruit_ST7735 lcd;

static int ballY  = 48; 
static int offset = 0; //tunnel
bool magGameOver = false;
void playMagneticGame(Adafruit_ST7735 &lcd) {
    //hall sensor 
    int raw     = analogRead(HALL_PIN);
    int targetY = map(raw, 76, 893, 5, 91);
    targetY     = constrain(targetY, 5, 91);
    //smoothing 
    ballY       = (int)(ballY * 0.7) + (int)(targetY * 0.3);

    lcd.fillScreen(ST77XX_BLACK);
    for (int x = 0; x < 128; x++) {
        int topY    = 48 + (int)(sin((x + offset) * 0.05) * 15) - 30;
        int bottomY = 48 + (int)(sin((x + offset) * 0.05) * 15) + 30;
        lcd.drawPixel(x, topY,    ST77XX_WHITE);
        lcd.drawPixel(x, bottomY, ST77XX_WHITE);

        // 4. Colizion x=20
        if(x == 20) {
    if(ballY < topY || ballY > bottomY) {
        lcd.fillScreen(ST77XX_BLACK);
        lcd.setCursor(30, 35);
        lcd.setTextColor(ST77XX_RED);
        lcd.setTextSize(1);
        lcd.print("CRASH!");
        lcd.setCursor(10, 50);
        lcd.setTextColor(ST77XX_WHITE);
        lcd.print("Press UP to restart!");
        lcd.setCursor(10, 62);
        lcd.print("Press RIGHT to exit!");
        magGameOver = true;
        // Reset
        ballY  = 48;
        offset = 0;
        return;
    }
}
    }

    lcd.fillCircle(20, ballY, 3, ST77XX_RED);

    offset++;
    if (offset > 1000) offset = 0;
}