/***************************************************************************************************
 *                                     INCLUDES
 ***************************************************************************************************/
#include "SPI.h"
#include "Adafruit_ST7735.h"
#include "pca9557_cdd.h"
#include "StringUtils.h"
#include "LcdUtils.h"
#include "SD.h"
#include "Binary.h"
#include "MemoryPath.h"
#include "ColorGame.h"
#include "GameMagnetic.h"
#include "CatchStar.h"
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include "MAX30105.h"
#include "heartRate.h"
#include <Adafruit_BME280.h>
#include <RTClib.h>
/***************************************************************************************************
 *                                     DEFINES — Timing
 ***************************************************************************************************/
#define CYCLE_TIME_1S 1000 /* 1s execution interval    */
#define CYCLE_TIME_10MS 10 /* 100ms execution interval */
#define CYCLE_TIME_5MS 5   /* 50ms execution interval  */
#define CYCLE_TIME_MS 100  /* 100ms default wait time  */
#define CYCLE_TIME_1MS 1   /* 1ms execution interval   */

/***************************************************************************************************
 *                                     DEFINES — Push Buttons
 ***************************************************************************************************/
#define SW1_PIN 3 /* Digital pin for button SW1 */
#define SW2_PIN 2 /* Digital pin for button SW2 */
#define SW3_PIN 4 /* Digital pin for button SW3 */
#define SW4_PIN 9 /* Digital pin for button SW4 */

#define DEBOUNCE_MS 500 /* ISR debounce period in milliseconds */

/***************************************************************************************************
 *                                     DEFINES — BUZZER
 ***************************************************************************************************/
#define BUZZER_PIN D3
/***************************************************************************************************
 *                                     DEFINES — Joystick
 ***************************************************************************************************/
#define JOY_VRX_PIN A0 /* Joystick VRx analog pin (controls up/down)    */
#define JOY_VRY_PIN A1 /* Joystick VRy analog pin (controls left/right) */
#define JOY_BUTTON A2  /* Joystick push button analog pin               */

/***************************************************************************************************
 *                                     DEFINES — LCD Pins
 *  Nano ESP32 requires Dx macros for correct GPIO mapping; fallback to raw numbers otherwise.
 ***************************************************************************************************/
#if defined(D5)
#define LCD_RST_PIN D5
#else
#define LCD_RST_PIN 5
#endif

#if defined(D6)
#define LCD_CS_PIN D6
#else
#define LCD_CS_PIN 6
#endif

#if defined(D7)
#define LCD_DC_PIN D7
#else
#define LCD_DC_PIN 7
#endif

#if defined(D10)
#define LCD_BCKL_PIN D10
#else
#define LCD_BCKL_PIN 10
#endif

/***************************************************************************************************
 *                                     DEFINES — SD Card
 ***************************************************************************************************/
#if defined(D8)
#define SD_CS_PIN D8
#else
#define SD_CS_PIN 8
#endif

#define SD_FILES_MAX_NUM 10      /* Maximum number of files readable from SD card */
#define SD_FILES_NAME_MAX_LEN 15 /* Maximum length of a file name on the SD card  */

/***************************************************************************************************
 *                                     DEFINES — PCA9557 I2C GPIO Expander
 ***************************************************************************************************/
#define PCA_ADDRESS 25 /* I2C address for GPIO expander (PCA9557) */

/***************************************************************************************************
 *                                     DEFINES — Menu System
 ***************************************************************************************************/
#define MENU_MAIN 0U
#define MENU_BINARY 1U
#define MENU_MEMORY 2U
#define MENU_COLOR 3U
#define MENU_MAG 4U
#define MENU_CATCH 5U
#define MENU_HEALTH 6U
#define MENU_MAX 7U
/***************************************************************************************************
 *                                     DEFINES — Reaction Game States
 ***************************************************************************************************/
#define REAC_IDLE 0U    /* Waiting for SW3 to start a round              */
#define REAC_WAITING 1U /* Red screen shown, random delay counting down   */
#define REAC_GO 2U      /* Screen flashed green, timing the user          */
#define REAC_RESULT 3U  /* Result displayed, waiting for SW3 to restart   */

/***************************************************************************************************
 *                                     DEFINES — Display Geometry
 ***************************************************************************************************/
#define SCREEN_W 128 /* LCD width in pixels  */
#define SCREEN_H 96  /* LCD height in pixels */
#define DOT_RADIUS 3 /* Joystick dot radius  */

/* Custom color not provided by Adafruit library */
#define ST77XX_GRAY 0x7BEF /* Medium gray in RGB565 */


/***************************************************************************************************
 *                                     GLOBAL VARIABLES — Menu & Timing
 ***************************************************************************************************/

unsigned int CurrentMenu = MENU_MAIN; /* Index of the currently active menu screen */

unsigned long time0 = 0; /* Timestamp recorded at startup (for elapsed time) */
unsigned long time1 = 0; /* Timestamp recorded each second (for elapsed time) */

int randNumber = 0;            /* Last generated dice roll value (1-6) */
unsigned long ledOffTime = 0;  //binary
static unsigned long sw1ExitTime = 0;

/***************************************************************************************************
 *                                     GLOBAL VARIABLES — Reaction Game
 ***************************************************************************************************/

