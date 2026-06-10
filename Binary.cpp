#include "Binary.h"
#include "LcdUtils.h"
#include "Adafruit_ST7735.h"

extern Adafruit_ST7735 lcd;

/***************************************************************************************************
 *                          BINARY GAME — local varibles
 ***************************************************************************************************/
uint8_t  binaryState     = BINARY_IDLE;
uint8_t  binaryLevel     = 1;
uint16_t binaryScore     = 0;
uint8_t  binaryLives     = 3;
uint8_t  binaryTarget    = 0;
uint8_t  binaryBits[5]   = {0};
uint8_t  binaryBitCount  = 0;
uint8_t  binaryBitIdx    = 0;
uint8_t  binaryRounds    = 0;

/***************************************************************************************************
 *                          Functions
 *                          
 ***************************************************************************************************/

void Binary_showIntro(void) {
    LcdUtils_clearScreen();
    
    LcdUtils_setCursor(20, 0);
    LcdUtils_printLine("BINARY GAME", GREEN, FONT_DEFAULT);

    lcd.drawRect(48, 18, 34, 16, ST77XX_GREEN);
    LcdUtils_setCursor(50, 20);
    LcdUtils_printLine("START", GREEN, FONT_DEFAULT);

    lcd.drawRect(8, 38, 20, 16, ST77XX_BLUE);
    LcdUtils_setCursor(13, 40);
    LcdUtils_printLine("0", BLUE, FONT_DEFAULT);

    lcd.drawRect(100, 38, 20, 16, ST77XX_BLUE);
    LcdUtils_setCursor(105, 40);
    LcdUtils_printLine("1", BLUE, FONT_DEFAULT);

    LcdUtils_setCursor(0, 78);
    LcdUtils_printLine("Convert the shown", WHITE, FONT_DEFAULT);
    LcdUtils_setCursor(0, 88);
    LcdUtils_printLine("number to binary!", WHITE, FONT_DEFAULT);
}

void Binary_startGame(void) {
    binaryState  = BINARY_PLAYING;
    binaryScore  = 0;
    binaryLevel  = 1;
    binaryLives  = 3;
    binaryRounds = 0;
    Binary_nextRound();
}

void Binary_nextRound(void) {
    // level 1-3: numbers 1-15 (4 b), level 4+: 1-30 (5 b)
    uint8_t maxVal = (binaryLevel <= 3) ? 15 : 30;
    binaryTarget   = (uint8_t)random(1, maxVal + 1);
    binaryBitCount = (binaryTarget > 15) ? 5 : 4;
    binaryBitIdx   = 0;
    memset(binaryBits, 0xFF, sizeof(binaryBits)); 

    binaryState = BINARY_PLAYING;
    Binary_renderGame();
}

void Binary_renderGame(void) {
    LcdUtils_clearScreen();

    char buf[24];
    sprintf(buf, "LEVEL%d %d%c  %dpt", binaryLevel, binaryLives, '\3', binaryScore);
    LcdUtils_setCursor(0, 0);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);
    
    char numBuf[6];
    itoa(binaryTarget, numBuf, 10);
    LcdUtils_setCursor(50, 14);
    LcdUtils_printLine(numBuf, WHITE, FONT_FREE_MONO_9PT);

    uint8_t startX = (128 - binaryBitCount * 20) / 2;
  
    for (uint8_t i = 0; i < binaryBitCount; i++) {
        uint16_t color;
        if (i == binaryBitIdx) {
            color = YELLOW;
            lcd.drawRect(startX + i * 20, 40, 18, 18, YELLOW);
        } else if (binaryBits[i] != 0xFF) {
            color = GREEN;
            lcd.drawRect(startX + i * 20, 40, 18, 18, GREEN);
        } else {
            color = ST77XX_GRAY;
            lcd.drawRect(startX + i * 20, 40, 18, 18, ST77XX_GRAY);
        }

        if (binaryBits[i] != 0xFF) {
            
            lcd.setCursor(startX + i * 20 + 5, 52); 
            lcd.setTextColor(color);
            lcd.print((char)('0' + binaryBits[i]));
        }
    }

}

void Binary_submitBit(uint8_t bit) {
    if (binaryState != BINARY_PLAYING) return;
    if (binaryBitIdx >= binaryBitCount) return;

    binaryBits[binaryBitIdx] = bit;
    binaryBitIdx++;

    if (binaryBitIdx >= binaryBitCount) {
        Binary_checkAnswer();
    } else {
        Binary_renderGame();
    }
}

