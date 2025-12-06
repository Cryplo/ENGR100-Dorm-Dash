// Dorm Dash Floor Navigation - Adafruit 2.4" TFT FeatherWing + Feather M0
// Enhanced version with animations, progress tracking, and visual effects
// 9 screens: Start screen + 7 floors + Thank you screen
// Install libraries: Adafruit_GFX, Adafruit_ILI9341

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// TFT FeatherWing uses hardware SPI on Feather M0
#define TFT_CS   9
#define TFT_DC   10
#define STMPE_CS 6

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC);

// FlySky receiver channel pin for knob VrA
const int KNOB_PIN = 5;  // VrA is on Channel 5

// Michigan colors
#define MAIZE 0xFFE0
#define MICHIGAN_BLUE 0x001F
#define RED 0xF800
#define DARK_BLUE 0x0010
#define LIGHT_BLUE 0x039F
#define WHITE 0xFFFF
#define GRAY 0x8410
#define DARK_GRAY 0x4208
#define GREEN 0x07E0
#define ORANGE 0xFD20

// Display dimensions (320x240 in landscape)
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define CENTER_X 160
#define CENTER_Y 120

// Animation variables
unsigned long animationTimer = 0;
int animationFrame = 0;
bool recordingBlink = false;
int progressBarValue = 0;
int elevatorPosition = 0;
bool transitioning = false;

// Variables
int currentScreen = 0;
int previousScreen = -1;
int totalScreens = 9;  // Start + 7 floors + Thank you
int actuatorValue = 0;
unsigned long lastChangeTime = 0;
unsigned long changeDelay = 300;
unsigned long screenStartTime = 0;

// Delivery tracking
int deliveryProgress = 0;
int totalDeliveries = 7;
bool floorsVisited[7] = {false, false, false, false, false, false, false};
int currentFloor = 0;
unsigned long deliveryStartTime = 0;

void setup() {
  pinMode(KNOB_PIN, INPUT);
  
  Serial.begin(9600);
  
  // Initialize TFT
  tft.begin();
  tft.setRotation(1);
  
  // Splash screen animation
  showSplashScreen();
  delay(2000);
  
  tft.fillScreen(MICHIGAN_BLUE);
  deliveryStartTime = millis();
  
  Serial.println("Dorm Dash Display Ready!");
  displayScreen(currentScreen);
  screenStartTime = millis();
}

void loop() {
  // Read PWM signal from FlySky receiver VrA knob
  actuatorValue = pulseIn(KNOB_PIN, HIGH, 25000);
  
  // Debug output
  Serial.print("VrA Knob: ");
  Serial.print(actuatorValue);
  Serial.print(" | Screen: ");
  Serial.println(currentScreen + 1);
  
  // Map knob value to screen number (0-8)
  if (actuatorValue > 900 && actuatorValue < 2100) {
    int screenFromKnob = map(actuatorValue, 1000, 2000, 0, totalScreens);
    screenFromKnob = constrain(screenFromKnob, 0, totalScreens - 1);
    
    if (screenFromKnob != currentScreen && millis() - lastChangeTime > changeDelay) {
      previousScreen = currentScreen;
      currentScreen = screenFromKnob;
      
      // Track floor visits
      if (currentScreen >= 1 && currentScreen <= 7) {
        if (!floorsVisited[currentScreen - 1]) {
          floorsVisited[currentScreen - 1] = true;
          deliveryProgress++;
        }
        currentFloor = currentScreen;
      }
      
      // Transition animation
      performScreenTransition();
      displayScreen(currentScreen);
      lastChangeTime = millis();
      screenStartTime = millis();
    }
  }
  
  // Update animations
  updateAnimations();
  
  delay(100);
}

