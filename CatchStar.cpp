#include "CatchStar.h"
#include "LcdUtils.h"
#include "Adafruit_ST7735.h"

extern Adafruit_ST7735 lcd;


/***************************************************************************************************
 *                          CATCH STAR — local variables
 ***************************************************************************************************/
uint8_t  csState    = CS_IDLE;
uint8_t  csLevel    = 1;
uint16_t csScore    = 0;
uint8_t  csLives    = 3;
uint8_t  csCaught   = 0;   //stars caught at current level

int16_t paddleX     = 64;  // paddle's center

struct Star {
    int16_t x;
    int16_t y;
    bool    active;
    bool    isTrap;  // trap stars
};

Star stars[CS_MAX_STARS];

// Timing
unsigned long lastUpdate    = 0;
unsigned long updateInterval = 50; // ms between updates — decreases with each level

int16_t starSpeed = 2;

uint8_t activeStarCount = 1;

//drawing the star
static void drawStar(int16_t x, int16_t y, uint16_t color) {
    // Stea simpla din linii
    lcd.drawPixel(x,   y-3, color);
    lcd.drawPixel(x,   y+3, color);
    lcd.drawPixel(x-3, y,   color);
    lcd.drawPixel(x+3, y,   color);
    lcd.drawPixel(x-2, y-2, color);
    lcd.drawPixel(x+2, y-2, color);
    lcd.drawPixel(x-2, y+2, color);
    lcd.drawPixel(x+2, y+2, color);
    lcd.drawPixel(x,   y,   color);   // centru
    lcd.drawPixel(x-1, y,   color);
    lcd.drawPixel(x+1, y,   color);
    lcd.drawPixel(x,   y-1, color);
    lcd.drawPixel(x,   y+1, color);
}

//spawn new star
static void spawnStar(uint8_t idx) {
    stars[idx].x      = random(CS_STAR_SIZE, 128 - CS_STAR_SIZE);
    stars[idx].y      = 14; 
    stars[idx].active = true;
    
    stars[idx].isTrap = (csLevel >= 5) && (random(0, 10) < 3);
}

/***************************************************************************************************
 *                          CATCH STAR — Implementare
 ***************************************************************************************************/

void CS_showIntro(void) {
    LcdUtils_clearScreen();

    LcdUtils_setCursor(18, 0);
    LcdUtils_printLine("CATCH THE STAR", YELLOW, FONT_DEFAULT);

    // Deseneaza o stea demo
    drawStar(64, 30, YELLOW);

    lcd.drawRect(4, 14, 120, 26, ST77XX_GRAY);
    LcdUtils_setCursor(8, 16);
    LcdUtils_printLine("Catch the stars!", WHITE, FONT_DEFAULT);
    LcdUtils_setCursor(8, 26);
    LcdUtils_printLine("Avoid the red ones!", WHITE, FONT_DEFAULT);

    // Legenda joystick
    LcdUtils_setCursor(8, 46);
    LcdUtils_printLine("< joystick >", YELLOW, FONT_DEFAULT);
    LcdUtils_setCursor(8, 56);
    LcdUtils_printLine("moves the paddle", ST77XX_GRAY, FONT_DEFAULT);

    lcd.drawRect(4, 68, 120, 12, ST77XX_GREEN);
    LcdUtils_setCursor(8, 70);
    LcdUtils_printLine("Press UP to START", GREEN, FONT_DEFAULT);

    lcd.drawRect(4, 82, 120, 12, 0x001F);
    LcdUtils_setCursor(8, 84);
    LcdUtils_printLine("Press RIGHT to EXIT", 0x001F, FONT_DEFAULT);
}

void CS_startGame(void) {
    csState    = CS_PLAYING;
    csScore    = 0;
    csLevel    = 1;
    csLives    = 3;
    csCaught   = 0;
    paddleX    = 64;
    CS_nextLevel();
}

void CS_nextLevel(void) {
    // reset stars
    for (uint8_t i = 0; i < CS_MAX_STARS; i++) {
        stars[i].active = false;
    }

    starSpeed       = min(2 + csLevel, 8);           
    updateInterval  = max(20UL, 60UL - csLevel * 5); 
    activeStarCount = min((uint8_t)(1 + csLevel / 3), (uint8_t)CS_MAX_STARS); 
    csCaught = 0;
    
    spawnStar(0);
    for (uint8_t i = 1; i < activeStarCount; i++) {
        stars[i].active = false; 
    }
    //spawn first star
    csState = CS_PLAYING;

    lcd.fillScreen(ST77XX_BLACK);
    CS_render();
}

