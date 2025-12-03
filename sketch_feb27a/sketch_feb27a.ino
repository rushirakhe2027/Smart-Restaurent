
#include <Adafruit_GrayOLED.h>
#include <Adafruit_SPITFT.h>
#include <Adafruit_SPITFT_Macros.h>
#include <gfxfont.h>
#include <Adafruit_GFX.h>    // Core graphics library
#include <MCUFRIEND_kbv.h>   // Hardware-specific library for 2.4-inch TFT
#include <TouchScreen.h>     // Touchscreen library
#include <SoftwareSerial.h>  // To communicate with NodeMCU via Serial
#include <SD.h>             // SD card library
#include <SPI.h>            // Required for SD card

MCUFRIEND_kbv tft;
#define BLACK   0x0000
#define WHITE   0xFFFF  
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF

// Touch screen pins, calibration settings
#define YP A3  // Must be an analog pin, use "An" notation!
#define XM A2  // Must be an analog pin, use "An" notation!
#define YM 9   // Can be a digital pin
#define XP 8   // Can be a digit  al pin

#define SD_CS 53  // SD card chip select pin for Arduino Mega

#define TS_MINX 120
#define TS_MAXX 900
#define TS_MINY 100
#define TS_MAXY 940

TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

const int menuItems = 10; // Number of menu items
String menu[] = {"Pizza - 200rs", "Burger - 150rs", "Pasta - 250rs", "Fries - 100rs", "Water - 30rs",
                 "Coke - 50rs", "Sandwich - 175rs", "Juice - 120rs", "Soup - 80rs", "Ice Cream - 90rs"};
const int maxVisibleItems = 5; // Number of items visible on the screen at once
int firstVisibleIndex = 0;     // Index of the first visible menu item

int totalAmount = 0; // Variable to store total order amount
String currentOrder = ""; // String to store current order items

SoftwareSerial nodeMCU(10, 11);  // RX, TX for communication with NodeMCU

void setup() {
  Serial.begin(9600);
  nodeMCU.begin(9600);
  
  // Initialize SD card
  if (!SD.begin(SD_CS)) {
    Serial.println("SD card initialization failed!");
    return;
  }
  Serial.println("SD card initialized successfully");
  
  uint16_t ID = tft.readID();
  tft.begin(ID);
  tft.setRotation(0);
  tft.fillScreen(BLACK);

  displayMenu();
}

// Function to save order to SD card
void saveOrderToSD() {
  // Create a filename with timestamp
  String filename = "order_" + String(millis()) + ".txt";
  
  // Open file for writing
  File orderFile = SD.open(filename, FILE_WRITE);
  
  if (orderFile) {
    orderFile.println("Order Details:");
    orderFile.println(currentOrder);
    orderFile.println("Total Amount: Rs." + String(totalAmount));
    orderFile.println("Time: " + String(millis()));
    orderFile.close();
    
    // Send order to NodeMCU for web interface
    nodeMCU.println("NEW_ORDER:" + currentOrder + "|" + String(totalAmount));
  }
}

void loop() {
  TSPoint p = ts.getPoint();

  if (p.z > 10 && p.z < 1000) {
    int touchX = map(p.x, TS_MINX, TS_MAXX, 0, tft.width());
    int touchY = map(p.y, TS_MINY, TS_MAXY, 0, tft.height());

    pinMode(XM, OUTPUT);
    pinMode(YP, OUTPUT);

    // Check if "Up" button is pressed
    if (touchX > 0 && touchX < 120 && touchY > 270 && touchY < 320) {
      if (firstVisibleIndex > 0) {
        firstVisibleIndex--;
        displayMenu();
      }
    }

    // Check if "Down" button is pressed
    if (touchX > 120 && touchX < 240 && touchY > 270 && touchY < 320) {
      if (firstVisibleIndex + maxVisibleItems < menuItems) {
        firstVisibleIndex++;
        displayMenu();
      }
    }

    // Modified Bill button behavior
    if (touchX > 0 && touchX < 120 && touchY > 0 && touchY < 50) {
      tft.fillScreen(BLACK);
      tft.setCursor(10, 10);
      tft.setTextColor(CYAN);
      tft.setTextSize(2);
      tft.println("Order Summary:");
      
      tft.setCursor(10, 50);
      tft.setTextColor(WHITE);
      tft.println(currentOrder);
      
      tft.setCursor(10, 280);
      tft.setTextColor(YELLOW);
      tft.println("Total: Rs." + String(totalAmount));
      
      // Save order to SD card
      saveOrderToSD();
      
      delay(3000); // Show summary for 3 seconds
      
      // Reset for new order
      totalAmount = 0;
      currentOrder = "";
      displayMenu();
    }

    // Check if "Call Waiter" button is pressed
    if (touchX > 120 && touchX < 240 && touchY > 0 && touchY < 50) {
      tft.fillRect(0, 0, 240, 320, BLACK);
      tft.setCursor(10, 10);
      tft.setTextColor(GREEN);
      tft.setTextSize(2);
      tft.println("Waiter Called!");
      delay(2000);
      displayMenu();
    }

    // Check if any menu item is pressed
    for (int i = 0; i < maxVisibleItems; i++) {
      int menuIndex = firstVisibleIndex + i;
      if (menuIndex >= menuItems) break;

      int xStart = 0;
      int yStart = 50 + (i * 40);
      if (touchX > xStart && touchX < 240 && touchY > yStart && touchY < (yStart + 40)) {
        totalAmount += getItemPrice(menuIndex);
        currentOrder += menu[menuIndex] + "\n"; // Add item to current order
        
        tft.fillRect(xStart, yStart, 240, 40, GREEN);
        tft.setCursor(10, yStart + 10);
        tft.setTextColor(BLACK);
        tft.setTextSize(2);
        tft.println(menu[menuIndex] + " Added!");
        delay(1000);
        displayMenu();
      }
    }
  }
}

void displayMenu() {
  tft.fillScreen(BLACK);

  // Draw "Up" button
  tft.fillRect(0, 270, 120, 50, BLUE);
  tft.setCursor(10, 285);
  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  tft.println("Up");

  // Draw "Down" button
  tft.fillRect(120, 270, 120, 50, BLUE);
  tft.setCursor(130, 285);
  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  tft.println("Down");

  // Draw "Bill" button
  tft.fillRect(0, 0, 120, 50, RED);
  tft.setCursor(10, 15);
  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  tft.println("Bill");

  // Draw "Call Waiter" button
  tft.fillRect(120, 0, 120, 50, GREEN);
  tft.setCursor(130, 15);
  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  tft.println("Waiter");

  // Draw visible menu items
  for (int i = 0; i < maxVisibleItems; i++) {
    int menuIndex = firstVisibleIndex + i;
    if (menuIndex >= menuItems) break;

    int xStart = 0;
    int yStart = 50 + (i * 40);
    tft.fillRect(xStart, yStart, 240, 40, RED);
    tft.drawRect(xStart, yStart, 240, 40, WHITE);
    tft.setCursor(10, yStart + 10);
    tft.setTextColor(WHITE);
    tft.setTextSize(2);
    tft.println(menu[menuIndex]);
  }

  // Footer text
  tft.setCursor(10, 300);
  tft.setTextColor(WHITE);
  tft.setTextSize(1);
  tft.println("Touch item to order");
}

int getItemPrice(int index) {
  switch (index) {
    case 0: return 200; 
    case 1: return 150;
    case 2: return 250;
    case 3: return 100;
    case 4: return 30;
    case 5: return 50;
    case 6: return 175;
    case 7: return 120;
    case 8: return 80;
    case 9: return 90;
    default: return 0;
  }
}