void showSplashScreen() {
  tft.fillScreen(MICHIGAN_BLUE);
  
  // Calculate centered logo position
  // Logo width: DOR(72px) + M(36px) + DASH(96px) = 204px at size 4/6
  int logoX = (SCREEN_WIDTH - 204) / 2;
  
  // Animated loading
  for (int i = 0; i < 3; i++) {
    drawBigDormDashLogo(logoX, 80);
    delay(300);
    tft.fillRect(0, 75, SCREEN_WIDTH, 70, MICHIGAN_BLUE);
    delay(200);
  }
  
  drawBigDormDashLogo(logoX, 80);
  
  // Loading bar - centered
  int barWidth = 200;
  int barHeight = 20;
  int barX = (SCREEN_WIDTH - barWidth) / 2;
  int barY = 160;
  
  tft.drawRect(barX, barY, barWidth, barHeight, WHITE);
  
  for (int i = 0; i < barWidth - 4; i += 5) {
    tft.fillRect(barX + 2, barY + 2, i, barHeight - 4, MAIZE);
    delay(20);
  }
  
  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  // "INITIALIZING..." is 16 chars, each char is 12px wide at size 2 = 192px
  int initWidth = 16 * 12;
  tft.setCursor((SCREEN_WIDTH - initWidth) / 2, 195);
  tft.println("INITIALIZING...");
  
  delay(300);
  
  // Clear the progress bar and text after loading is complete
  tft.fillRect(0, 155, SCREEN_WIDTH, 60, MICHIGAN_BLUE);
}

void performScreenTransition() {
  transitioning = true;
  
  // Wipe transition effect
  for (int x = 0; x < SCREEN_WIDTH; x += 10) {
    tft.fillRect(x, 0, 10, SCREEN_HEIGHT, MICHIGAN_BLUE);
    delay(5);
  }
  
  transitioning = false;
}

void updateAnimations() {
  unsigned long currentTime = millis();
  
  // Update animation frame every 500ms
  if (currentTime - animationTimer > 500) {
    animationFrame++;
    animationTimer = currentTime;
    recordingBlink = !recordingBlink;
    
    // Update specific screen animations
    if (currentScreen == 0) {
      updateStartScreenAnimation();
    } else if (currentScreen == 8) {
      updateThankYouAnimation();
    }
  }
}

void updateStartScreenAnimation() {
  // Blinking recording indicator
  int recordY = 190;
  if (recordingBlink) {
    tft.fillCircle(CENTER_X - 75, recordY, 8, RED);
  } else {
    tft.fillCircle(CENTER_X - 75, recordY, 8, DARK_GRAY);
  }
}

void updateFloorScreenAnimation() {
  // Animated elevator indicator
  elevatorPosition = (elevatorPosition + 2) % 40;
  int elevatorX = 10;
  int elevatorY = 50 + elevatorPosition;
  
  // Clear previous position
  tft.fillRect(elevatorX - 2, 50, 8, 100, MICHIGAN_BLUE);
  
  // Draw moving elevator
  tft.fillRect(elevatorX, elevatorY, 4, 20, MAIZE);
  tft.drawRect(elevatorX - 1, elevatorY - 1, 6, 22, WHITE);
}

void updateThankYouAnimation() {
  // Pulsing stars animation
  int starPositions[][2] = {{30, 100}, {290, 100}, {160, 210}};
  
  for (int i = 0; i < 3; i++) {
    int size = 3 + (animationFrame % 3);
    drawStar(starPositions[i][0], starPositions[i][1], size, MAIZE);
  }
}

