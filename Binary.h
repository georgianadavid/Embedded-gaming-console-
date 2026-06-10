#ifndef BINARY_GAME_H
#define BINARY_GAME_H

#include <Arduino.h>

/***************************************************************************************************
 *                          BINARY GAME — States
 ***************************************************************************************************/
#define BINARY_IDLE     0U
#define BINARY_PLAYING  1U
#define BINARY_CORRECT  2U
#define BINARY_WRONG    3U
#define BINARY_LEVELUP  4U
#define BINARY_GAMEOVER 5U
#define BINARY_ROUNDS_PER_LEVEL 3
#define GRAY ST77XX_GRAY 
/***************************************************************************************************
 *                          BINARY GAME — Function Prototypes
 ***************************************************************************************************/
void Binary_showIntro(void);
void Binary_startGame(void);
void Binary_nextRound(void);
void Binary_renderGame(void);
void Binary_submitBit(uint8_t bit);
void Binary_checkAnswer(void);
void Binary_levelUp(void);

/***************************************************************************************************
 *                          BINARY GAME — Extern Variables
 *          
 ***************************************************************************************************/
extern uint8_t  binaryState;
extern uint16_t binaryScore;
extern uint8_t  binaryLevel;  
extern uint8_t  binaryRounds; 
extern unsigned long ledOffTime;
#endif