#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>

const char* ssid = "Airtel_rush_2027";
const char* password = "Rushi@2027";

ESP8266WebServer server(80);
SoftwareSerial arduinoSerial(13, 15); // RX: GPIO13 (D7), TX: GPIO15 (D8)

struct Order {
  String items;
  int amount;
  unsigned long timestamp;
};

const int MAX_ORDERS = 50;
Order orders[MAX_ORDERS];
int orderCount = 0;
int totalRevenue = 0;

void setup() {
  Serial.begin(9600);
  arduinoSerial.begin(9600);

  while(Serial.available()) Serial.read();
  while(arduinoSerial.available()) arduinoSerial.read();

  WiFi.begin(ssid, password);
  Serial.println("Connecting to WiFi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", []() {
    String html = "<!DOCTYPE html><html><head>"
                 "<meta charset='UTF-8'>"
                 "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                 "<title>Restaurant POS Dashboard</title>"
                 "<style>"
                 "* { box-sizing: border-box; font-family: 'Segoe UI', Arial, sans-serif; }"
                 "body { margin: 0; padding: 20px; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; }"
                 ".dashboard { max-width: 1200px; margin: 0 auto; }"
                 ".header { background: rgba(255,255,255,0.95); padding: 20px; border-radius: 15px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); margin-bottom: 20px; display: flex; justify-content: space-between; align-items: center; backdrop-filter: blur(10px); }"
                 ".header h1 { margin: 0; background: linear-gradient(45deg, #667eea, #764ba2); -webkit-background-clip: text; -webkit-text-fill-color: transparent; font-size: 2rem; }"
                 ".live-indicator { display: flex; align-items: center; font-weight: bold; color: #4CAF50; }"
                 ".live-dot { width: 12px; height: 12px; background: #4CAF50; border-radius: 50%; margin-right: 8px; animation: pulse 1.5s infinite; box-shadow: 0 0 10px #4CAF50; }"
                 "@keyframes pulse { 0% { opacity: 1; transform: scale(1); } 50% { opacity: 0.7; transform: scale(1.1); } 100% { opacity: 1; transform: scale(1); } }"
                 ".stats { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 20px; margin-bottom: 20px; }"
                 ".stat-card { background: rgba(255,255,255,0.95); padding: 25px; border-radius: 15px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); transition: all 0.3s ease; backdrop-filter: blur(10px); }"
                 ".stat-card:hover { transform: translateY(-8px); box-shadow: 0 12px 40px rgba(0,0,0,0.15); }"
                 ".stat-card h3 { margin: 0; color: #666; font-size: 1.1rem; font-weight: 600; }"
                 ".stat-card p { margin: 15px 0 0; font-size: 2.5rem; font-weight: bold; background: linear-gradient(45deg, #667eea, #764ba2); -webkit-background-clip: text; -webkit-text-fill-color: transparent; }"
                 ".stat-card .trend { font-size: 0.9rem; color: #4CAF50; margin-top: 8px; font-weight: 500; }"
                 ".orders { background: rgba(255,255,255,0.95); padding: 25px; border-radius: 15px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); backdrop-filter: blur(10px); }"
                 ".orders h2 { margin: 0 0 20px 0; color: #333; font-size: 1.5rem; }"
                 ".order-item { border-bottom: 1px solid rgba(238,238,238,0.8); padding: 20px 0; animation: slideIn 0.5s ease; transition: all 0.3s ease; }"
                 ".order-item:hover { background: rgba(102,126,234,0.05); border-radius: 10px; margin: 0 -10px; padding: 20px 10px; }"
                 "@keyframes slideIn { from { opacity: 0; transform: translateX(-20px); } to { opacity: 1; transform: translateX(0); } }"
                 ".order-item:last-child { border-bottom: none; }"
                 ".order-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; }"
                 ".order-time { color: #666; font-size: 0.9rem; }"
                 ".order-amount { font-weight: bold; color: #4CAF50; font-size: 1.3rem; }"
                 ".order-items { color: #444; line-height: 1.6; font-size: 1rem; }"
                 ".last-update { text-align: right; color: #666; font-size: 0.85rem; margin-top: 15px; }"
                 ".no-orders { text-align: center; color: #666; font-style: italic; padding: 40px 0; font-size: 1.1rem; }"
                 ".refresh-btn { background: linear-gradient(45deg, #667eea, #764ba2); color: white; border: none; padding: 12px 24px; border-radius: 25px; cursor: pointer; font-size: 1rem; transition: all 0.3s ease; font-weight: 500; }"
                 ".refresh-btn:hover { transform: scale(1.05); box-shadow: 0 4px 15px rgba(102,126,234,0.4); }"
                 ".test-btn { background: linear-gradient(45deg, #FF6B6B, #FF8E53); color: white; border: none; padding: 12px 24px; border-radius: 25px; cursor: pointer; font-size: 1rem; transition: all 0.3s ease; font-weight: 500; margin-left: 10px; }"
                 ".test-btn:hover { transform: scale(1.05); box-shadow: 0 4px 15px rgba(255,107,107,0.4); }"
                 ".connection-status { padding: 10px 20px; border-radius: 10px; margin-bottom: 20px; font-weight: 500; }"
                 ".connected { background: rgba(76,175,80,0.1); color: #4CAF50; border: 1px solid #4CAF50; }"
                 ".disconnected { background: rgba(244,67,54,0.1); color: #F44336; border: 1px solid #F44336; }"
                 "</style>"
                 "<script>"
                 "let lastOrderCount = 0;"
                 "let lastRevenue = 0;"
                 "let connectionStatus = 'connected';"
                 "function animateValue(element, start, end, duration) {"
                 "  let startTimestamp = null;"
                 "  const step = (timestamp) => {"
                 "    if (!startTimestamp) startTimestamp = timestamp;"
                 "    const progress = Math.min((timestamp - startTimestamp) / duration, 1);"
                 "    const current = Math.floor(progress * (end - start) + start);"
                 "    element.textContent = current;"
                 "    if (progress < 1) {"
                 "      window.requestAnimationFrame(step);"
                 "    }"
                 "  };"
                 "  window.requestAnimationFrame(step);"
                 "}"
                 "function refreshData() {"
                 "  fetch('/data').then(response => response.json()).then(data => {"
                 "    connectionStatus = 'connected';"
                 "    document.getElementById('connection-status').className = 'connection-status connected';"
                 "    document.getElementById('connection-status').textContent = 'Connected to Arduino - Receiving data';"
                 "    const totalOrdersEl = document.getElementById('total-orders');"
                 "    const totalRevenueEl = document.getElementById('total-revenue');"
                 "    const avgOrderValueEl = document.getElementById('avg-order-value');"
                 "    if (data.orderCount !== lastOrderCount) {"
                 "      animateValue(totalOrdersEl, lastOrderCount, data.orderCount, 500);"
                 "      lastOrderCount = data.orderCount;"
                 "    }"
                 "    if (data.totalRevenue !== lastRevenue) {"
                 "      const revenueStart = parseInt(totalRevenueEl.textContent.replace('Rs.', '')) || 0;"
                 "      animateValue(totalRevenueEl, revenueStart, data.totalRevenue, 500);"
                 "      setTimeout(() => { totalRevenueEl.textContent = 'Rs.' + data.totalRevenue; }, 500);"
                 "      lastRevenue = data.totalRevenue;"
                 "    }"
                 "    const avgValue = data.orderCount > 0 ? Math.round(data.totalRevenue / data.orderCount) : 0;"
                 "    avgOrderValueEl.textContent = 'Rs.' + avgValue;"
                 "    let ordersHtml = '';"
                 "    if (data.orders.length === 0) {"
                 "      ordersHtml = '<div class=\"no-orders\">No orders yet. Touch items on Arduino screen to place orders...</div>';"
                 "    } else {"
                 "      data.orders.forEach(order => {"
                 "        const date = new Date(order.timestamp);"
                 "        const timeStr = date.toLocaleTimeString('en-IN', { hour12: true });"
                 "        ordersHtml = `"
                 "          <div class='order-item'>"
                 "            <div class='order-header'>"
                 "              <span class='order-time'>${timeStr}</span>"
                 "              <span class='order-amount'>Rs.${order.amount}</span>"
                 "            </div>"
                 "            <div class='order-items'>${order.items.replace(/\\n/g, '<br>')}</div>"
                 "          </div>` + ordersHtml;"
                 "      });"
                 "    }"
                 "    const ordersList = document.getElementById('orders-list');"
                 "    if (ordersList.innerHTML !== ordersHtml) {"
                 "      ordersList.innerHTML = ordersHtml;"
                 "    }"
                 "    document.getElementById('last-update').textContent = 'Last updated: ' + new Date().toLocaleTimeString('en-IN', { hour12: true });"
                 "  }).catch(error => {"
                 "    console.error('Error fetching data:', error);"
                 "    connectionStatus = 'disconnected';"
                 "    document.getElementById('connection-status').className = 'connection-status disconnected';"
                 "    document.getElementById('connection-status').textContent = 'Connection error - Check Arduino connection';"
                 "  });"
                 "}"
                 "function addTestOrder() {"
                 "  fetch('/test').then(response => response.text()).then(data => {"
                 "    console.log('Test order added:', data);"
                 "    refreshData();"
                 "  }).catch(error => {"
                 "    console.error('Error adding test order:', error);"
                 "  });"
                 "}"
                 "function manualRefresh() {"
                 "  refreshData();"
                 "}"
                 "setInterval(refreshData, 2000);"
                 "document.addEventListener('DOMContentLoaded', refreshData);"
                 "</script>"
                 "</head><body>"
                 "<div class='dashboard'>"
                 "<div class='header'>"
                 "<h1>Restaurant POS Dashboard</h1>"
                 "<div class='live-indicator'><div class='live-dot'></div>LIVE</div>"
                 "</div>"
                 "<div id='connection-status' class='connection-status connected'>Connecting to Arduino...</div>"
                 "<div class='stats'>"
                 "<div class='stat-card'>"
                 "<h3>Total Orders</h3>"
                 "<p id='total-orders'>0</p>"
                 "<div class='trend'>Live tracking</div>"
                 "</div>"
                 "<div class='stat-card'>"
                 "<h3>Total Revenue</h3>"
                 "<p id='total-revenue'>Rs.0</p>"
                 "<div class='trend'>Real-time updates</div>"
                 "</div>"
                 "<div class='stat-card'>"
                 "<h3>Average Order Value</h3>"
                 "<p id='avg-order-value'>Rs.0</p>"
                 "<div class='trend'>Auto-calculated</div>"
                 "</div>"
                 "</div>"
                 "<div class='orders'>"
                 "<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px;'>"
                 "<h2>Recent Orders</h2>"
                 "<div>"
                 "<button class='refresh-btn' onclick='manualRefresh()'>Refresh</button>"
                 "<button class='test-btn' onclick='addTestOrder()'>Add Test Order</button>"
                 "</div>"
                 "</div>"
                 "<div id='orders-list'></div>"
                 "<div id='last-update' class='last-update'></div>"
                 "</div>"
                 "</div></body></html>";
    server.send(200, "text/html", html);
  });

  server.on("/data", []() {
    DynamicJsonDocument doc(4096);
    doc["orderCount"] = orderCount;
    doc["totalRevenue"] = totalRevenue;

    JsonArray ordersArray = doc.createNestedArray("orders");
    int displayCount = min(orderCount, 15);
    for(int i = orderCount - 1; i >= orderCount - displayCount; i--) {
      if(i >= 0) {
        JsonObject order = ordersArray.createNestedObject();
        order["items"] = orders[i].items;
        order["amount"] = orders[i].amount;
        order["timestamp"] = orders[i].timestamp;
      }
    }

    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
  });

  server.on("/test", []() {
    addTestOrder();
    server.send(200, "text/plain", "Test order added successfully");
  });

  server.begin();
  Serial.println("=== ESP8266 POS Server Started ===");
  Serial.println("Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("Test Order: http://" + WiFi.localIP().toString() + "/test");
  Serial.println("Waiting for Arduino orders...");
  Serial.println("===================================");
}

void addTestOrder() {
  String testItems = "Pizza - 200rs\nCoke - 50rs";
  int testAmount = 250;

  if (orderCount < MAX_ORDERS) {
    orders[orderCount].items = testItems;
    orders[orderCount].amount = testAmount;
    orders[orderCount].timestamp = millis();
    totalRevenue += testAmount;
    orderCount++;
  } else {
    totalRevenue -= orders[0].amount;
    for (int i = 0; i < MAX_ORDERS - 1; i++) {
      orders[i] = orders[i + 1];
    }
    orders[MAX_ORDERS - 1].items = testItems;
    orders[MAX_ORDERS - 1].amount = testAmount;
    orders[MAX_ORDERS - 1].timestamp = millis();
    totalRevenue += testAmount;
  }

  Serial.println("Test order added: " + testItems + " - Rs." + String(testAmount));
}

void processOrderFromArduino(String data) {
  Serial.println("Processing: " + data);

  if (data.startsWith("NEW_ORDER:")) {
    data = data.substring(10);
    int separatorIndex = data.indexOf("|");

    if (separatorIndex != -1) {
      String items = data.substring(0, separatorIndex);
      String amountStr = data.substring(separatorIndex + 1);
      int amount = amountStr.toInt();

      if (amount > 0) {
        if (orderCount < MAX_ORDERS) {
          orders[orderCount].items = items;
          orders[orderCount].amount = amount;
          orders[orderCount].timestamp = millis();
          totalRevenue += amount;
          orderCount++;
        } else {
          totalRevenue -= orders[0].amount;
          for (int i = 0; i < MAX_ORDERS - 1; i++) {
            orders[i] = orders[i + 1];
          }
          orders[MAX_ORDERS - 1].items = items;
          orders[MAX_ORDERS - 1].amount = amount;
          orders[MAX_ORDERS - 1].timestamp = millis();
          totalRevenue += amount;
        }

        Serial.println("SUCCESS: Order added");
        Serial.println("Items: " + items);
        Serial.println("Amount: Rs." + String(amount));
        Serial.println("Total Orders: " + String(orderCount));
        Serial.println("Total Revenue: Rs." + String(totalRevenue));
        Serial.println("---");
        arduinoSerial.println("ACK");
      } else {
        Serial.println("ERROR: Invalid amount - " + amountStr);
      }
    } else {
      Serial.println("ERROR: Missing separator in - " + data);
    }
  }
}

void loop() {
  server.handleClient();

  if (arduinoSerial.available()) {
    String data = arduinoSerial.readStringUntil('\n');
    data.trim();

    if (data.length() > 0) {
      Serial.println("RECEIVED: " + data);

      if (data.startsWith("NEW_ORDER:")) {
        processOrderFromArduino(data);
      } else if (data == "WAITER_CALL") {
        Serial.println("WAITER CALL received from Arduino!");
        arduinoSerial.println("WAITER_ACK");
      } else {
        Serial.println("UNKNOWN: " + data);
      }
    }
  }

  static unsigned long lastHeartbeat = 0;
  if (millis() - lastHeartbeat > 30000) {
    arduinoSerial.println("HEARTBEAT");
    Serial.println("Heartbeat sent to Arduino");
    lastHeartbeat = millis();
  }

  delay(50);
}