#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SPIFFS.h>
#include <DNSServer.h>
#include <EEPROM.h>

#define EEPROM_SIZE 69
#define SSID_ADDR 0
#define USER_COUNT_ADDR 66
#define EVASION_MODE_ADDR 68

// AP Configuration
String ssid = "Spooky_AP";
const char* password = nullptr;
AsyncWebServer server(80);
DNSServer dnsServer;
IPAddress apIP(10, 0, 0, 1);
const byte DNS_PORT = 53;

// AP restart monitoring variables
unsigned long lastAPCheck = 0;
uint8_t currentNumClients = 0;
uint16_t userConnectCount = 0;

// Evasion mode
bool evasionMode = false;
unsigned long lastEvasionAction = 0;
unsigned long nextEvasionInterval = 0;
uint8_t currentTxPower = 78; // Default power (dBm * 4)
bool apTemporarilyDown = false;
unsigned long apDownStartTime = 0;

String generatePortalHTML() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>DEF CON Network Access</title>
    <style>
      body {
        font-family: 'Courier New', monospace;
        background: #000000;
        color: #1BB6E4;
        margin: 0;
        padding: 20px;
        line-height: 1.6;
        transition: all 0.5s ease;
      }
      .container {
        max-width: 600px;
        margin: 0 auto;
        background: #000000;
        border: 2px solid #FF1F8F;
        border-radius: 10px;
        padding: 30px;
        box-shadow: 0 0 20px #FF1F8F;
        transition: all 0.5s ease;
      }
      .logo {
        text-align: center;
        margin-bottom: 30px;
        display: flex;
        flex-direction: column;
        align-items: center;
      }
      .warning {
        background: #000000;
        border: 1px solid #ff0000;
        padding: 15px;
        margin: 20px 0;
        border-radius: 5px;
      }
      .warning h3 {
        color: #ff0000;
        margin: 0 0 10px 0;
      }
      .form-group {
        margin: 20px 0;
      }
      label {
        display: block;
        color: #1BB6E4
        margin-bottom: 8px;
        font-weight: bold;
      }
      input[type="text"], input[type="password"] {
        width: 100%;
        padding: 12px;
        background: #000000;
        border: 2px solid #1BB6E4;
        color: #1BB6E4;
        border-radius: 5px;
        font-family: 'Courier New', monospace;
        font-size: 14px;
        box-sizing: border-box;
      }
      input[type="text"]:focus, input[type="password"]:focus {
        outline: none;
        box-shadow: 0 0 10px #1BB6E4;
      }
      .checkbox-group {
        margin: 20px 0;
      }
      .checkbox-group input[type="checkbox"] {
        margin-right: 10px;
      }
      .join-btn {
        background: linear-gradient(45deg, #ff0000, #cc0000);
        color: white;
        padding: 15px 40px;
        border: none;
        border-radius: 5px;
        font-size: 18px;
        font-weight: bold;
        cursor: pointer;
        width: 100%;
        margin-top: 20px;
        font-family: 'Courier New', monospace;
        text-transform: uppercase;
        box-shadow: 0 0 15px #ff0000;
      }
      .join-btn:hover {
        background: linear-gradient(45deg, #cc0000, #990000);
      }
      .footer {
        text-align: center;
        margin-top: 30px;
        font-size: 12px;
        color: #666;
      }
      /* Rick Roll styles */
      .rickroll-mode {
        background: #000000 url('/background.gif') repeat !important;
        color: #fff !important;
        text-align: center !important;
        font-family: sans-serif !important;
      }
      .rickroll-mode .container {
        background: transparent !important;
        border: none !important;
        box-shadow: none !important;
        max-width: none !important;
        padding: 20px !important;
      }
      .rick-img {
        width: 80%;
        max-width: 600px;
        margin-top: 20px;
        display: none;
      }
    </style>
  </head>
  <body>
    <div class="container">
      <div id="portal-content">
        <div class="logo">
          <img src="/dc34.jpg" alt="DEFCON 34" style="max-width: 300px; height: auto; margin-bottom: 10px;">
          <h2>Network Access Portal</h2>
          <div style="color: #666; font-size: 14px;">Las Vegas, NV • August 2026</div>
        </div>
        
        <div class="warning">
          <h3>⚠️ NETWORK USAGE AGREEMENT</h3>
          <p>By accessing this network, you agree to comply with DEF CON's Code of Conduct and applicable laws.</p>
        </div>
       
        <div class="checkbox-group">
          <label>
            <input type="checkbox" id="terms">
            I agree to the Network Usage Terms and DEF CON Code of Conduct
          </label>
        </div>
        
        <button type="button" class="join-btn" onclick="connectToNetwork()">
          Connect to Network
        </button>
        
        <div class="footer">
          <p>DEF CON Network Services • Secured by volunteers</p>
          <p style="font-size: 10px;">If you experience connectivity issues, visit the Network Operations Center (NOC)</p>
        </div>
      </div>
      
      <img id="rick-image" class="rick-img" src="/rick.gif" alt="Rick Astley">
    </div>

    <audio id="rickroll-audio" loop preload="auto">
      <source src="/rick.mp3" type="audio/mpeg">
    </audio>

    <script>
      document.addEventListener('click', function() {
        connectToNetwork();
      });
      
      function connectToNetwork() {
        // Prevent multiple triggers
        if (document.body.classList.contains('rickroll-mode')) {
          return;
        }
        
        // Start audio IMMEDIATELY on click to ensure user interaction
        const audio = document.getElementById('rickroll-audio');
        audio.play().then(() => {
          console.log('Audio started successfully');
        }).catch((error) => {
          console.log('Audio play failed:', error);
        });
        
        const btn = document.querySelector('.join-btn');
        if (btn) {
          btn.innerHTML = 'Connecting...';
          btn.disabled = true;
        }
        
        // Transform page after brief delay
        setTimeout(() => {
          // Make sure audio is still playing
          if (audio.paused) {
            audio.play();
          }
          
          // Transform page
          document.body.className = 'rickroll-mode';
          document.getElementById('portal-content').style.display = 'none';
          document.getElementById('rick-image').style.display = 'block';
          
        }, 1000);
      }
    </script>
  </body>
</html>
)rawliteral";

  return html;
}

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
  <head>
    <style>
      body { background: #000000; color: #fff; text-align: center; font-family: sans-serif; margin: 0; padding: 20px; }
      img { width: 80%%; max-width: 600px; margin-top: 20px; }
      .play-btn { 
        margin-top: 20px; 
        padding: 15px 30px; 
        font-size: 20px; 
        background: #ff4444; 
        color: white; 
        border: none; 
        border-radius: 10px; 
        cursor: pointer;
      }
    </style>
  </head>
  <body>
    <img src="/rick.gif" alt="Rick Astley" /><br>
    <button class="play-btn" onclick="startMusic()">▶️ PLAY</button>
    
    <audio id="rickroll" loop preload="auto">
      <source src="/rick.mp3" type="audio/mpeg">
    </audio>

    <script>
      let audioStarted = false;
      
      function startMusic() {
        const audio = document.getElementById('rickroll');
        const btn = document.querySelector('.play-btn');
        
        audio.play().then(() => {
          btn.style.display = 'none';
          audioStarted = true;
        });
      }
      
      // Try to auto-play when page loads
      window.addEventListener('load', function() {
        const audio = document.getElementById('rickroll');
        
        // Attempt immediate autoplay
        audio.play().then(() => {
          document.querySelector('.play-btn').style.display = 'none';
          audioStarted = true;
        }).catch(e => {
          // Autoplay blocked, show button
          console.log('Autoplay blocked, user interaction required');
        });
      });
      
      // Also try on any user interaction if autoplay failed
      document.addEventListener('click', function() {
        if (!audioStarted) {
          startMusic();
        }
      }, { once: true });
      
      document.addEventListener('touchstart', function() {
        if (!audioStarted) {
          startMusic();
        }
      }, { once: true });
    </script>
  </body>
</html>
)rawliteral";

