#include <Adafruit_GFX.h>    // Core graphics library
#include <MCUFRIEND_kbv.h>   // Hardware-specific library for 2.4-inch TFT
#include <TouchScreen.h>     // Touchscreen library
#include <SoftwareSerial.h>  // To communicate with ESP8266 via Serial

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

// SD card functionality removed - using ESP8266 web dashboard instead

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

SoftwareSerial nodeMCU(10, 11);  // RX, TX for communication with ESP8266
// Arduino Pin 10 (RX) -> ESP8266 D6 (GPIO12/TX)
// Arduino Pin 11 (TX) -> ESP8266 D5 (GPIO14/RX)

void setup() {
  Serial.begin(9600);
  nodeMCU.begin(9600);
  
  Serial.println("Arduino Restaurant POS Starting...");
  Serial.println("SoftwareSerial initialized on pins 10(RX), 11(TX)");
  Serial.println("SD card functionality removed - using ESP8266 web dashboard");
  
  uint16_t ID = tft.readID();
  tft.begin(ID);
  tft.setRotation(0);
  tft.fillScreen(BLACK);

  displayMenu();
  
  // Send ready signal to ESP8266
  nodeMCU.println("ARDUINO_READY");
  Serial.println("Sent ready signal to ESP8266");
  
  // Test communication
  delay(1000);
  Serial.println("Testing ESP8266 communication...");
  nodeMCU.println("TEST_MESSAGE");
  Serial.println("Sent test message to ESP8266");
}

// Function to send order to ESP8266 web dashboard
void sendOrderToESP8266() {
  // Send order to ESP8266 for web interface
  String orderData = "NEW_ORDER:" + currentOrder + "|" + String(totalAmount);
  nodeMCU.println(orderData);
  Serial.println("Sent to ESP8266: " + orderData);
  
  // Wait for acknowledgment
  unsigned long startTime = millis();
  bool ackReceived = false;
  
  while (millis() - startTime < 3000) { // Wait up to 3 seconds for ACK
    if (nodeMCU.available()) {
      String response = nodeMCU.readStringUntil('\n');
      response.trim();
      if (response == "ACK") {
        Serial.println("✓ Order acknowledged by ESP8266");
        ackReceived = true;
        break;
      }
    }
    delay(10);
  }
  
  if (!ackReceived) {
    Serial.println("⚠ No acknowledgment received from ESP8266");
  }
}

// Function to handle messages from ESP8266
void handleESP8266Messages() {
  if (nodeMCU.available()) {
    String message = nodeMCU.readStringUntil('\n');
    message.trim();
    
    if (message == "PING") {
      Serial.println("Received PING from ESP8266");
      nodeMCU.println("PONG");
    } else if (message == "ACK") {
      Serial.println("Received ACK from ESP8266");
    } else if (message.length() > 0) {
      Serial.println("Received from ESP8266: " + message);
    }
  }
}

void loop() {
  // Handle ESP8266 communication
  handleESP8266Messages();
  
  // Send periodic test message every 30 seconds
  static unsigned long lastTest = 0;
  if (millis() - lastTest > 30000) {
    nodeMCU.println("ARDUINO_HEARTBEAT");
    Serial.println("Sent heartbeat to ESP8266");
    lastTest = millis();
  }
  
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
      
      // Send order to ESP8266 web dashboard
      sendOrderToESP8266();
      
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
  
  delay(10); // Small delay to prevent overwhelming the system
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
