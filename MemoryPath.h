#ifndef MEMORY_PATH_H
#define MEMORY_PATH_H

#include <Arduino.h>


/***************************************************************************************************
 *                          MEMORY PATH — States
 ***************************************************************************************************/
#define MP_IDLE      0U  // Ecran intro
#define MP_SHOW      1U  // Afisare traseu (cateva secunde)
#define MP_INPUT     2U  // Jucatorul reproduce traseul
#define MP_CORRECT   3U  // Raspuns corect
#define MP_WRONG     4U  // Raspuns gresit
#define MP_LEVELUP   5U  // Trecere nivel
#define MP_GAMEOVER  6U  // Game over

#define MP_MAX_ARROWS  12   // Maxim 12 sageti in traseu
#define MP_SHOW_TIME   3000 // Cat timp apare traseul (ms)

// Directii
#define MP_UP    0
#define MP_DOWN  1
#define MP_LEFT  2
#define MP_RIGHT 3

/***************************************************************************************************
 *                          MEMORY PATH — Function Prototypes
 ***************************************************************************************************/
void MP_showIntro(void);
void MP_startGame(void);
void MP_nextRound(void);
void MP_showPath(void);
void MP_hidePath(void);
void MP_submitDir(uint8_t dir);
void MP_renderInput(void);

/***************************************************************************************************
 *                          MEMORY PATH — Extern Variables
 ***************************************************************************************************/
extern uint8_t  mpState;
extern uint16_t mpScore;
extern uint8_t   mpLevel;           
extern unsigned long mpShowStart;
extern unsigned long ledOffTime;
#endif