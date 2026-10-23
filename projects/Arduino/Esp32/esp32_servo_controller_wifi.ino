#include <WiFi.h>
#include <ESP32Servo.h>

const char* ssid     = "DIT_WIFI_SSID";
const char* password = "DIT_WIFI_PASSWORD";

WiFiServer server(80);
Servo myServo;
const int servoPin = 13; 

void setup() {
  Serial.begin(115200);
  myServo.attach(servoPin, 500, 2400); 
  myServo.write(90); 

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
  Serial.print("IP adresse: ");
  Serial.println(WiFi.localIP());
  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    String currentLine = "";
    String request = "";
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        request += c;
        if (c == '\n') {
          if (currentLine.length() == 0) {
            
            // Håndter input fra slideren
            if (request.indexOf("GET /?value=") >= 0) {
              int pos = request.indexOf("value=");
              String valueString = request.substring(pos + 6);
              int spacePos = valueString.indexOf(" ");
              valueString = valueString.substring(0, spacePos);
              int angle = valueString.toInt();
              if (angle >= 0 && angle <= 180) {
                myServo.write(angle);
              }
            }

            // HTTP Headers
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();
            
            // Flot HTML / CSS / JS til Video
            client.println("<!DOCTYPE html><html>");
            client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
            client.println("<style>");
            client.println("body { background: linear-gradient(135deg, #0f172a, #1e1b4b); color: #fff; font-family: 'Segoe UI', Arial, sans-serif; text-align: center; margin: 0; padding: 30px 10px; display: flex; flex-direction: column; align-items: center; justify-content: center; min-height: 90vh; }");
            client.println("h1 { font-size: 2rem; margin-bottom: 5px; text-shadow: 0 0 10px rgba(99, 102, 241, 0.6); color: #a5b4fc; }");
            client.println(".subtitle { color: #64748b; font-size: 0.9rem; margin-bottom: 30px; }");
            client.println(".gauge-container { position: relative; width: 280px; height: 140px; overflow: hidden; margin-bottom: 20px; }");
            client.println(".gauge-bg { width: 280px; height: 280px; border-radius: 50%; border: 18px solid #334155; box-sizing: border-box; position: absolute; top: 0; left: 0; }");
            client.println(".gauge-fill { width: 280px; height: 280px; border-radius: 50%; border: 18px solid transparent; border-top-color: #6366f1; border-right-color: #6366f1; box-sizing: border-box; position: absolute; top: 0; left: 0; transform: rotate(-45deg); transition: transform 0.1s ease-out; transform-origin: center; filter: drop-shadow(0 0 8px #6366f1); }");
            client.println(".gauge-value { position: absolute; bottom: 0; left: 0; width: 100%; font-size: 3.5rem; font-weight: bold; color: #fff; text-shadow: 0 0 15px rgba(255,255,255,0.3); }");
            client.println(".slider-container { width: 90%; max-width: 320px; margin-top: 20px; }");
            client.println(".slider { -webkit-appearance: none; width: 100%; height: 12px; border-radius: 6px; background: #334155; outline: none; box-shadow: inset 0 0 5px rgba(0,0,0,0.5); }");
            client.println(".slider::-webkit-slider-thumb { -webkit-appearance: none; width: 28px; height: 28px; border-radius: 50%; background: #f43f5e; cursor: pointer; box-shadow: 0 0 12px #f43f5e; transition: transform 0.1s; }");
            client.println(".slider::-webkit-slider-thumb:active { transform: scale(1.2); }");
            client.println("</style></head><body>");
            
            client.println("<h1>ESP32 Servo Control</h1>");
            client.println("<p class=\"subtitle\">LIVE UI &bull; SG90 MOTORKONTROL</p>");
            
            // Halvcirkel Måler
            client.println("<div class=\"gauge-container\">");
            client.println("<div class=\"gauge-bg\"></div>");
            client.println("<div class=\"gauge-fill\" id=\"gaugeFill\"></div>");
            client.println("<div class=\"gauge-value\"><span id=\"angleDisplay\">90</span>&deg;</div>");
            client.println("</div>");
            
            // Berøringsvenlig Slider
            client.println("<div class=\"slider-container\">");
            client.println("<input type=\"range\" min=\"0\" max=\"180\" value=\"90\" class=\"slider\" id=\"servoSlider\" oninput=\"updateServo(this.value)\">");
            client.println("</div>");
            
            // JavaScript til realtids-opdatering og grafik-beregning
            client.println("<script>function updateServo(val) {");
            client.println("document.getElementById('angleDisplay').innerText = val;");
            // Beregn halvcirkel-rotation (0 grader = -45deg, 180 grader = 135deg)
            client.println("var rotation = -45 + (val * 1.0);");
            client.println("document.getElementById('gaugeFill').style.transform = 'rotate(' + rotation + 'deg)';");
            // Send data til ESP32 via hurtig AJAX
            client.println("var xhr = new XMLHttpRequest();");
            client.println("xhr.open('GET', '/?value=' + val, true);");
            client.println("xhr.send();");
            client.println("}</script>");
            
            // Kør funktionen en enkelt gang for at tegne 90 grader rigtigt ved start
            client.println("<script>updateServo(90);</script>");
            client.println("</body></html>");
            client.println();
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }
    client.stop();
  }
}
