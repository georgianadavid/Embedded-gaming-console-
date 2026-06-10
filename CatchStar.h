#ifndef CATCH_STAR_H
#define CATCH_STAR_H

#include <Arduino.h>


/***************************************************************************************************
 *                          CATCH STAR — States
 ***************************************************************************************************/
#define CS_IDLE      0U
#define CS_PLAYING   1U
#define CS_CAUGHT    2U
#define CS_MISSED    3U
#define CS_LEVELUP   4U
#define CS_GAMEOVER  5U

#define CS_PADDLE_W     20   
#define CS_PADDLE_H     4    
#define CS_PADDLE_Y     88   
#define CS_STAR_SIZE    6    
#define CS_MAX_STARS    3    
#define CS_STARS_TO_WIN 5    

/***************************************************************************************************
 *                          CATCH STAR — Function Prototypes
 ***************************************************************************************************/
void CS_showIntro(void);
void CS_startGame(void);
void CS_nextLevel(void);
void CS_update(void);
void CS_render(void);
void CS_movePaddle(int rawX, int joyCenterX);

/***************************************************************************************************
 *                          CATCH STAR — Extern Variables
 ***************************************************************************************************/
extern uint8_t  csState;
extern uint16_t csScore;
extern uint8_t  csLevel;

#endif