uint8_t reacState = REAC_IDLE;   /* Current reaction game state             */
unsigned long reacFlashTime = 0; /* millis() when screen turned green       */
unsigned long reacDelay = 0;     /* Random delay before green flash (ms)    */
unsigned long reacStartWait = 0; /* millis() when waiting period began      */
unsigned long reacP1Time = 0;    /* Player 1 (SW2) reaction time in ms      */
unsigned long reacP2Time = 0;    /* Player 2 (SW3) reaction time in ms      */
bool reacP1Done = false;         /* Player 1 has responded                  */
bool reacP2Done = false;         /* Player 2 has responded                  */
int menuCursor = 0;
/***************************************************************************************************
 *                                     GLOBAL VARIABLES — Joystick
 ***************************************************************************************************/

int joyDotX = SCREEN_W / 2;     /* Current dot X position on screen        */
int joyDotY = SCREEN_H / 2;     /* Current dot Y position on screen        */
int joyPrevX = -1;              /* Previous dot X position (for erase)     */
int joyPrevY = -1;              /* Previous dot Y position (for erase)     */
bool joyCrosshairDrawn = false; /* Whether the crosshair has been drawn    */
int joyCenterX = 2048;          /* Calibrated VRy center ADC value (X)     */
int joyCenterY = 2048;          /* Calibrated VRx center ADC value (Y)     */

/***************************************************************************************************
 *                                     GLOBAL VARIABLES — SD Card & Images
 ***************************************************************************************************/

int PhotoIndex = 1;     // Index of the current photo being displayed
File SD_RootDir;        // File handle for the SD card root directory
int SDCardFilesNr = 0;  // Number of BMP files found on the SD card

char SD_files_list[SD_FILES_MAX_NUM][SD_FILES_NAME_MAX_LEN];  // BMP file name list
static unsigned int currentImageCount = 1;
//Currently displayed image index

  /***************************************************************************************************
 *                                     GLOBAL VARIABLES — Board State
 ***************************************************************************************************/

bool BoardInitialized = false; /* Whether the board has been properly initialized */
bool LcdBacklightOn = false;     /* LCD backlight activation status                 */
bool SchedulerStarted = false;   /* Whether the cooperative scheduler has started   */

/***************************************************************************************************
 *                                     GLOBAL VARIABLES — Buttons (volatile, modified in ISRs)
 ***************************************************************************************************/

volatile bool B1Pressed = false; /* SW1 press flag */
volatile bool B2Pressed = false; /* SW2 press flag */
volatile bool B3Pressed = false; /* SW3 press flag */
volatile bool B4Pressed = false; /* SW4 press flag */

/* Debounce timestamps — last time each ISR was triggered */
volatile unsigned long lastISR_SW1 = 0;
volatile unsigned long lastISR_SW2 = 0;
volatile unsigned long lastISR_SW3 = 0;
volatile unsigned long lastISR_SW4 = 0;

/***************************************************************************************************
 *                                     GLOBAL VARIABLES — LCD Object
 ***************************************************************************************************/

/* RST = -1: manual reset required on Nano ESP32 (handled in LCD_init) */
Adafruit_ST7735 lcd = Adafruit_ST7735(LCD_CS_PIN, LCD_DC_PIN, -1);

/***************************************************************************************************
 *                                     GLOBAL VARIABLES — Sensors
 ***************************************************************************************************/
MAX30105 particleSensor;
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;
bool pulseSensorOK = false;
Adafruit_BME280 bme;
bool bmeOK = false;
float ambientTemp = 0;
float humidity = 0;
float pressure = 0;
RTC_DS1307 rtc;
bool healthFirstDraw = true;
/***************************************************************************************************
 *                                     FUNCTION PROTOTYPES — ISRs
 ***************************************************************************************************/

void IRAM_ATTR ISR_SW1(void); /* Interrupt service routine for SW1 */
void IRAM_ATTR ISR_SW2(void); /* Interrupt service routine for SW2 */
void IRAM_ATTR ISR_SW3(void); /* Interrupt service routine for SW3 */
void IRAM_ATTR ISR_SW4(void); /* Interrupt service routine for SW4 */

/***************************************************************************************************
 *                                     FUNCTION PROTOTYPES — Scheduler Tasks
 ***************************************************************************************************/

void Task1_10ms(void); /* 100ms periodic task — menu & joystick update */
void Task2_5ms(void);  /* 50ms periodic task — (reserved)              */
void Task3_1s(void);   /* 1s periodic task — elapsed time display      */

/***************************************************************************************************
 *                                     FUNCTION PROTOTYPES — Initialization
 ***************************************************************************************************/

static bool LCD_init(void);    /* LCD display initialization              */
static bool SD_init(void);     /* SD card initialization                  */
static bool SERIAL_init(void); /* Serial communication initialization     */
void MainMenu_show(void);
void HealthMonitor_show(void);
/***************************************************************************************************
 *                                     FUNCTION PROTOTYPES — Buttons
 ***************************************************************************************************/

static void buttonReactSw1(void); /* SW1 press handler — menu previous     */
static void buttonReactSw2(void); /* SW2 press handler — image prev / etc  */
static void buttonReactSw3(void); /* SW3 press handler — image next / dice */
static void buttonReactSw4(void); /* SW4 press handler — menu next         */
static void processButtons(void); /* Read ISR flags and dispatch handlers   */

/***************************************************************************************************
 *                                     FUNCTION PROTOTYPES — Utilities
 ***************************************************************************************************/

static unsigned long computeDeltaTime(unsigned long StartTime, unsigned long EndTime);
static void TimeElapsed(void);

/***************************************************************************************************
 *                                     FUNCTION PROTOTYPES — SD Card Helpers
 ***************************************************************************************************/