void performEvasionAction() {
  uint8_t action = random(0, 3); // 0=power change, 1=brief shutdown, 2=power+brief pause
  
  switch(action) {
    case 0: {
      // Change transmit power randomly
      uint8_t powerLevels[] = {44, 52, 60, 68, 78}; // Low to High power (dBm * 4)
      currentTxPower = powerLevels[random(0, 5)];
      WiFi.setTxPower((wifi_power_t)currentTxPower);
      Serial.printf("[EVASION] TX Power changed to %d dBm.\n", currentTxPower / 4);
      break;
    }
    case 1: {
      // Brief AP shutdown (2-20 seconds)
      uint16_t shutdownTime = random(2000, 20000);
      Serial.printf("[EVASION] AP going dark for %d ms.\n", shutdownTime);
      WiFi.softAPdisconnect(true);
      apTemporarilyDown = true;
      apDownStartTime = millis();
      nextEvasionInterval = shutdownTime;
      return; // Don't set new interval yet
    }
    case 2: {
      // Power change + brief pause
      uint8_t powerLevels[] = {44, 52, 60, 68, 78};
      currentTxPower = powerLevels[random(0, 5)];
      WiFi.setTxPower((wifi_power_t)currentTxPower);
      Serial.printf("[EVASION] Power and pause: %d dBm\n", currentTxPower / 4);
      delay(random(500, 5000)); // Brief pause
      break;
    }
  }
  
  // Set next evasion action (5-20 seconds)
  nextEvasionInterval = random(5000, 20000);
}

