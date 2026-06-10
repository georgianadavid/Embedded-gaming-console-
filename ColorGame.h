#ifndef COLOR_GAME_H
#define COLOR_GAME_H

#include <Arduino.h>


/***************************************************************************************************
 *                          COLOR GAME — States
 ***************************************************************************************************/
#define CG_IDLE      0U  // Ecran intro
#define CG_SHOW      1U  // Afisare culoare scrisa (5-3 sec)
#define CG_INPUT     2U  // Jucatorul alege culoarea
#define CG_CORRECT   3U  // Raspuns corect
#define CG_WRONG     4U  // Raspuns gresit
#define CG_LEVELUP   5U  // Trecere nivel
#define CG_GAMEOVER  6U  // Game over

#define CG_NUM_COLORS 6      // Numarul de culori disponibile
#define CG_ROUNDS_PER_LEVEL 3 // Runde per nivel

/***************************************************************************************************
 *                          COLOR GAME — Function Prototypes
 ***************************************************************************************************/
void CG_showIntro(void);
void CG_startGame(void);
void CG_nextRound(void);
void CG_showColor(void);
void CG_showChoices(void);
void CG_submitAnswer(uint8_t colorIdx);

/***************************************************************************************************
 *                          COLOR GAME — Extern Variables
 ***************************************************************************************************/
extern uint8_t  cgState;
extern uint16_t cgScore;
extern uint8_t  cgLevel;
extern unsigned long cgShowStart;
extern unsigned long cgShowTime;

#endif