static void SD_printDirectory(File Dir, int NumTabs);
static uint8_t SD_getFilesList(File Dir, char* FilesList, uint8_t maxListSize, uint8_t maxNameSize);



/***************************************************************************************************
 *                                     SETUP
 ***************************************************************************************************/

/*!
 * \brief One-time system initialization.
 *        Order: Serial -> Buttons -> LCD -> SD -> PCA -> RGB LED -> Joystick Cal -> SD files -> Interrupts
 */
void setup() {

  SERIAL_init();

  Serial.begin(115200);
  /* ---- Button pins ---- */
  pinMode(SW1_PIN, INPUT);
  pinMode(SW2_PIN, INPUT);
  pinMode(SW3_PIN, INPUT);
  pinMode(SW4_PIN, INPUT);


  /* ---- Built-in LED ---- */
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  /* ---- Deselect SD card CS before LCD init to prevent SPI bus conflicts ---- */
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);

  /* ---- LCD initialization ---- */
  Serial.println("LCD init...");
  if (LCD_init()) {
    Serial.println("LCD OK");
    LcdUtils_init(&lcd);
    BoardInitialized = true;
  } else {
    Serial.println("LCD FAILED");
    BoardInitialized = false;
    digitalWrite(LED_BUILTIN, HIGH);
    while (1)
      ; /* Halt on LCD failure */
  }

  
  delay(CYCLE_TIME_MS);

  Wire.begin();
  delay(100);


  //intialiazation of sensors
  if (particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    pulseSensorOK = true;
    particleSensor.setup();
    particleSensor.setPulseAmplitudeRed(0x0A);
    particleSensor.setPulseAmplitudeGreen(0);
} else {
    pulseSensorOK = false;
}

  if (bme.begin(0x77)) {
    bmeOK = true;
    Serial.println("BME280 OK");
  } else {
    Serial.println("BME280 FAILED");
    
  }
  
  if (rtc.begin()) {
    Serial.println("RTC OK");
    if (!rtc.isrunning()) {
      Serial.println("RTC not running, setting time...");
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
  } else {
    Serial.println("RTC FAILED");
  }
  Wire.beginTransmission(0x68);
  byte err = Wire.endTransmission();
  Serial.print("RTC la 0x68: ");
  Serial.println(err == 0 ? "GASIT" : "negasit");

  Wire.beginTransmission(0x77);
  err = Wire.endTransmission();
  Serial.print("BME la 0x77: ");
  Serial.println(err == 0 ? "GASIT" : "negasit");

  /* ---- Buzzer pin ---- */
  pinMode(BUZZER_PIN, OUTPUT);
  // TEST BUZZER
  Serial.println("Testing buzzer...");
  Serial.println("Buzzer test done");

  /* ---- PCA9557 I2C GPIO Expander initialization ---- */
  if (PCA_initialize(PCA_ADDRESS)) {
    Serial.println("PCA OK");
  } else {
    Serial.println("PCA FAILED");
  }

  /* ---- RGB LED initialization (active-low, start off) ---- */
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
 
  /* ---- Joystick auto-calibration (average 16 samples at rest) ---- */
  analogReadResolution(12);
  long sumX = 0, sumY = 0;
  for (int i = 0; i < 16; i++) {
    sumX += analogRead(JOY_VRY_PIN);
    sumY += analogRead(JOY_VRX_PIN);
    delay(5);
  }
  joyCenterX = sumX / 16;
  joyCenterY = sumY / 16;
  Serial.print("Joy center X=");
  Serial.print(joyCenterX);
  Serial.print(" Y=");
  Serial.println(joyCenterY);

  /* ---- Random seed & time base ---- */
  randomSeed(analogRead(7));
  time0 = millis();

  /* ---- Set default menu ---- */
  CurrentMenu = MENU_MAIN;

  /* ---- Full LCD hardware reset + re-init after SD SPI operations ---- */
  digitalWrite(LCD_RST_PIN, HIGH);
  delay(50);
  digitalWrite(LCD_RST_PIN, LOW);
  delay(50);
  digitalWrite(LCD_RST_PIN, HIGH);
  delay(150);
  SPI.begin();
  lcd.initR(INITR_TDO128x96);  //Modificat  INITR_BLACKTAB
  lcd.setSPISpeed(16000000UL);
  lcd.setRotation(0);
  lcd.fillScreen(ST77XX_BLACK);
  lcd.setTextWrap(false);
  lcd.setTextSize(1);
  LcdUtils_init(&lcd);

  /* ---- Boot splash screen ---- */
  lcd.fillScreen(ST77XX_BLACK);
  LcdUtils_printLine("ifmLabz2026", RED, FONT_FREE_MONO_9PT);

  attachInterrupt(digitalPinToInterrupt(SW1_PIN), ISR_SW1, RISING);
  attachInterrupt(digitalPinToInterrupt(SW2_PIN), ISR_SW2, RISING);
  attachInterrupt(digitalPinToInterrupt(SW3_PIN), ISR_SW3, RISING);
  attachInterrupt(digitalPinToInterrupt(SW4_PIN), ISR_SW4, RISING);
  Serial.print("SW2 interrupt nr: ");
  Serial.println(digitalPinToInterrupt(SW2_PIN));
  Serial.print("SW3 interrupt nr: ");
  Serial.println(digitalPinToInterrupt(SW3_PIN));
  Serial.println("Setup complete");
}

/***************************************************************************************************
 *                                     MAIN LOOP — Cooperative Scheduler
 ***************************************************************************************************/