void displayScreen(int screenNum) {
  tft.fillScreen(MICHIGAN_BLUE);
  
  if (screenNum == 0) {
    // Screen 1: Delivery in Process / Camera Recording
    // Calculate centered logo position
    int logoX = (SCREEN_WIDTH - 204) / 2;
    drawBigDormDashLogo(logoX, 25);
    
    // Decorative border
    drawDecorativeBorder();
    
    // "DELIVERY IN PROGRESS" - centered
    tft.setTextColor(MAIZE);
    tft.setTextSize(3);
    // "DELIVERY IN" is 11 chars * 18px = 198px
    int deliveryWidth = 11 * 18;
    tft.setCursor((SCREEN_WIDTH - deliveryWidth) / 2, 105);
    tft.println("DELIVERY IN");
    
    // "PROGRESS" is 8 chars * 18px = 144px
    int progressWidth = 8 * 18;
    tft.setCursor((SCREEN_WIDTH - progressWidth) / 2, 135);
    tft.println("PROGRESS");
    
    // Camera recording indicator - centered
    int recordY = 190;
    int cameraTextWidth = 6 * 12; // "CAMERA" is 6 chars at size 2 = 72px
    int recordingTextWidth = 9 * 12; // "RECORDING" is 9 chars at size 2 = 108px
    
    tft.fillCircle(CENTER_X - 75, recordY, 8, RED);
    tft.setCursor(CENTER_X - 75 + 15, recordY - 7);
    tft.setTextColor(RED);
    tft.setTextSize(2);
    tft.println("CAMERA");
    tft.setCursor(CENTER_X - 75 + 15 - 18, recordY + 13);
    tft.println("RECORDING");
    
  } else if (screenNum >= 1 && screenNum <= 7) {
    // Screens 2-8: Floor 1-7 requests
    int floorNum = screenNum;
    
    // Decorative header
    drawFloorHeader(floorNum);
    
    // "OPEN ELEVATOR TO" text - centered at top
    tft.setTextColor(WHITE);
    tft.setTextSize(2);
    // "OPEN ELEVATOR TO" is 16 chars * 12px = 192px at size 2
    int elevatorWidth = 16 * 12;
    tft.setCursor((SCREEN_WIDTH - elevatorWidth) / 2, 15);
    tft.println("OPEN ELEVATOR TO");
    
    // Big floor number with decorative frame
    drawFloorNumberFrame(floorNum);
    
    // Help text - centered
    tft.setTextColor(WHITE);
    tft.setTextSize(3);
    int helpWidth = 11 * 18;
    tft.setCursor((SCREEN_WIDTH - helpWidth) / 2, 135);
    tft.println("Please help");
    
    int reachWidth = 12 * 18;
    tft.setCursor((SCREEN_WIDTH - reachWidth) / 2, 165);
    tft.println("me reach it");
    
    // Centered logo at bottom
    drawCenteredLogo(205);
    
  } else if (screenNum == 8) {
    // Screen 9: Thank You screen
    drawBigDormDashLogo(CENTER_X - 115, 35);
    
    // Decorative celebration elements
    drawCelebrationElements();
    
    // Giant "THANK YOU!" message - centered
    tft.setTextColor(MAIZE);
    tft.setTextSize(4);
    int thankWidth = 11 * 24;
    tft.setCursor((SCREEN_WIDTH - thankWidth) / 2 + 5, 130);
    tft.println("THANK YOU!");
    
    // "Delivery Complete!" - centered
    tft.setTextColor(WHITE);
    tft.setTextSize(2);
    int completeWidth = 18 * 12;
    tft.setCursor((SCREEN_WIDTH - completeWidth) / 2, 180);
    tft.println("Delivery Complete!");
    
    // Delivery summary
    drawDeliverySummary();
  }
  
  Serial.print("Displaying Screen ");
  Serial.println(screenNum + 1);
}

void drawDecorativeBorder() {
  // Corner decorations
  for (int i = 0; i < 15; i += 3) {
    tft.drawLine(0, i, i, 0, MAIZE);
    tft.drawLine(SCREEN_WIDTH - 1 - i, 0, SCREEN_WIDTH - 1, i, MAIZE);
    tft.drawLine(0, SCREEN_HEIGHT - 1 - i, i, SCREEN_HEIGHT - 1, MAIZE);
    tft.drawLine(SCREEN_WIDTH - 1 - i, SCREEN_HEIGHT - 1, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1 - i, MAIZE);
  }
}

void drawFloorHeader(int floorNum) {
  // Removed gradient header - keeping clean blue background
}

void drawFloorNumberFrame(int floorNum) {
  // Larger decorative frame around floor number - centered
  int frameW = 280;
  int frameH = 70;
  int frameX = (SCREEN_WIDTH - frameW) / 2;
  int frameY = 50;
  
  // Double border effect
  tft.drawRect(frameX, frameY, frameW, frameH, MAIZE);
  tft.drawRect(frameX + 2, frameY + 2, frameW - 4, frameH - 4, LIGHT_BLUE);
  
  // Floor number inside frame - perfectly centered
  tft.setTextColor(MAIZE);
  tft.setTextSize(6);
  String floorText = "FLOOR " + String(floorNum);
  // Calculate text width: 6 chars * 36px = 216px for "FLOOR ", 1 char * 36px = 36px for number
  int textWidth = 7 * 36;
  int textX = (SCREEN_WIDTH - textWidth) / 2 + 10;
  tft.setCursor(textX, frameY + 15);
  tft.println(floorText);
}

void drawFloorStatusIndicators(int currentFloor) {
  // Small indicators showing which floors have been visited
  int indicatorY = 185;
  int startX = 50;
  int spacing = 30;
  
  for (int i = 0; i < 7; i++) {
    int x = startX + (i * spacing);
    
    if (floorsVisited[i]) {
      tft.fillCircle(x, indicatorY, 5, GREEN);
      tft.drawCircle(x, indicatorY, 6, WHITE);
    } else if (i == currentFloor - 1) {
      tft.fillCircle(x, indicatorY, 5, ORANGE);
      tft.drawCircle(x, indicatorY, 6, MAIZE);
    } else {
      tft.drawCircle(x, indicatorY, 5, GRAY);
    }
    
    // Floor number labels
    tft.setTextColor(WHITE);
    tft.setTextSize(1);
    tft.setCursor(x - 3, indicatorY + 10);
    tft.print(i + 1);
  }
}

