/* SAURS: Servo-Actuated Ultrasonic Radar System
   Hardware: Arduino Uno + V5 sensor shield, servo, HC-SR04 ultrasonic sensor,
             ST7735 1.8" TFT (SPI), 16x2 I2C LCD
   Built on a mini radar kit's sketch; we added the I2C LCD readout.
*/

#include <Servo.h>
#include <SPI.h>                // Communication protocol for the TFT screen
#include "Ucglib.h"             // Graphics library for the TFT
#include <Wire.h>               // I2C (communication for the LCD)
#include <LiquidCrystal_I2C.h>  // 16x2 character LCD

// Pin Definitions
#define trigPin 6   // Ultrasonic trigger pulse
#define echoPin 5   // Ultrasonic echo receiver
#define ServoPin 3  // PWM pin for servo control

// Screen Geometry & UI constants
int Ymax = 128;
int Xmax = 160;
int Xcent = Xmax / 2;  // Horizontal center of the screen
int base = 118;        // The vertical "floor" or origin of the radar arc
int scanline = 105;    // Length of the green scanning needle

// Hardware Objects
Servo baseServo;
Ucglib_ST7735_18x128x160_HWSPI ucg(/*cd=*/ 9, /*cs=*/ 10, /*reset=*/ 8);
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD at address 0x27, 16 columns, 2 rows

void setup(void) {
  // LCD Initialization
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Radar System");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // TFT Display and Sensor Initialization
  ucg.begin(UCG_FONT_MODE_SOLID);
  ucg.setRotate90();  // Landscape orientation

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  Serial.begin(115200);
  baseServo.attach(ServoPin);

  // Startup UI: Draw a green gradient background and title
  ucg.setFontMode(UCG_FONT_MODE_TRANSPARENT);
  ucg.setColor(0, 0, 100, 0);  // Dark green colors for gradient
  ucg.setColor(1, 0, 100, 0);
  ucg.setColor(2, 20, 20, 20);
  ucg.setColor(3, 20, 20, 20);
  ucg.drawGradientBox(0, 0, 160, 128);
  ucg.setColor(0, 255, 0);  // Pure green text
  ucg.setPrintPos(25, 40);
  ucg.setFont(ucg_font_logisoso18_tf);
  ucg.print("Mini Radar");

  // Calibration sweep: Slowly move servo to check range of motion
  for (int x = 0; x < 180; x += 5) {
    baseServo.write(x);
    delay(30);
  }

  baseServo.write(180);  // Move back to start position (far right)
  delay(500);
  cls();        // Clear TFT
  lcd.clear();  // Clear LCD
  ucg.setFont(ucg_font_orgv01_hr);
  ucg.setFontMode(UCG_FONT_MODE_SOLID);
}

// Function to refresh the numerical data on the I2C LCD
void updateLCD(int angle, int dist) {
  lcd.setCursor(0, 0);
  lcd.print("Angle: ");
  lcd.print(angle);
  lcd.print(" deg   ");  // Extra spaces overwrite old leftover digits
  lcd.setCursor(0, 1);
  lcd.print("Dist:  ");
  lcd.print(dist);
  lcd.print(" cm    ");
}

void loop(void) {
  int distance;

  // --- SWEEP 1: RIGHT TO LEFT (180 -> 4 degrees) ---
  fix();       // Draw the radar grid circles
  fix_font();  // Draw the distance labels (100cm, 75cm, etc.)
  for (int x = 180; x > 4; x -= 2) {
    baseServo.write(x);
    distance = calculateDistance();
    updateLCD(x, distance);

    // Draw Scanlines: Creates a "fading" needle effect using 3 lines
    ucg.setColor(0, 255, 0);  // Current position (bright green)
    ucg.drawLine(Xcent, base, scanline * cos(radians(x)) + Xcent, base - scanline * sin(radians(x)));

    ucg.setColor(0, 128, 0);  // Previous position (dim green)
    ucg.drawLine(Xcent, base, scanline * cos(radians(x + 2)) + Xcent, base - scanline * sin(radians(x + 2)));

    ucg.setColor(0, 0, 0);  // Old position (black/eraser)
    ucg.drawLine(Xcent, base, scanline * cos(radians(x + 4)) + Xcent, base - scanline * sin(radians(x + 4)));

    drawDetectedPoint(x, distance);       // Draw the red/yellow dots for objects
    if (x > 70 && x < 110) fix_font();    // Re-draw text if it was erased by the needle
    drawTFTData(x, distance);             // Update text at bottom of TFT
  }
  delay(50);
  cls();  // Clear screen for the return sweep

  // --- SWEEP 2: LEFT TO RIGHT (1 -> 176 degrees) ---
  fix();
  fix_font();
  for (int x = 1; x < 176; x += 2) {
    baseServo.write(x);
    distance = calculateDistance();
    updateLCD(x, distance);

    // Draw Scanlines: Trailing lines are now subtracted (x-2, x-4)
    ucg.setColor(0, 255, 0);
    ucg.drawLine(Xcent, base, scanline * cos(radians(x)) + Xcent, base - scanline * sin(radians(x)));
    ucg.setColor(0, 128, 0);
    ucg.drawLine(Xcent, base, scanline * cos(radians(x - 2)) + Xcent, base - scanline * sin(radians(x - 2)));
    ucg.setColor(0, 0, 0);
    ucg.drawLine(Xcent, base, scanline * cos(radians(x - 4)) + Xcent, base - scanline * sin(radians(x - 4)));

    drawDetectedPoint(x, distance);
    if (x > 70 && x < 110) fix_font();
    drawTFTData(x, distance);
  }
  delay(50);
  cls();
}