void loop() {

  /*******************************Pulse sensor***************************************************************/
  if (pulseSensorOK) {
    long irValue = particleSensor.getIR();
    
    if (irValue < 50000) {
        beatAvg = 0;
        beatsPerMinute = 0;
        rateSpot = 0;
        memset(rates, 0, sizeof(rates));
    } else {
        if (checkForBeat(irValue)) {
            long delta = millis() - lastBeat;
            lastBeat = millis();
            beatsPerMinute = 60 / (delta / 1000.0);
            if (beatsPerMinute < 255 && beatsPerMinute > 20) {
                rates[rateSpot++] = (byte)beatsPerMinute;
                rateSpot %= RATE_SIZE;
                beatAvg = 0;
                for (byte x = 0; x < RATE_SIZE; x++)
                    beatAvg += rates[x];
                beatAvg /= RATE_SIZE;
            }
        }
        beatsPerMinute = beatAvg;
    }
}


  /***********************************************************************************************************/
  static unsigned long previousMillis50ms = 0;
  static unsigned long previousMillis100ms = 0;
  static unsigned long previousMillis1s = 0;

  unsigned long currentMillis = millis();

  /* 100ms task — menu rendering, joystick, dice */
  if (computeDeltaTime(previousMillis100ms, currentMillis) >= CYCLE_TIME_10MS) {
    Task1_10ms();
    previousMillis100ms = currentMillis;
  }

  /* 50ms task — reserved for future use */
  if (computeDeltaTime(previousMillis50ms, currentMillis) >= CYCLE_TIME_5MS) {
    Task2_5ms();
    previousMillis50ms = currentMillis;
  }

  /* 1s task — elapsed time display */
  if (computeDeltaTime(previousMillis1s, currentMillis) >= CYCLE_TIME_1S) {
    Task3_1s();
    previousMillis1s = currentMillis;
  }

  SchedulerStarted = true;
}

//temporary function

void onBeatDetected() {
  Serial.println("Beat! is detected ************_____________");
}


/***************************************************************************************************
 *                                     SCHEDULER TASKS
 ***************************************************************************************************/

/*!
 * \brief 10ms periodic task.
 *        Handles button processing, menu transitions, joystick display, and dice game logic.
 */
void Task1_10ms(void) {
  processButtons();

  static unsigned int lMenu = 99;
  static int oldRandNumber;

  /* ---- Menu transition: only runs when the menu changes ---- */
  if (lMenu != CurrentMenu) {
    Serial.print("Current menu: ");
    Serial.println(CurrentMenu);

    switch (CurrentMenu) {
      case MENU_MAIN:
        menuCursor = 0;
        MainMenu_show();
        break;

      case MENU_BINARY:
        binaryState = BINARY_IDLE;
        Binary_showIntro();
        break;
      case MENU_MEMORY:
        mpState = MP_IDLE;
        MP_showIntro();
        break;

      case MENU_COLOR:
        cgState = CG_IDLE;
        CG_showIntro();
        break;

      case MENU_MAG:
        lcd.fillScreen(ST77XX_BLACK);  
        break;

      case MENU_CATCH:
        csState = CS_IDLE;
        CS_showIntro();
        break;

      case MENU_HEALTH:
        healthFirstDraw = true;
        HealthMonitor_show();
        break;
    }
    lMenu = CurrentMenu;
  }

  if (CurrentMenu == MENU_MEMORY) {
    if (mpState == MP_SHOW && millis() - mpShowStart >= MP_SHOW_TIME) {
      MP_hidePath();
    }
  }

  if (CurrentMenu == MENU_COLOR && cgState != CG_IDLE) {
    if (cgState == CG_SHOW && millis() - cgShowStart >= cgShowTime) {
        CG_showChoices();
    }
}

  if (CurrentMenu == MENU_MAG) {
    if (!magGameOver) {
        playMagneticGame(lcd);
    }
}

  if (CurrentMenu == MENU_CATCH) {
    if (csState == CS_PLAYING) {
        CS_update();
    }
}

  if (CurrentMenu == MENU_HEALTH) {
    static unsigned long lastUpdate = 0;
    if (millis() - lastUpdate >= 1000) {
      HealthMonitor_show();
      lastUpdate = millis();
    }
  }
}

/*!
 * \brief 5ms periodic task. Reserved for future use.
 */