void drawCelebrationElements() {
  // Confetti-like dots
  int confettiPositions[][2] = {
    {40, 110}, {80, 95}, {120, 108}, {200, 95}, {240, 110}, {280, 100},
    {30, 170}, {90, 165}, {230, 168}, {270, 172}
  };
  
  uint16_t colors[] = {MAIZE, GREEN, ORANGE, RED};
  
  for (int i = 0; i < 10; i++) {
    uint16_t color = colors[i % 4];
    tft.fillCircle(confettiPositions[i][0], confettiPositions[i][1], 3, color);
  }
}

void drawDeliverySummary() {
  // Summary stats at bottom
  unsigned long deliveryTime = (millis() - deliveryStartTime) / 1000;
  int minutes = deliveryTime / 60;
  int seconds = deliveryTime % 60;
  
  tft.setTextColor(LIGHT_BLUE);
  tft.setTextSize(1);
  tft.setCursor(CENTER_X - 80, 210);
  tft.print("Floors Delivered: ");
  tft.print(deliveryProgress);
  tft.print("/");
  tft.println(totalDeliveries);
  
  tft.setCursor(CENTER_X - 60, 225);
  tft.print("Time: ");
  tft.print(minutes);
  tft.print("m ");
  tft.print(seconds);
  tft.println("s");
}

void drawProgressBar(int x, int y, int w, int h, int current, int total) {
  // Draw progress bar outline
  tft.drawRect(x, y, w, h, WHITE);
  
  // Calculate fill width
  int fillWidth = map(current, 0, total, 0, w - 4);
  
  // Draw filled portion with gradient effect
  for (int i = 0; i < fillWidth; i++) {
    uint16_t color = (i % 2 == 0) ? MAIZE : ORANGE;
    tft.drawFastVLine(x + 2 + i, y + 2, h - 4, color);
  }
  
  // Progress text
  tft.setTextColor(WHITE);
  tft.setTextSize(1);
  tft.setCursor(x + w + 5, y + 3);
  tft.print(current);
  tft.print("/");
  tft.print(total);
}

void drawStar(int x, int y, int size, uint16_t color) {
  // Draw a simple 4-pointed star
  tft.fillCircle(x, y, size, color);
  tft.drawFastVLine(x, y - size * 2, size * 4, color);
  tft.drawFastHLine(x - size * 2, y, size * 4, color);
  
  // Diagonal lines
  for (int i = -size; i <= size; i++) {
    tft.drawPixel(x + i, y + i, color);
    tft.drawPixel(x + i, y - i, color);
  }
}

void drawCenteredLogo(int y) {
  // Calculate actual logo width: DOR(54px) + M(30px) + DASH(72px) = 156px
  int totalWidth = 156;
  int startX = (SCREEN_WIDTH - totalWidth) / 2;
  
  tft.fillRect(0, y - 5, SCREEN_WIDTH, 50, MICHIGAN_BLUE);
  
  tft.setTextSize(3);
  
  // "DOR"
  tft.setTextColor(WHITE);
  tft.setCursor(startX, y);
  tft.print("DOR");
  
  // "M"
  tft.setTextColor(MAIZE);
  tft.setTextSize(5);
  tft.setCursor(startX + 54, y - 8);
  tft.print("M");
  
  // "DASH"
  tft.setTextColor(WHITE);
  tft.setTextSize(3);
  tft.setCursor(startX + 84, y);
  tft.print("DASH");
}

void drawBigDormDashLogo(int x, int y) {
  tft.fillRect(x - 5, y - 5, 240, 70, MICHIGAN_BLUE);
  
  tft.setTextSize(4);
  
  // "DOR"
  tft.setTextColor(WHITE);
  tft.setCursor(x, y);
  tft.print("DOR");
  
  // "M"
  tft.setTextColor(MAIZE);
  tft.setTextSize(6);
  tft.setCursor(x + 72, y - 8);
  tft.print("M");
  
  // "DASH"
  tft.setTextColor(WHITE);
  tft.setTextSize(4);
  tft.setCursor(x + 108, y);
  tft.print("DASH");
}