void CS_update(void) {
    if (csState != CS_PLAYING) return;

    unsigned long now = millis();
    if (now - lastUpdate < updateInterval) return;
    lastUpdate = now;

    bool anyMissed = false;

    for (uint8_t i = 0; i < CS_MAX_STARS; i++) {
        if (!stars[i].active) continue;

        drawStar(stars[i].x, stars[i].y, ST77XX_BLACK);
        stars[i].y += starSpeed;

        // verify paddle
        if (stars[i].y >= CS_PADDLE_Y - CS_STAR_SIZE &&
            stars[i].y <= CS_PADDLE_Y + CS_PADDLE_H) {

            int16_t paddleLeft  = paddleX - CS_PADDLE_W / 2;
            int16_t paddleRight = paddleX + CS_PADDLE_W / 2;

            if (stars[i].x >= paddleLeft - 3 && stars[i].x <= paddleRight + 3) {               
                stars[i].active = false;                
                if (stars[i].isTrap) {
                    csLives--;
                    tone(3,3000,1000);                    
                } else {
                    csScore += csLevel * 5;
                    csCaught++;
                    tone(3,1000,1000);
                    spawnStar(i);

                    // level up
                    if (csCaught >= CS_STARS_TO_WIN) {
                        csState = CS_LEVELUP;
                        return;
                    }
                }
            }
        }

        // star wasn't caught 
        if (stars[i].y > 96) {
            if (!stars[i].isTrap) {
                anyMissed = true;
            }
            spawnStar(i);
        }
    }

    // Spawn additional stars graduately
    static unsigned long lastSpawn = 0;
    if (millis() - lastSpawn > 2000 / activeStarCount) {
        for (uint8_t i = 1; i < activeStarCount; i++) {
            if (!stars[i].active) {
                spawnStar(i);
                lastSpawn = millis();
                break;
            }
        }
    }

    if (anyMissed) {
        csLives--;

        if (csLives <= 0) {
            csState = CS_GAMEOVER;
            return;
        }
    }

    CS_render();
}

void CS_render(void) {
    // Header
    char buf[24];
    lcd.fillRect(0, 0, 128, 12, ST77XX_BLACK);

    LcdUtils_setCursor(0, 2);
    sprintf(buf, "Lv%d", csLevel);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    LcdUtils_setCursor(30, 2);
    LcdUtils_printLine("\3", 0x001F, FONT_DEFAULT);
    LcdUtils_setCursor(40, 2);
    sprintf(buf, "%d", csLives);
    LcdUtils_printLine(buf, 0x001F, FONT_DEFAULT);

    LcdUtils_setCursor(65, 2);
    sprintf(buf, "%dpt", csScore);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

    // Progress 
    LcdUtils_setCursor(100, 2);
    sprintf(buf, "%d/%d", csCaught, CS_STARS_TO_WIN);
    LcdUtils_printLine(buf, ST77XX_GRAY, FONT_DEFAULT);

    // draw new active stars
    for (uint8_t i = 0; i < CS_MAX_STARS; i++) {
        if (!stars[i].active) continue;
        uint16_t color = stars[i].isTrap ? 0x001F : YELLOW; // rosu=capcana, galben=normal
        drawStar(stars[i].x, stars[i].y, color);
    }

    // draw paddle
    lcd.fillRect(paddleX - CS_PADDLE_W/2, CS_PADDLE_Y,
                 CS_PADDLE_W, CS_PADDLE_H, ST77XX_CYAN);
}

void CS_movePaddle(int rawX, int joyCenterX) {
    if (csState != CS_PLAYING) return;

    // delete old paddle
    lcd.fillRect(paddleX - CS_PADDLE_W/2, CS_PADDLE_Y,
                 CS_PADDLE_W, CS_PADDLE_H, ST77XX_BLACK);

    int deadzone = 300;
    int speed    = map(abs(rawX - joyCenterX), deadzone, 2048, 1, 8);
    speed        = constrain(speed, 1, 8);

    if (rawX > joyCenterX + deadzone) {
        paddleX -= speed; 
    } else if (rawX < joyCenterX - deadzone) {
        paddleX += speed; 
    }

    paddleX = constrain(paddleX, CS_PADDLE_W/2, 128 - CS_PADDLE_W/2);
    // redraw paddle
    lcd.fillRect(paddleX - CS_PADDLE_W/2, CS_PADDLE_Y,
                 CS_PADDLE_W, CS_PADDLE_H, ST77XX_CYAN);
}

static void CS_showGameOver(void) {
    LcdUtils_clearScreen();
    LcdUtils_setCursor(20, 8);
    LcdUtils_printLine("GAME OVER!", 0x001F, FONT_FREE_MONO_9PT);
    char buf[16];
    sprintf(buf, "Score: %d", csScore);
    LcdUtils_setCursor(25, 35);
    LcdUtils_printLine(buf, WHITE, FONT_DEFAULT);
    sprintf(buf, "Level: %d", csLevel);
    LcdUtils_setCursor(25, 50);
    LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);
    LcdUtils_setCursor(10, 68);
    LcdUtils_printLine("Press UP to retry", GREEN, FONT_DEFAULT);
    LcdUtils_setCursor(10, 80);
    LcdUtils_printLine("Press RIGHT to exit", 0x001F, FONT_DEFAULT);
}

static void CS_showLevelUp(void) {
    LcdUtils_clearScreen();
    char buf[16];
    sprintf(buf, "LEVEL %d!", csLevel + 1);
    LcdUtils_setCursor(20, 10);
    LcdUtils_printLine(buf, YELLOW, FONT_FREE_MONO_9PT);

    sprintf(buf, "Score: %d", csScore);
    LcdUtils_setCursor(20, 35);
    LcdUtils_printLine(buf, WHITE, FONT_DEFAULT);

    if (csLevel >= 4) {
        LcdUtils_setCursor(5, 52);
        LcdUtils_printLine("Watch out for red!", 0x001F, FONT_DEFAULT);
    }

    LcdUtils_setCursor(10, 68);
    LcdUtils_printLine("Press UP for next", GREEN, FONT_DEFAULT);
}