void Task2_5ms(void) {
  
  // Joystick scroll in meniu principal
if (CurrentMenu == MENU_MAIN) {
    int rawY = analogRead(JOY_VRX_PIN);
    static bool menuJoyMoved = false;
    int deadzone = 1000;

    if (!menuJoyMoved) {
        if (rawY < joyCenterY - deadzone) {
            // Sus — cursor sus
            menuCursor--;
            if (menuCursor < 0) menuCursor = 5;
            MainMenu_show();
            menuJoyMoved = true;
        } else if (rawY > joyCenterY + deadzone) {
            // Jos — cursor jos
            menuCursor++;
            if (menuCursor > 5) menuCursor = 0;
            MainMenu_show();
            menuJoyMoved = true;
        }
    } else {
        if (abs(rawY - joyCenterY) < deadzone)
            menuJoyMoved = false;
    }
}
  // MemoryPath
  if (CurrentMenu == MENU_MEMORY && mpState == MP_INPUT) {
    int rawX = analogRead(JOY_VRY_PIN);
    int rawY = analogRead(JOY_VRX_PIN);
    static bool mpJoyMoved = false;  // ← redenumit
    uint8_t dir = 255;
    int deadzone = 1000;

    if (!mpJoyMoved) {
      if (rawY < joyCenterY - deadzone) dir = MP_UP;
      else if (rawY > joyCenterY + deadzone) dir = MP_DOWN;
      else if (rawX > joyCenterX + deadzone) dir = MP_LEFT;
      else if (rawX < joyCenterX - deadzone) dir = MP_RIGHT;

      if (dir != 255) {
        MP_submitDir(dir);
        mpJoyMoved = true;
      }
    } else {
      if (abs(rawX - joyCenterX) < deadzone && abs(rawY - joyCenterY) < deadzone)
        mpJoyMoved = false;
    }
  }

  // ColorGame
  if (CurrentMenu == MENU_COLOR && cgState == CG_INPUT) {
    int rawX = analogRead(JOY_VRY_PIN);
    int rawY = analogRead(JOY_VRX_PIN);
    static bool cgJoyMoved = false; 
    uint8_t choice = 255;
    int deadzone = 1000;

    if (!cgJoyMoved) {
      if (rawY < joyCenterY - deadzone) choice = 0;
      else if (rawY > joyCenterY + deadzone) choice = 1;
      else if (rawX > joyCenterX + deadzone) choice = 2;
      else if (rawX < joyCenterX - deadzone) choice = 3;

      if (choice != 255) {
        CG_submitAnswer(choice);
        cgJoyMoved = true;
        ledOffTime = millis();
      }
    } else {
      if (abs(rawX - joyCenterX) < deadzone && abs(rawY - joyCenterY) < deadzone)
        cgJoyMoved = false;
    }
  }

  if (CurrentMenu == MENU_CATCH && csState == CS_PLAYING) {
    int rawX = analogRead(JOY_VRY_PIN);
    CS_movePaddle(rawX, joyCenterX);
  }
}

/*!
 * \brief 1s periodic task. Displays elapsed time since startup.
 */
void Task3_1s(void) {
  TimeElapsed();
}

/***************************************************************************************************
 *                                     INTERRUPT SERVICE ROUTINES
 *  IRAM_ATTR is required on ESP32 so ISR code resides in IRAM (prevents cache-miss crash).
 *  Each ISR uses a timestamp-based debounce to filter out contact bounce.
 ***************************************************************************************************/

void IRAM_ATTR ISR_SW1() {
    unsigned long now = millis();
    if (now - lastISR_SW1 >= 1500) {
        lastISR_SW1 = now;
        B1Pressed = true;
    }
}

void IRAM_ATTR ISR_SW2() {
  unsigned long now = millis();
  if (now - lastISR_SW2 >= DEBOUNCE_MS) {
    lastISR_SW2 = now;
    B2Pressed = true;
  }
}

void IRAM_ATTR ISR_SW3() {
  unsigned long now = millis();
  if (now - lastISR_SW3 >= DEBOUNCE_MS) {
    lastISR_SW3 = now;
    B3Pressed = true;
  }
}

void IRAM_ATTR ISR_SW4() {
  unsigned long now = millis();
  if (now - lastISR_SW4 >= DEBOUNCE_MS) {
    lastISR_SW4 = now;
    B4Pressed = true;
  }
}

/***************************************************************************************************
 *                                     BUTTON HANDLERS
 ***************************************************************************************************/

/*!
 * \brief SW1 handler — Navigate to previous menu (wraps around).
 */
static void buttonReactSw1(void) {  //Modificat Meniu Sus
if (CurrentMenu == MENU_BINARY) {
        binaryState = BINARY_IDLE;
        CurrentMenu = MENU_MAIN;
        MainMenu_show();
        return;
    }
  Serial.println("SW1 pressed");
  Serial.println(CurrentMenu);
}

/*!
 * \brief SW2 handler — In MENU_IMAG: show previous image (wraps around).
 */
static void buttonReactSw2(void) {
  if (CurrentMenu == MENU_BINARY) {
    if (binaryState == BINARY_PLAYING)
      Binary_submitBit(0);
    return;
  }
}

/*!
 * \brief SW3 handler — In MENU_IMAG: show next image. In MENU_DICE: roll the dice.
 */
static void buttonReactSw3(void) {
  if (CurrentMenu == MENU_MAIN) return;
    if (CurrentMenu == MENU_BINARY) {
        if (binaryState == BINARY_PLAYING) {
            Binary_submitBit(1);
            return;
        }
        binaryState = BINARY_IDLE;
        CurrentMenu = MENU_MAIN;
        MainMenu_show();
        return;
    }

    if (CurrentMenu == MENU_HEALTH) {
        healthFirstDraw = true;
        CurrentMenu = MENU_MAIN;
        MainMenu_show();
        return;
    }

    // Memory, Color, Magnetic, Catch 
    mpState     = MP_IDLE;
    cgState     = CG_IDLE;
    csState     = CS_IDLE;
    magGameOver = false;
    CurrentMenu = MENU_MAIN;
    MainMenu_show();
}

/*!
 * \brief SW4 handler — Navigate to next menu (wraps around).
 */
