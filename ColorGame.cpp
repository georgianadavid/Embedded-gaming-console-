#include "ColorGame.h"
#include "LcdUtils.h"
#include "Adafruit_ST7735.h"


extern Adafruit_ST7735 lcd;

/***************************************************************************************************
 *                          COLOR GAME — colors
 ***************************************************************************************************/

const char* CG_COLOR_NAMES[] = {
    "RED", "GREEN", "BLUE", "YELLOW", "WHITE", "CYAN"
};

const uint16_t CG_COLOR_VALUES[] = {
    0x001F,    // RED
    0x07E0,    // GREEN
    0xF800,    // BLUE
    0xFFE0,    // YELLOW
    0xFFFF,    // WHITE
    0x07FF     // CYAN
};


const uint16_t CG_BG_COLORS[] = {
    0xFFE0,    //  YELLOW
    0x001F,    //  RED
    0x07E0,    //  GREEN
    0xF800,    //  BLUE
    0x07FF,    //  CYAN
    0xFC1F     //  MAGENTA
};

/***************************************************************************************************
 *                          COLOR GAME — local variables
 ***************************************************************************************************/
uint8_t  cgState        = CG_IDLE;
uint8_t  cgLevel        = 1;
uint16_t cgScore        = 0;
uint8_t  cgLives        = 3;
uint8_t  cgCorrectColor = 0;  
uint8_t  cgTextColor    = 0;  
uint8_t  cgBgColor      = 0;  
uint8_t  cgChoices[4]   = {0}; 
uint8_t  cgRounds       = 0;
unsigned long cgShowStart = 0;
unsigned long cgShowTime  = 5000; 

/***************************************************************************************************
 *                          COLOR GAME — functions
 ***************************************************************************************************/

void CG_showIntro(void) {
    LcdUtils_clearScreen();

    LcdUtils_setCursor(20, 0);
    LcdUtils_printLine("COLOR GAME", GREEN, FONT_DEFAULT);

    lcd.drawRect(4, 12, 120, 46, ST77XX_GRAY);
    LcdUtils_setCursor(8, 16);
    LcdUtils_printLine("Choose the color", WHITE, FONT_DEFAULT);
    LcdUtils_setCursor(8, 26);
    LcdUtils_printLine("written on screen!", WHITE, FONT_DEFAULT);
    LcdUtils_setCursor(8, 36);

    lcd.drawRect(4, 65, 120, 14, ST77XX_GREEN);
    LcdUtils_setCursor(8, 67);
    LcdUtils_printLine("Press UP to START", GREEN, FONT_DEFAULT);

    lcd.drawRect(4, 82, 120, 14, 0x001F);
    LcdUtils_setCursor(8, 84);
    LcdUtils_printLine("Press RIGHT to EXIT", 0x001F, FONT_DEFAULT);
}

void CG_startGame(void) {
    cgState  = CG_SHOW;
    cgScore  = 0;
    cgLevel  = 1;
    cgLives  = 3;
    cgRounds = 0;
    cgShowTime = 5000;
    CG_nextRound();
}

static void CG_generateChoices(void) {
    //right color
    uint8_t correctPos = random(0, 4);
    cgChoices[correctPos] = cgCorrectColor;
    //random colors
    for (uint8_t i = 0; i < 4; i++) {
        if (i == correctPos) continue;
        uint8_t c;
        bool duplicate;
        do {
            c = random(0, CG_NUM_COLORS);
            duplicate = false;
            for (uint8_t j = 0; j < i; j++) {
                if (j != correctPos && cgChoices[j] == c) { duplicate = true; break; }
            }
            if (c == cgCorrectColor) duplicate = true;
        } while (duplicate);
        cgChoices[i] = c;
    }
}

void CG_nextRound(void) {
    // color 
    cgCorrectColor = random(0, CG_NUM_COLORS);

    // text color
    do { cgTextColor = random(0, CG_NUM_COLORS); }
    while (cgTextColor == cgCorrectColor);

    // background
    do { cgBgColor = random(0, CG_NUM_COLORS); }
    while (cgBgColor == cgCorrectColor || cgBgColor == cgTextColor);
 
    CG_generateChoices();
    cgShowTime = max(2000UL, 5000UL - (cgLevel - 1) * 500UL);

    tone(3, 1000, 1000);

    cgState = CG_SHOW;
    CG_showColor();
    cgShowStart = millis();
}

void CG_showColor(void) {
    
    lcd.fillScreen(CG_COLOR_VALUES[cgBgColor]);

    
    char buf[16];
    lcd.fillRect(0, 0, 128, 12, ST77XX_BLACK);
    LcdUtils_setCursor(0, 2);
    sprintf(buf, "Lv%d", cgLevel);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(35, 2);
    LcdUtils_printLine("\3", 0x001F, FONT_DEFAULT);
    LcdUtils_setCursor(45, 2);
    sprintf(buf, "%d", cgLives);
    LcdUtils_printLine(buf, 0x001F, FONT_DEFAULT);

    LcdUtils_setCursor(70, 2);
    sprintf(buf, "%dpt", cgScore);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    
    LcdUtils_setCursor(20, 35);
    LcdUtils_printLine(CG_COLOR_NAMES[cgCorrectColor],
                       CG_COLOR_VALUES[cgTextColor],
                       FONT_FREE_MONO_9PT);

    
    LcdUtils_setCursor(10, 70);
    LcdUtils_printLine("Memorize!", 0xFFFF, FONT_DEFAULT);
}