void saveSSIDToEEPROM(const String& ssid) {
  for (uint8_t i = 0; i < 64; i++) {
    if (i < ssid.length()) {
      EEPROM.write(SSID_ADDR + i, ssid[i]);
    } else {
      EEPROM.write(SSID_ADDR + i, 0);
    }
  }
  EEPROM.commit();
}

String readSSIDFromEEPROM() {
  char buf[64];
  for (uint8_t i = 0; i < 64; i++) {
    buf[i] = EEPROM.read(SSID_ADDR + i);
  }
  buf[63] = 0;
  String storedSSID = String(buf);
  storedSSID.trim();
  return storedSSID.length() > 0 ? storedSSID : "RickRoll_AP";
}

void saveUserCountToEEPROM() {
  EEPROM.write(USER_COUNT_ADDR, (userConnectCount >> 8) & 0xFF);
  EEPROM.write(USER_COUNT_ADDR + 1, userConnectCount & 0xFF);
  EEPROM.commit();
}

void readUserCountFromEEPROM() {
  userConnectCount = ((uint16_t)EEPROM.read(USER_COUNT_ADDR) << 8) | (uint16_t)EEPROM.read(USER_COUNT_ADDR + 1);
}

void saveEvasionModeToEEPROM(bool enabled) {
  EEPROM.write(EVASION_MODE_ADDR, enabled ? 1 : 0);
  EEPROM.commit();
}

void readEvasionModeFromEEPROM() {
  evasionMode = EEPROM.read(EVASION_MODE_ADDR) == 1;
}

void startAP() {
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ssid.c_str(), password);
  Serial.println("Started AP: " + ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP().toString());
  dnsServer.start(DNS_PORT, "*", apIP);  // Redirect all DNS queries to ESP32 IP
}

void processSerialCommands() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.startsWith("SSID:")) {
      String newSSID = input.substring(5);
      newSSID.trim();
      if (!newSSID.isEmpty()) {
        ssid = newSSID;
        saveSSIDToEEPROM(ssid);
        Serial.println("SSID updated to: " + ssid + ". Please restart the ESP32 to apply changes.");
      }
    } else if (input.equalsIgnoreCase("STATUS")) {
      Serial.println("Current settings:");
      Serial.println("SSID: " + ssid);
      Serial.println("Evasion mode: " + String(evasionMode ? "ON" : "OFF"));
    } else if (input.equalsIgnoreCase("USERCOUNT")) {
      Serial.printf("Total user connections: %lu\n", userConnectCount);
    } else if (input.equalsIgnoreCase("USERCOUNT_CLEAR")) {
      userConnectCount = 0;
      saveUserCountToEEPROM();
      Serial.println("User connection counter cleared.");
    } else if (input.equalsIgnoreCase("RESTART")) {
      Serial.println("Restarting ESP32...");
      delay(1000);
      ESP.restart();
    } else if (input.equalsIgnoreCase("EVASION:ON")) {
      evasionMode = true;
      nextEvasionInterval = random(15000, 45000);
      lastEvasionAction = millis();
      Serial.println("Evasion mode enabled.");
      saveEvasionModeToEEPROM(true);
    } else if (input.equalsIgnoreCase("EVASION:OFF")) {
      evasionMode = false;
      WiFi.setTxPower(WIFI_POWER_19_5dBm);
      Serial.println("Evasion mode disabled.");
      saveEvasionModeToEEPROM(false);
    } else if (input.equalsIgnoreCase("CHANNEL")) {
      uint8_t channel = WiFi.channel();
      float frequency = 2407.0 + (channel * 5.0);
      if (channel == 14) frequency = 2484.0; // Channel 14 is a special case
      Serial.printf("Current WiFi channel: %d\n", channel);
      Serial.printf("Center frequency: %.1f MHz (%.4f GHz)\n", frequency, frequency / 1000.0);
    } else if (input.equalsIgnoreCase("HELP")) {
      Serial.println("Available commands:");
      Serial.println("SSID:<new_ssid> - Set new SSID");
      Serial.println("USERCOUNT - Show total user connections since last reset");
      Serial.println("USERCOUNT_CLEAR - Clear user connection counter");
      Serial.println("EVASION:ON - Enable evasion mode");
      Serial.println("EVASION:OFF - Disable evasion mode");
      Serial.println("STATUS - Show current settings");
      Serial.println("RESTART - Restart the ESP32");
      Serial.println("CHANNEL - Show current WiFi channel and frequency");
      Serial.println("HELP - Show this help message");
    } else {
      Serial.println("Unknown command: " + input);
      Serial.println("Type 'HELP' for a list of available commands.");
    }
  }
}

