#include "MemoryPath.h"
#include "LcdUtils.h"
#include "Adafruit_ST7735.h"

extern Adafruit_ST7735 lcd;
extern unsigned long ledOffTime;
/***************************************************************************************************
 *                          MEMORY PATH — Variabile locale
 ***************************************************************************************************/
uint8_t  mpState       = MP_IDLE;
uint8_t  mpLevel       = 1;
uint16_t mpScore       = 0;
uint8_t  mpLives       = 3;
uint8_t  mpPath[MP_MAX_ARROWS];   
uint8_t  mpPathLen     = 0;       
uint8_t  mpInputIdx    = 0;       
unsigned long mpShowStart = 0;    


const char* MP_ARROWS[] = { "^", "v", "<", ">" };
const uint16_t MP_COLORS[] = { ST77XX_GREEN, 0x001F, ST77XX_BLUE, ST77XX_YELLOW };

/***************************************************************************************************
 *                          MEMORY PATH — Implementare
 ***************************************************************************************************/

void MP_showIntro(void) {
    LcdUtils_clearScreen();

    LcdUtils_setCursor(15, 0);
    LcdUtils_printLine("MEMORY PATH", GREEN, FONT_DEFAULT);

    lcd.drawRect(4, 14, 120, 26, ST77XX_GRAY);
    LcdUtils_setCursor(10, 18);
    LcdUtils_printLine("Memorize the path", WHITE, FONT_DEFAULT);
    LcdUtils_setCursor(10, 28);
    LcdUtils_printLine("then recreate it!", WHITE, FONT_DEFAULT);
    
    LcdUtils_setCursor(30, 50);
    LcdUtils_printLine("^  v  <  >", YELLOW, FONT_DEFAULT);
    
    lcd.drawRect(4, 65, 120, 14, ST77XX_GREEN);
    LcdUtils_setCursor(8, 67);
    LcdUtils_printLine("Press up to START", GREEN, FONT_DEFAULT);

    lcd.drawRect(4, 82, 120, 14, 0x001F);//red
    LcdUtils_setCursor(8, 84);
    LcdUtils_printLine("Press right to EXIT", 0x001F, FONT_DEFAULT);//red
}

void MP_startGame(void) {
    mpState  = MP_SHOW;
    mpScore  = 0;
    mpLevel  = 1;
    mpLives  = 3;
    mpPathLen = 0;
    mpInputIdx = 0;
    MP_nextRound();
}

void MP_nextRound(void) {
  Serial.println("MP_nextRound called");
    // path length = 2 + level 
    mpPathLen  = min((uint8_t)(2 + mpLevel), (uint8_t)MP_MAX_ARROWS);
    mpInputIdx = 0;

    for (uint8_t i = 0; i < mpPathLen; i++) {
        mpPath[i] = (uint8_t)random(0, 4);
    }
 
    mpState = MP_SHOW;
    MP_showPath();
    mpShowStart = millis();
    
}

void MP_showPath(void) {
    LcdUtils_clearScreen();

    char buf[16];
    LcdUtils_setCursor(0, 0);
    sprintf(buf, "Lv%d", mpLevel);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(35, 0);
    LcdUtils_printLine("\3", 0x001F, FONT_DEFAULT);//red
    LcdUtils_setCursor(45, 0);
    sprintf(buf, "%d", mpLives);
    LcdUtils_printLine(buf, 0x001F, FONT_DEFAULT);//red

    LcdUtils_setCursor(70, 0);
    sprintf(buf, "%dpt", mpScore);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(2, 10);
    LcdUtils_printLine("Memorize path!", WHITE, FONT_DEFAULT);

    uint8_t col = 0;
    uint8_t row = 0;
    for (uint8_t i = 0; i < mpPathLen; i++) {
        LcdUtils_setCursor(10 + col * 28, 28 + row * 18);
        LcdUtils_printLine(MP_ARROWS[mpPath[i]], MP_COLORS[mpPath[i]], FONT_FREE_MONO_9PT);
        col++;
        if (col >= 4) { col = 0; row++; }
    }

    LcdUtils_setCursor(20, 78);
    LcdUtils_printLine("Memorizing...", ST77XX_GRAY, FONT_DEFAULT);
}