static void buttonReactSw4(void) {  
  if (CurrentMenu == MENU_MAIN) {
        switch (menuCursor) {
            case 0: CurrentMenu = MENU_BINARY; return;
            case 1: CurrentMenu = MENU_MEMORY; return;
            case 2: CurrentMenu = MENU_COLOR;  return;
            case 3: CurrentMenu = MENU_MAG;    return;
            case 4: CurrentMenu = MENU_CATCH;  return;
            case 5: CurrentMenu = MENU_HEALTH; return;
        }
        return;
    }

    // Binary
    if (CurrentMenu == MENU_BINARY) {
        switch (binaryState) {
            case BINARY_IDLE:     Binary_startGame(); return;
            case BINARY_CORRECT:  Binary_nextRound(); return;
            case BINARY_LEVELUP:  Binary_nextRound(); return;
            case BINARY_WRONG:    Binary_nextRound(); return;
            case BINARY_GAMEOVER: CurrentMenu = MENU_MAIN; return;
            default: return;
        }
    }

    // MemoryPath
    if (CurrentMenu == MENU_MEMORY) {
        if (mpState == MP_IDLE)     { MP_startGame();            return; }
        if (mpState == MP_CORRECT)  { MP_nextRound();            return; }
        if (mpState == MP_WRONG)    { MP_nextRound();            return; }
        if (mpState == MP_LEVELUP)  { mpLevel++; MP_nextRound(); return; }
        if (mpState == MP_GAMEOVER) { CurrentMenu = MENU_MAIN;   return; }
        return;
    }

    // ColorGame
    if (CurrentMenu == MENU_COLOR) {
        if (cgState == CG_IDLE)     { CG_startGame();          return; }
        if (cgState == CG_CORRECT)  { CG_nextRound();          return; }
        if (cgState == CG_WRONG)    { CG_nextRound();          return; }
        if (cgState == CG_LEVELUP)  { CG_nextRound();          return; }
        if (cgState == CG_GAMEOVER) { CurrentMenu = MENU_MAIN; return; }
        return;
    }

    // Magnetic
    if (CurrentMenu == MENU_MAG) {
        if (magGameOver) {
            magGameOver = false;
            lcd.fillScreen(ST77XX_BLACK);
        }
        return;
    }

    // Catch
    if (CurrentMenu == MENU_CATCH) {
        if (csState == CS_IDLE)     { CS_startGame();            return; }
        if (csState == CS_LEVELUP)  { csLevel++; CS_nextLevel(); return; }
        if (csState == CS_GAMEOVER) { CS_startGame();            return; }
        return;
    }
  Serial.println("SW4 pressed");
  Serial.println(CurrentMenu);
}

/*!
 * \brief Read button ISR flags (atomically) and dispatch the corresponding handlers.
 */
static void processButtons(void) {
  bool Button1, Button2, Button3, Button4;

  noInterrupts();
  Button1 = B1Pressed;
  B1Pressed = false;
  Button2 = B2Pressed;
  B2Pressed = false;
  Button3 = B3Pressed;
  B3Pressed = false;
  Button4 = B4Pressed;
  B4Pressed = false;
  interrupts();
  if (Button1) buttonReactSw1();
  if (Button2) buttonReactSw2();
  if (Button3) buttonReactSw3();
  if (Button4) buttonReactSw4();
}

/***************************************************************************************************
 *                                     INITIALIZATION FUNCTIONS
 ***************************************************************************************************/
void MainMenu_show(void) {
    LcdUtils_clearScreen();

    lcd.fillRect(0, 0, 128, 13, ST77XX_GREEN);
    LcdUtils_setCursor(15, 3);
    LcdUtils_printLine("ifmLabz GAMES", ST77XX_BLACK, FONT_DEFAULT);

    const char* games[] = {
        "Binary Game",
        "Memory Path",
        "Color Game",
        "Magnetic Game",
        "Catch the Star",
        "Health Monitor"
    };

    for (int i = 0; i < 6; i++) {
        uint16_t bgColor  = (i == menuCursor) ? ST77XX_GREEN : ST77XX_BLACK;
        uint16_t txtColor = (i == menuCursor) ? ST77XX_BLACK : WHITE;

        lcd.fillRect(0, 14 + i * 13, 128, 12, bgColor);

        if (i == menuCursor) {
            LcdUtils_setCursor(2, 14 + i * 13 + 4);
            LcdUtils_printLine(">", ST77XX_BLACK, FONT_DEFAULT);
        }

        LcdUtils_setCursor(12, 14 + i * 13 + 4);
        LcdUtils_printLine(games[i], txtColor, FONT_DEFAULT);
    }
}