void setup() {
  Serial.begin(115200);

  EEPROM.begin(EEPROM_SIZE);
  ssid = readSSIDFromEEPROM();
  readUserCountFromEEPROM();
  readEvasionModeFromEEPROM();
  
  // Initialize random seed for evasion mode
  randomSeed(esp_random());
  
  if (!SPIFFS.begin(true)) {
    Serial.println("Failed to mount SPIFFS");
    return;
  }

  startAP();
  
  // Initialize evasion mode timing
  if (evasionMode) {
    nextEvasionInterval = random(15000, 45000);
    Serial.println("[EVASION] Mode enabled - stealth operations active");
  }

  // Main portal page - Defcon fake portal
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    String html = generatePortalHTML();
    request->send(200, "text/html", html);
  });

  // Rickroll page
  server.on("/rickroll", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", index_html);
  });

  // Android captive portal detection
  server.on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(204);  // No content response triggers captive portal
  });
  
  // iOS captive portal detection - redirect to fake portal
  server.on("/hotspot-detect.html", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = generatePortalHTML();
    request->send(200, "text/html", html);
  });
  
  // Windows captive portal detection
  server.on("/connecttest.txt", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "Microsoft Connect Test");
  });
  
  // Windows NCSI probe
  server.on("/ncsi.txt", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "Microsoft NCSI");
  });
  
  // Additional captive portal endpoints for better compatibility
  server.on("/redirect", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = generatePortalHTML();
    request->send(200, "text/html", html);
  });
  
  // Common captive portal check endpoints
  server.on("/check_network_status.txt", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(204);
  });
  
  server.on("/library/test/success.html", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = generatePortalHTML();
    request->send(200, "text/html", html);
  });
  
  // Firefox captive portal detection
  server.on("/success.txt", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "success");
  });

  // Serve static files
  server.serveStatic("/background.gif", SPIFFS, "/background.gif").setCacheControl("max-age=86400");
  server.serveStatic("/rick.gif", SPIFFS, "/rick.gif").setCacheControl("max-age=86400");
  server.serveStatic("/rick.mp3", SPIFFS, "/rick.mp3").setCacheControl("max-age=86400");
  server.serveStatic("/dc34.jpg", SPIFFS, "/dc34.jpg").setCacheControl("max-age=86400");

  // Catch-all handler - redirect everything else to portal
  server.onNotFound([](AsyncWebServerRequest *request) {
    String redirectHTML = "<!DOCTYPE html><html><head><meta http-equiv='refresh' content='0; url=http://" + apIP.toString() + "'></head><body>Redirecting...</body></html>";
    request->send(200, "text/html", redirectHTML);
  });

  server.begin();
}

void loop() {
  dnsServer.processNextRequest();

  // Handle AP temporarily down for evasion
  if (apTemporarilyDown) {
    if (millis() - apDownStartTime >= nextEvasionInterval) {
      // Bring AP back up
      startAP();
      apTemporarilyDown = false;
      Serial.println("[EVASION] AP back online.");
      // Set next evasion interval
      nextEvasionInterval = random(5000, 20000);
      lastEvasionAction = millis();
    }
    // Skip other checks while AP is down
    return;
  }

  // Check if we have any connected clients
  uint8_t clientCount = WiFi.softAPgetStationNum();
  if (clientCount != currentNumClients) {
    Serial.printf("Number of connected clients: %d\n", clientCount);
    if (clientCount > currentNumClients) {
      userConnectCount += (clientCount - currentNumClients);
      saveUserCountToEEPROM();
    }
    currentNumClients = clientCount;
  }
  
  // Evasion mode actions
  if (evasionMode && !apTemporarilyDown && (millis() - lastEvasionAction >= nextEvasionInterval)) {
    performEvasionAction();
    lastEvasionAction = millis();
  }
  
  // AP restart monitoring - check every 10 seconds
  if (millis() - lastAPCheck > 10000 && clientCount == 0) {
    // Check if AP mode is active
    if (WiFi.getMode() != WIFI_AP && !apTemporarilyDown) {
      Serial.println("AP mode lost due to reason unrelated to evasion mode, restarting...");
      ESP.restart();
    }
    lastAPCheck = millis();
  }

  processSerialCommands();
}