void Binary_checkAnswer(void) {
    //right answer
    uint8_t correct[5];
    uint8_t tmp = binaryTarget;
    for (int8_t i = binaryBitCount - 1; i >= 0; i--) {
        correct[i] = tmp & 1;
        tmp >>= 1;
    }

    bool ok = true;
    for (uint8_t i = 0; i < binaryBitCount; i++) {
        if (binaryBits[i] != correct[i]) { ok = false; break; }
    }

    if (ok) {
        binaryScore  += binaryLevel * 10;
        binaryRounds++;
        binaryState   = BINARY_CORRECT;
        tone(3,1000,1000);
        
        LcdUtils_clearScreen();
        LcdUtils_setCursor(22, 9);
        LcdUtils_printLine("LEVEL", GREEN, FONT_FREE_MONO_9PT);
        LcdUtils_setCursor(18, 23);
        LcdUtils_printLine("COMPLETE!", GREEN, FONT_FREE_MONO_9PT);

        char buf[18];
        char binStr[7] = {0};
        for (uint8_t i = 0; i < binaryBitCount; i++)
            binStr[i] = '0' + correct[i];
        sprintf(buf, "%d = %s", binaryTarget, binStr);
        LcdUtils_setCursor(0, 35);
        LcdUtils_printLine(buf, WHITE, FONT_DEFAULT);

        char scorBuf[16];
        sprintf(scorBuf, "+%d points", binaryLevel * 10);
        LcdUtils_setCursor(0, 59);
        LcdUtils_printLine(scorBuf, YELLOW, FONT_DEFAULT);

        LcdUtils_setCursor(0, 72);
        LcdUtils_printLine("Press UP to continue!", GREEN, FONT_DEFAULT);

        LcdUtils_setCursor(0, 80);
        LcdUtils_printLine("Press right to exit!", GREEN, FONT_DEFAULT);

        // new level
        if (binaryRounds >= BINARY_ROUNDS_PER_LEVEL) {
            binaryState = BINARY_LEVELUP;
            Binary_levelUp();
        }

    } else {
        binaryLives--;
        binaryState = (binaryLives > 0) ? BINARY_WRONG : BINARY_GAMEOVER;
        tone(3,3000,1000); 
        ledOffTime = millis();
        LcdUtils_clearScreen();
        LcdUtils_setCursor(25, 8);
        LcdUtils_printLine("WRONG!", 0x001F, FONT_FREE_MONO_9PT);//red

        // right answer
        char binStr[7] = {0};
        for (uint8_t i = 0; i < binaryBitCount; i++)
            binStr[i] = '0' + correct[i];
        char buf[18];
        sprintf(buf, "%d = %s", binaryTarget, binStr);
        LcdUtils_setCursor(0, 30);
        LcdUtils_printLine(buf, GRAY, FONT_DEFAULT);

        if (binaryLives > 0) {
            char livesBuf[16];
            sprintf(livesBuf, "%d vieti ramase", binaryLives);
            LcdUtils_setCursor(0, 48);
            LcdUtils_printLine(livesBuf, YELLOW, FONT_DEFAULT);
            LcdUtils_setCursor(0, 65);
            LcdUtils_printLine("Press Up to continue!", GREEN, FONT_DEFAULT);
        } else {
            LcdUtils_setCursor(0, 48);
            LcdUtils_printLine("GAME OVER!", 0xF800, FONT_DEFAULT);//red
            char scorFinal[16];
            sprintf(scorFinal, "Score: %d", binaryScore);
            LcdUtils_setCursor(0, 62);
            LcdUtils_printLine(scorFinal, WHITE, FONT_DEFAULT);
            LcdUtils_setCursor(0, 76);
            LcdUtils_printLine("Press Up to start again!", GRAY, FONT_DEFAULT);
        }
    }
}

void Binary_levelUp(void) {
    binaryLevel++;
    binaryRounds = 0;

    LcdUtils_clearScreen();
    char buf[16];
    sprintf(buf, "LEVEL %d!", binaryLevel);
    LcdUtils_setCursor(20, 10);
    LcdUtils_printLine(buf, YELLOW, FONT_FREE_MONO_9PT);

    LcdUtils_setCursor(0, 35);
    if (binaryLevel > 3)
        LcdUtils_printLine("Numere <= 30", WHITE, FONT_DEFAULT);
    else
        LcdUtils_printLine("Numere <= 15", WHITE, FONT_DEFAULT);

    char scorBuf[16];
    sprintf(scorBuf, "Score: %d", binaryScore);
    LcdUtils_setCursor(0, 50);
    LcdUtils_printLine(scorBuf, GREEN, FONT_DEFAULT);

    LcdUtils_setCursor(0, 68);
    LcdUtils_printLine("Press Up to continue!", GREEN, FONT_DEFAULT);

    binaryState = BINARY_LEVELUP;
}