// --- Logic Modules ---

// Plots a point on the screen based on ultrasonic reading
void drawDetectedPoint(int x, int distance) {
  if (distance < 100) {
    // Red dot if object is within 100 cm
    ucg.setColor(255, 0, 0);
    ucg.drawDisc(1.15 * distance * cos(radians(x)) + Xcent, -(1.15 * distance * sin(radians(x))) + base, 1, UCG_DRAW_ALL);
  } else {
    // Yellow dot at the edge if no object detected within 100 cm
    ucg.setColor(255, 255, 0);
    ucg.drawDisc(116 * cos(radians(x)) + Xcent, -116 * sin(radians(x)) + base, 1, UCG_DRAW_ALL);
  }
}

// Prints current angle and distance at the bottom of the TFT
void drawTFTData(int x, int distance) {
  ucg.setColor(0, 0, 155);  // Blue text
  ucg.setPrintPos(0, 126);
  ucg.print("DEG: ");
  ucg.print(x);
  ucg.print("  ");
  ucg.setPrintPos(125, 126);
  ucg.print(distance);
  ucg.print("cm   ");
}

// Triggers the HC-SR04 and calculates distance in cm
int calculateDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // pulseIn measures the time (microseconds) it takes for the sound to return
  long duration = pulseIn(echoPin, HIGH);

  // Speed of sound = 0.034 cm/us. Divide by 2 because sound travels there and back.
  return duration * 0.034 / 2;
}

// Custom clear-screen function using small black boxes (faster than a full-screen fill)
void cls() {
  ucg.setColor(0, 0, 0);
  for (int s = 0; s < 128; s += 8)
    for (int t = 0; t < 160; t += 16)
      ucg.drawBox(t, s, 16, 8);
}

// Draws the text labels for the range rings
void fix_font() {
  ucg.setColor(0, 180, 0);
  ucg.setPrintPos(70, 15); ucg.print("100cm");
  ucg.setPrintPos(70, 32); ucg.print("75cm");
  ucg.setPrintPos(70, 60); ucg.print("50cm");
  ucg.setPrintPos(70, 89); ucg.print("25cm");
}

// Draws the background radar grid (the concentric semicircles)
void fix() {
  ucg.setColor(0, 40, 0);  // Very dim green
  ucg.drawCircle(Xcent, base + 1, 115, UCG_DRAW_UPPER_LEFT);
  ucg.drawCircle(Xcent, base + 1, 115, UCG_DRAW_UPPER_RIGHT);
  ucg.drawCircle(Xcent, base + 1, 86, UCG_DRAW_UPPER_LEFT);
  ucg.drawCircle(Xcent, base + 1, 86, UCG_DRAW_UPPER_RIGHT);
  ucg.drawCircle(Xcent, base + 1, 58, UCG_DRAW_UPPER_LEFT);
  ucg.drawCircle(Xcent, base + 1, 58, UCG_DRAW_UPPER_RIGHT);
  ucg.drawCircle(Xcent, base + 1, 29, UCG_DRAW_UPPER_LEFT);
  ucg.drawCircle(Xcent, base + 1, 29, UCG_DRAW_UPPER_RIGHT);
  ucg.drawLine(0, base + 1, Xmax, base + 1);  // Horizon line
}