void HealthMonitor_show(void) {
  char buf[24];
  if (healthFirstDraw) {
    LcdUtils_clearScreen();
    lcd.fillRect(0, 0, 128, 12, ST77XX_BLUE);
    LcdUtils_setCursor(20, 2);
    LcdUtils_printLine("HEALTH MONITOR", WHITE, FONT_DEFAULT);
    healthFirstDraw = false;
  }

  // ---- RTC  ----
  DateTime now = rtc.now();
  sprintf(buf, "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
  lcd.fillRect(0, 14, 63, 10, ST77XX_BLACK);  
  LcdUtils_setCursor(0, 14);
  LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

  sprintf(buf, "%02d/%02d/%04d", now.day(), now.month(), now.year());
  lcd.fillRect(65, 14, 63, 10, ST77XX_BLACK);
  LcdUtils_setCursor(65, 14);
  LcdUtils_printLine(buf, YELLOW, FONT_DEFAULT);

  // ---- BME280 ----
  if (bmeOK) {
    ambientTemp = bme.readTemperature();
    humidity = bme.readHumidity();
    pressure = bme.readPressure() / 100.0;

    sprintf(buf, "Temp: %.1f C  ", ambientTemp);
    lcd.fillRect(0, 28, 128, 10, ST77XX_BLACK);
    LcdUtils_setCursor(0, 28);
    LcdUtils_printLine(buf, 0x001F, FONT_DEFAULT);

    sprintf(buf, "Hum:  %.0f %%  ", humidity);
    lcd.fillRect(0, 40, 128, 10, ST77XX_BLACK);
    LcdUtils_setCursor(0, 40);
    LcdUtils_printLine(buf, ST77XX_CYAN, FONT_DEFAULT);

    sprintf(buf, "Pres: %.0f hPa  ", pressure);
    lcd.fillRect(0, 52, 128, 10, ST77XX_BLACK);
    LcdUtils_setCursor(0, 52);
    LcdUtils_printLine(buf, ST77XX_CYAN, FONT_DEFAULT);
  }

  // ---- MAX30102 — puls ----
  

  lcd.fillRect(0, 64, 128, 10, ST77XX_BLACK);
  lcd.fillRect(0, 76, 128, 10, ST77XX_BLACK);
  lcd.fillRect(0, 88, 128, 10, ST77XX_BLACK);

  if (beatsPerMinute > 20 && beatsPerMinute < 250) {
    sprintf(buf, "BPM:  %.0f    ", beatsPerMinute);
    LcdUtils_setCursor(0, 64);
    LcdUtils_printLine(buf, ST77XX_GREEN, FONT_DEFAULT);

  } else {
    LcdUtils_setCursor(0, 64);
    LcdUtils_printLine("BPM:  --", ST77XX_GRAY, FONT_DEFAULT);
    LcdUtils_setCursor(0, 76);
    
    LcdUtils_printLine("Hold finger still!", ST77XX_GRAY, FONT_DEFAULT);
  }
}
//Warning pulse
void HeartRateWarning_show(void) {
    static unsigned long warningStart = 0;
    static bool warningVisible = false;

    // if BPM > 100
    if (beatAvg > 100 && pulseSensorOK) {
        if (!warningVisible) {
            warningStart   = millis();
            warningVisible = true;
            lcd.fillRect(10, 25, 108, 46, ST77XX_RED);
            lcd.drawRect(10, 25, 108, 46, ST77XX_WHITE);

            LcdUtils_setCursor(18, 32);
            LcdUtils_printLine("! WARNING !", ST77XX_WHITE, FONT_DEFAULT);
           char bpmBuf[20];
sprintf(bpmBuf, "BPM: %d - Too high!", beatAvg);
LcdUtils_setCursor(14, 44);
LcdUtils_printLine(bpmBuf, ST77XX_WHITE, FONT_DEFAULT);
            LcdUtils_setCursor(14, 56);
            LcdUtils_printLine("Take a break :)", ST77XX_YELLOW, FONT_DEFAULT);
        }
        if (warningVisible && millis() - warningStart >= 3000) {
            warningVisible = false;
            if (CurrentMenu == MENU_MAIN) MainMenu_show();
            else if (CurrentMenu == MENU_HEALTH) {
                healthFirstDraw = true;
                HealthMonitor_show();
            }
        }
    } else {
        warningVisible = false;
    }
}
/*!
 * \brief Initialize Serial communication (USB-CDC on Nano ESP32).
 * \return true always.
 */
static bool SERIAL_init(void) {
  Serial.begin(115200);
  unsigned long startWait = millis();
  while (!Serial && (millis() - startWait < 3000)) {
    delay(10);
  }
  delay(100);
  Serial.print("ifm Labz 2026\n");
  Serial.print("Board initialization...\n");
  return true;
}

/*!
 * \brief Initialize the ST7735 LCD display.
 *        Performs manual hardware reset (RST constructor arg is -1 on ESP32).
 * \return true on success.
 */
static bool LCD_init(void) {
  pinMode(LCD_CS_PIN, OUTPUT);
  digitalWrite(LCD_CS_PIN, HIGH);

  pinMode(LCD_BCKL_PIN, OUTPUT);
  digitalWrite(LCD_BCKL_PIN, HIGH);

  /* Manual hardware reset pulse */
  pinMode(LCD_RST_PIN, OUTPUT);
  digitalWrite(LCD_RST_PIN, HIGH);
  delay(100);
  digitalWrite(LCD_RST_PIN, LOW);
  delay(100);
  digitalWrite(LCD_RST_PIN, HIGH);
  delay(200);

  SPI.begin();
  lcd.initR(INITR_BLACKTAB);  
  lcd.setSPISpeed(16000000UL);
  lcd.setRotation(0);
  lcd.fillScreen(ST77XX_BLACK);
  lcd.setTextWrap(false);
  lcd.setTextSize(1);

  return true;
}

/*!
 * \brief Initialize the SD card on the shared SPI bus.
 *        Tries multiple SPI pin configs and frequencies (ESP32-specific).
 * \return true if SD card mounted successfully.
 */
static bool SD_init(void) {
  /* Deselect LCD before talking to SD on shared SPI bus */
  pinMode(LCD_CS_PIN, OUTPUT);
  digitalWrite(LCD_CS_PIN, HIGH);

  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);
  delay(10);

#if defined(ARDUINO_ARCH_ESP32)
  const uint8_t csCandidates[] = { SD_CS_PIN };
  const uint32_t freqs[] = { 1000000UL, 400000UL };
  const int8_t spiSckPins[] = { -1, 13 };
  const int8_t spiMisoPins[] = { -1, 12 };
  const int8_t spiMosiPins[] = { -1, 11 };

  for (uint8_t spiCfgIdx = 0; spiCfgIdx < (sizeof(spiSckPins) / sizeof(spiSckPins[0])); spiCfgIdx++) {
    SD.end();
    SPI.end();
    delay(2);

    if (spiSckPins[spiCfgIdx] < 0) {
      SPI.begin();
      Serial.println("Trying SPI default pin mapping");
    } else {
      SPI.begin(spiSckPins[spiCfgIdx], spiMisoPins[spiCfgIdx], spiMosiPins[spiCfgIdx], SD_CS_PIN);
      Serial.print("Trying SPI pins SCK=");
      Serial.print(spiSckPins[spiCfgIdx]);
      Serial.print(" MISO=");
      Serial.print(spiMisoPins[spiCfgIdx]);
      Serial.print(" MOSI=");
      Serial.println(spiMosiPins[spiCfgIdx]);
    }

    for (uint8_t csIdx = 0; csIdx < (sizeof(csCandidates) / sizeof(csCandidates[0])); csIdx++) {
      uint8_t csPin = csCandidates[csIdx];

      for (uint8_t freqIdx = 0; freqIdx < (sizeof(freqs) / sizeof(freqs[0])); freqIdx++) {
        SD.end();
        delay(5);

        Serial.print("Trying SD.begin(cs=");
        Serial.print(csPin);
        Serial.print(", freq=");
        Serial.print(freqs[freqIdx]);
        Serial.println(")");

        if (!SD.begin(csPin, SPI, freqs[freqIdx])) continue;

        uint8_t cardType = SD.cardType();
        if (cardType == CARD_NONE) {
          Serial.println("No SD card attached on this CS");
          SD.end();
          continue;
        }

        Serial.print("SD card type: ");
        if (cardType == CARD_MMC) Serial.println("MMC");
        else if (cardType == CARD_SD) Serial.println("SDSC");
        else if (cardType == CARD_SDHC) Serial.println("SDHC/SDXC");
        else Serial.println("UNKNOWN");

        /* Re-mount at higher frequency for faster reads */
        SD.end();
        delay(5);
        SD.begin(csPin, SPI, 4000000UL);
        return true;
      }
    }
  }

  Serial.println("All SD mount attempts failed");
  return false;
#else
  /* Non-ESP32 fallback */
  digitalWrite(LCD_CS_PIN, HIGH);
  return SD.begin(SD_CS_PIN);
#endif
}