void MP_hidePath(void) {
    LcdUtils_clearScreen();

    char buf[16];
    LcdUtils_setCursor(0, 0);
    sprintf(buf, "Lv%d", mpLevel);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(35, 0);
    LcdUtils_printLine("\3", 0x001F, FONT_DEFAULT);//red
    LcdUtils_setCursor(45, 0);
    sprintf(buf, "%d", mpLives);
    LcdUtils_printLine(buf, 0x001F, FONT_DEFAULT);//red

    LcdUtils_setCursor(70, 0);
    sprintf(buf, "%dpt", mpScore);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(15, 14);
    LcdUtils_printLine("Recreate path!", WHITE, FONT_DEFAULT);

   //input
    for (uint8_t i = 0; i < mpPathLen; i++) {
        uint8_t col = i % 4;
        uint8_t row = i / 4;
        lcd.drawRect(8 + col * 28, 28 + row * 18, 20, 16, ST77XX_GRAY);
    }

    LcdUtils_setCursor(10, 78);
    LcdUtils_printLine("Press right to exit", 0x001F, FONT_DEFAULT);//red

    mpState = MP_INPUT;
}

void MP_submitDir(uint8_t dir) {
    if (mpState != MP_INPUT) return;

    if (dir == mpPath[mpInputIdx]) {
        
        uint8_t col = mpInputIdx % 4;
        uint8_t row = mpInputIdx / 4;
        lcd.fillRect(8 + col * 28, 28 + row * 18, 20, 16, ST77XX_BLACK);
        lcd.drawRect(8 + col * 28, 28 + row * 18, 20, 16, ST77XX_GREEN);
        LcdUtils_setCursor(13 + col * 28, 30 + row * 18);
        LcdUtils_printLine(MP_ARROWS[dir], GREEN, FONT_DEFAULT);

        mpInputIdx++;

        if (mpInputIdx >= mpPathLen) {

            mpScore += mpLevel * 15;
            mpState = MP_CORRECT;
            
            tone(3,1000,1000);
            LcdUtils_clearScreen();
            LcdUtils_setCursor(25, 15);
            LcdUtils_printLine("CORRECT!", GREEN, FONT_FREE_MONO_9PT);
            char buf[16];
            sprintf(buf, "+%dpt", mpLevel * 15);
            LcdUtils_setCursor(40, 40);
            LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);
            LcdUtils_setCursor(10, 60);
            LcdUtils_printLine("Press up for next", GREEN, FONT_DEFAULT);

            mpState = MP_LEVELUP; 
        }
    } else {
        mpLives--;
        mpState = (mpLives > 0) ? MP_WRONG : MP_GAMEOVER;
        tone(3,3000,1000);
        LcdUtils_clearScreen();

        LcdUtils_setCursor(30, 0);
        LcdUtils_printLine("WRONG!", 0x001F, FONT_FREE_MONO_9PT);//red

        LcdUtils_setCursor(20, 20);
LcdUtils_printLine("Path was:", ST77XX_GRAY, FONT_DEFAULT);

for (uint8_t i = 0; i < mpPathLen; i++) {
    uint8_t col = i % 4;
    uint8_t row = i / 4;
    LcdUtils_setCursor(8 + col * 28, 40 + row * 14);
    LcdUtils_printLine(MP_ARROWS[mpPath[i]], MP_COLORS[mpPath[i]], FONT_DEFAULT);
}

        if (mpLives > 0) {
            char buf[16];
            sprintf(buf, "%d lives left", mpLives);
            LcdUtils_setCursor(20, 75);
            LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);
        } else {
            LcdUtils_setCursor(15, 68);
            LcdUtils_printLine("GAME OVER!", 0x001F, FONT_DEFAULT);//red
            char buf[16];
            sprintf(buf, "Score: %d", mpScore);
            LcdUtils_setCursor(20, 80);
            LcdUtils_printLine(buf, WHITE, FONT_DEFAULT);
        }
    }
}