void CG_showChoices(void) {
    LcdUtils_clearScreen();

    // Header
    char buf[16];
    LcdUtils_setCursor(0, 0);
    sprintf(buf, "Lv%d", cgLevel);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(35, 0);
    LcdUtils_printLine("\3", 0x001F, FONT_DEFAULT);
    LcdUtils_setCursor(45, 0);
    sprintf(buf, "%d", cgLives);
    LcdUtils_printLine(buf, 0x001F, FONT_DEFAULT);

    LcdUtils_setCursor(70, 0);
    sprintf(buf, "%dpt", cgScore);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(5, 12);
    LcdUtils_printLine("Pick the color:", WHITE, FONT_DEFAULT);

    lcd.fillRect(44, 22, 40, 18, CG_COLOR_VALUES[cgChoices[0]]);
    lcd.drawRect(44, 22, 40, 18, WHITE);
    LcdUtils_setCursor(48, 26);
    LcdUtils_printLine(CG_COLOR_NAMES[cgChoices[0]], ST77XX_BLACK, FONT_DEFAULT);

    lcd.fillRect(44, 72, 40, 18, CG_COLOR_VALUES[cgChoices[1]]);
    lcd.drawRect(44, 72, 40, 18, WHITE);
    LcdUtils_setCursor(48, 76);
    LcdUtils_printLine(CG_COLOR_NAMES[cgChoices[1]], ST77XX_BLACK, FONT_DEFAULT);

    lcd.fillRect(2, 47, 40, 18, CG_COLOR_VALUES[cgChoices[2]]);
    lcd.drawRect(2, 47, 40, 18, WHITE);
    LcdUtils_setCursor(6, 51);
    LcdUtils_printLine(CG_COLOR_NAMES[cgChoices[2]], ST77XX_BLACK, FONT_DEFAULT);

    lcd.fillRect(86, 47, 40, 18, CG_COLOR_VALUES[cgChoices[3]]);
    lcd.drawRect(86, 47, 40, 18, WHITE);
    LcdUtils_setCursor(90, 51);
    LcdUtils_printLine(CG_COLOR_NAMES[cgChoices[3]], ST77XX_BLACK, FONT_DEFAULT);

    cgState = CG_INPUT;
}

void CG_submitAnswer(uint8_t choicePos) {
    if (cgState != CG_INPUT) return;

    uint8_t chosen = cgChoices[choicePos];

    if (chosen == cgCorrectColor) {
        cgScore += cgLevel * 10;
        cgRounds++;
        tone(3,1000,1000);

        cgState = CG_CORRECT;
        LcdUtils_clearScreen();
        LcdUtils_setCursor(20, 15);
        LcdUtils_printLine("CORRECT!", GREEN, FONT_FREE_MONO_9PT);

        char buf[16];
        sprintf(buf, "+%dpt", cgLevel * 10);
        LcdUtils_setCursor(40, 40);
        LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

        LcdUtils_setCursor(10, 60);
        LcdUtils_printLine("Press UP for next", GREEN, FONT_DEFAULT);

        if (cgRounds >= CG_ROUNDS_PER_LEVEL) {
            cgRounds = 0;
            cgLevel++;
            cgState = CG_LEVELUP;

            LcdUtils_clearScreen();
            char lvlBuf[16];
            sprintf(lvlBuf, "LEVEL %d!", cgLevel);
            LcdUtils_setCursor(20, 15);
            LcdUtils_printLine(lvlBuf, YELLOW, FONT_FREE_MONO_9PT);
            sprintf(buf, "Score: %d", cgScore);
            LcdUtils_setCursor(20, 40);
            LcdUtils_printLine(buf, WHITE, FONT_DEFAULT);
            LcdUtils_setCursor(10, 60);
            LcdUtils_printLine("Press UP to cont.", GREEN, FONT_DEFAULT);
        }

    } else {
        cgLives--;
        tone(3,3000,1000); 

        cgState = (cgLives > 0) ? CG_WRONG : CG_GAMEOVER;

        LcdUtils_clearScreen();
        LcdUtils_setCursor(25, 0);
        LcdUtils_printLine("WRONG!", 0x001F, FONT_FREE_MONO_9PT);

        LcdUtils_setCursor(0, 15);
        LcdUtils_printLine("Answer was:", ST77XX_GRAY, FONT_DEFAULT);

        lcd.fillRect(30, 32, 68, 18, CG_COLOR_VALUES[cgCorrectColor]);
        lcd.drawRect(30, 32, 68, 18, WHITE);
        LcdUtils_setCursor(34, 36);
        LcdUtils_printLine(CG_COLOR_NAMES[cgCorrectColor], ST77XX_BLACK, FONT_DEFAULT);

        if (cgLives > 0) {
            char buf[16];
            sprintf(buf, "%d lives left", cgLives);
            LcdUtils_setCursor(15, 62);
            LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);
            LcdUtils_setCursor(10, 75);
            LcdUtils_printLine("Press UP to retry", GREEN, FONT_DEFAULT);
        } else {
            LcdUtils_setCursor(15, 58);
            LcdUtils_printLine("GAME OVER!", 0x001F, FONT_DEFAULT);
            char buf[16];
            sprintf(buf, "Score: %d", cgScore);
            LcdUtils_setCursor(20, 72);
            LcdUtils_printLine(buf, WHITE, FONT_DEFAULT);
            LcdUtils_setCursor(10, 84);
            LcdUtils_printLine("Press UP for menu", GREEN, FONT_DEFAULT);
        }
    }
}