/***************************************************************************************************
 *                                     UTILITY FUNCTIONS
 ***************************************************************************************************/

/*!
 * \brief Print elapsed time since startup to Serial.
 */
static void TimeElapsed() {
  //ToDo:  Calculate and print the time elapsed from the startup on serial monitor and also on the display
}

/*!
 * \brief Compute delta time between two timestamps, handling unsigned overflow.
 * \param StartTime  Initial timestamp (ms).
 * \param EndTime    Final timestamp (ms).
 * \return Elapsed time in milliseconds.
 */
static unsigned long computeDeltaTime(unsigned long StartTime, unsigned long EndTime) {
  unsigned long Delta = 0;
  unsigned long Max = 0xFF;
  if (StartTime <= EndTime) {
    Delta = EndTime - StartTime;
  } else {
    Delta = StartTime - EndTime;
    for (int i = 0; i < (sizeof(unsigned long) - 1); i++) {
      Max = ((Max << 8) + 0xFF);
    }
    Delta = Max - Delta;
  }
  return Delta;
}

/***************************************************************************************************
 *                                     SD CARD HELPER FUNCTIONS
 ***************************************************************************************************/

/*!
 * \brief Recursively print SD card directory contents to Serial.
 * \param Dir      File object for the directory to list.
 * \param NumTabs  Indentation level (pass 0 on first call).
 */
static void SD_printDirectory(File Dir, int NumTabs) {
  while (true) {
    File entry = Dir.openNextFile();
    if (!entry) break;

    for (uint8_t i = 0; i < NumTabs; i++) Serial.print('\t');
    Serial.print(entry.name());

    if (entry.isDirectory()) {
      Serial.println("/");
      SD_printDirectory(entry, NumTabs + 1);
    } else {
      Serial.print("\t\t");
      Serial.println(entry.size(), DEC);
    }
    entry.close();
  }
}

/*!
 * \brief Read BMP file names from SD card root directory.
 *        Skips directories and non-.bmp files.
 * \param Dir          File object for the directory (from SD.open("/")).
 * \param FilesList    Pointer to pre-allocated array for file names.
 * \param maxListSize  Maximum number of files to store.
 * \param maxNameSize  Maximum characters per file name.
 * \return Number of BMP files found and stored.
 */
static uint8_t SD_getFilesList(File Dir, char* FilesList, uint8_t maxListSize, uint8_t maxNameSize) {
  uint8_t FNameIdx = 0;
  char* DestPtr = FilesList;
  File entry = Dir.openNextFile();
  const char* fname;

  while ((entry != false) && (FNameIdx < maxListSize)) {
    if (!entry.isDirectory()) {
      fname = entry.name();
      const char* dot = strrchr(fname, '.');
      if (dot && (strcasecmp(dot, ".bmp") == 0)) {
        StringUtils_stringCopy(fname, DestPtr, maxNameSize);
        FNameIdx++;
        DestPtr = (char*)((char*)DestPtr + maxNameSize);
      }
    }
    entry.close();
    entry = Dir.openNextFile();
  }
  return FNameIdx;
}
