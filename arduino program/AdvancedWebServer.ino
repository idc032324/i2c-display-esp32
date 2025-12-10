#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h> // ESP32-kompatible Version verwenden

// ---------------------- LCD & RTC ----------------------
RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2); // default 16x2

bool blinkState = false;
unsigned long lastBlink = 0;
unsigned long blinkInterval = 1000; // Doppelpunkt-Blinkgeschwindigkeit

// ---------------------- Webserver ----------------------
WebServer server(80);

bool displayEnabled = true;
bool showClock = true;
bool autoScroll = false;
bool legacyMode = false;

int lcdCols = 16;
int lcdRows = 2;

String line1 = "", line2 = "", line3 = "", line4 = "";
unsigned long scrollTimer = 0;
unsigned long scrollSpeed = 350;
int scrollPos = 0;

String bgColor = "#CCCCCC";
String btnColor = "#4CAF50"; // Standard Buttonfarbe

// ---------------------- WLAN ----------------------
const char* ssid = "WLAN-7B7476";
const char* password = "12012602194519542104";

// ---------------------- HTML ----------------------
void handleRoot() {
  if (legacyMode) {
    // ------------------ Legacy Design ------------------
    String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>ESP32 LCD Steuerung</title></head><body style='background-color:" + bgColor + ";font-family:Arial;padding:20px;'>";
    html += "<h1>ESP32 LCD Steuerung (Legacy)</h1>";
    html += "<form action='/update' method='GET'>";
    html += "<label><input type='checkbox' name='disp' value='1' " + String(displayEnabled ? "checked" : "") + "> Display EIN</label><br>";
    html += "<label><input type='checkbox' name='clock' value='1' " + String(showClock ? "checked" : "") + "> Uhrmodus</label><br>";
    html += "<label><input type='checkbox' name='scroll' value='1' " + String(autoScroll ? "checked" : "") + "> Text automatisch scrollen</label><br>";
    html += "Scrollgeschwindigkeit (ms):<br><input type='number' name='speed' value='" + String(scrollSpeed) + "'><br>";
    html += "Textzeile 1:<br><input type='text' name='l1' value='" + line1 + "'><br>";
    html += "Textzeile 2:<br><input type='text' name='l2' value='" + line2 + "'><br>";
    if (lcdRows >= 4) {
      html += "Textzeile 3:<br><input type='text' name='l3' value='" + line3 + "'><br>";
      html += "Textzeile 4:<br><input type='text' name='l4' value='" + line4 + "'><br>";
    }
    html += "Hintergrundfarbe: <input type='color' name='bg' value='" + bgColor + "'><br>";
    html += "Übernehmen-Button Farbe: <input type='color' name='btn' value='" + btnColor + "'><br>";
    html += "<input type='submit' value='Übernehmen' style='background-color:" + btnColor + ";color:white;padding:8px 15px;border:none;border-radius:4px;cursor:pointer;'><br>";
    html += "<label><input type='checkbox' name='legacy' value='1' " + String(legacyMode ? "checked" : "") + "> Legacy Modus</label><br>";
    html += "</form></body></html>";
    server.send(200, "text/html", html);
    return;
  }

  // ------------------ Moderne Oberfläche ------------------
  DateTime now = rtc.now();
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>ESP32 LCD Steuerung</title><style>"
                "body{font-family:Arial,sans-serif;background-color:" + bgColor + ";margin:0;padding:0;}"
                ".tab{overflow:hidden;border-bottom:1px solid #ccc;background:#f1f1f1;}"
                ".tab button{background-color:#eee;border:none;outline:none;padding:12px 20px;cursor:pointer;transition:0.3s;}"
                ".tab button:hover{background-color:#ddd;}"
                ".tab button.active{background-color:#ccc;}"
                ".tabcontent{display:none;padding:20px;}"
                ".card{background:white;padding:15px;margin-bottom:15px;box-shadow:0 2px 5px rgba(0,0,0,0.2);border-radius:6px;}"
                "input[type=text], input[type=number], select, input[type=color]{width:100%;padding:6px;margin:5px 0 15px 0;border:1px solid #ccc;border-radius:4px;}"
                "input[type=submit]{padding:10px 20px;border:none;border-radius:4px;cursor:pointer;color:white;}"
                "input[type=submit]:hover{opacity:0.9;}"
                "</style></head><body>";

  html += "<h1 style='padding:10px;'>ESP32 LCD Steuerung</h1>";

  html += "<div class='tab'>"
          "<button class='tablinks' onclick=\"openTab(event,'Anzeige')\">Anzeige</button>"
          "<button class='tablinks' onclick=\"openTab(event,'Einstellungen')\">Einstellungen</button>"
          "</div>";

  // Anzeige-Tab
  html += "<div id='Anzeige' class='tabcontent'>";
  html += "<div class='card'><form action='/update' method='GET'>";
  html += "<label><input type='checkbox' name='disp' value='1' " + String(displayEnabled ? "checked" : "") + "> Display EIN</label><br>";
  html += "<label><input type='checkbox' name='clock' value='1' " + String(showClock ? "checked" : "") + "> Uhrmodus</label><br>";
  html += "<label><input type='checkbox' name='scroll' value='1' " + String(autoScroll ? "checked" : "") + "> Text automatisch scrollen</label><br>";
  html += "Scrollgeschwindigkeit (ms):<br><input type='number' name='speed' value='" + String(scrollSpeed) + "' min='50' max='2000'><br>";
  html += "Textzeile 1:<br><input type='text' name='l1' value='" + line1 + "'><br>";
  html += "Textzeile 2:<br><input type='text' name='l2' value='" + line2 + "'><br>";
  if (lcdRows >= 4) {
    html += "Textzeile 3:<br><input type='text' name='l3' value='" + line3 + "'><br>";
    html += "Textzeile 4:<br><input type='text' name='l4' value='" + line4 + "'><br>";
  }
  html += "<input type='submit' value='Übernehmen' style='background-color:" + btnColor + ";'>";
  html += "</form></div></div>";

  // Einstellungen-Tab
  html += "<div id='Einstellungen' class='tabcontent'>";
  html += "<div class='card'><form action='/update' method='GET'>";
  html += "Webseiten-Hintergrundfarbe: <input type='color' name='bg' value='" + bgColor + "'>";
  html += " Übernehmen-Button Farbe: <input type='color' name='btn' value='" + btnColor + "'><br><br>";
  html += "Displaygröße:<br><select name='lcdsize'>";
  html += "<option value='16x2' " + String(lcdCols == 16 ? "selected" : "") + ">16x2</option>";
  html += "<option value='20x4' " + String(lcdCols == 20 ? "selected" : "") + ">20x4</option>";
  html += "</select><br>";
  html += "Doppelpunkt Blinkgeschwindigkeit (ms):<br><input type='number' name='blink' value='" + String(blinkInterval) + "' min='200' max='2000'><br>";
  html += "<label><input type='checkbox' name='legacy' value='1' " + String(legacyMode ? "checked" : "") + "> Legacy Modus</label><br><br>";
  html += "<input type='submit' value='Übernehmen' style='background-color:" + btnColor + ";'>";
  html += "</form></div></div>";

  html += "<script>"
          "function openTab(evt, tabName){"
          "var i, tabcontent, tablinks;"
          "tabcontent=document.getElementsByClassName('tabcontent');"
          "for(i=0;i<tabcontent.length;i++){tabcontent[i].style.display='none';}"
          "tablinks=document.getElementsByClassName('tablinks');"
          "for(i=0;i<tablinks.length;i++){tablinks[i].className=tablinks[i].className.replace(' active','');}"
          "document.getElementById(tabName).style.display='block';"
          "evt.currentTarget.className+=' active';}"
          "document.getElementsByClassName('tablinks')[0].click();"
          "</script>";

  server.send(200, "text/html", html);
}

// ---------------------- Formular auswerten ----------------------
void handleUpdate() {
  displayEnabled = server.hasArg("disp");
  showClock = server.hasArg("clock");
  autoScroll = server.hasArg("scroll");
  legacyMode = server.hasArg("legacy");

  if (server.hasArg("l1")) line1 = server.arg("l1");
  if (server.hasArg("l2")) line2 = server.arg("l2");
  if (server.hasArg("l3")) line3 = server.arg("l3");
  if (server.hasArg("l4")) line4 = server.arg("l4");

  if (server.hasArg("speed")) scrollSpeed = server.arg("speed").toInt();
  if (server.hasArg("bg")) bgColor = server.arg("bg");
  if (server.hasArg("btn")) btnColor = server.arg("btn");
  if (server.hasArg("blink")) blinkInterval = server.arg("blink").toInt();

  if (server.hasArg("lcdsize")) {
    String s = server.arg("lcdsize");
    if (s == "16x2") { lcdCols = 16; lcdRows = 2; lcd.begin(lcdCols, lcdRows); lcd.clear(); }
    if (s == "20x4") { lcdCols = 20; lcdRows = 4; lcd.begin(lcdCols, lcdRows); lcd.clear(); }
  }

  if (displayEnabled) lcd.backlight(); else lcd.noBacklight();
  scrollPos = 0;

  server.sendHeader("Location", "/");
  server.send(303);
}

// ---------------------- Setup ----------------------
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.clear();

  if (!rtc.begin()) { lcd.print("RTC not found!"); while (1); }
  if (!rtc.isrunning()) { lcd.print("Clock init..."); rtc.adjust(DateTime(F(__DATE__), F(__TIME__))); delay(2000); }
  lcd.clear();

  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) { Serial.print("."); delay(300); }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  MDNS.begin("esp32");

  server.on("/", handleRoot);
  server.on("/update", handleUpdate);
  server.begin();
}

// ---------------------- Loop ----------------------
void loop() {
  server.handleClient();
  if (!displayEnabled) return;

  static String lastLine1="", lastLine2="", lastLine3="", lastLine4="";

  if (showClock) {
    DateTime now = rtc.now();
    int hour=now.hour(),minute=now.minute(),second=now.second();
    int day=now.day(),month=now.month(),year=now.year();

    if(millis()-lastBlink>=blinkInterval){ blinkState=!blinkState; lastBlink=millis(); }

    String topLine="Time ";
    if(hour<10) topLine+="0"; topLine+=String(hour);
    topLine+=blinkState?":":" ";
    if(minute<10) topLine+="0"; topLine+=String(minute);

    if(topLine!=lastLine1){ lcd.setCursor(0,0); lcd.print(topLine); lcd.print("                "); lastLine1=topLine; }

    if(lcdRows==2){
      String secondLine="Date ";
      if(day<10) secondLine+="0"; secondLine+=String(day)+".";
      if(month<10) secondLine+="0"; secondLine+=String(month)+"."+String(year);
      if(secondLine!=lastLine2){ lcd.setCursor(0,1); lcd.print(secondLine); lcd.print("                "); lastLine2=secondLine; }
    }else{
      String line2="Time "; if(hour<10) line2+="0"; line2+=String(hour)+":"; if(minute<10) line2+="0"; line2+=String(minute);
      if(line2!=lastLine2){ lcd.setCursor(0,1); lcd.print(line2); lcd.print("                "); lastLine2=line2; }

      String line3="Date "; if(day<10) line3+="0"; line3+=String(day)+".";
      if(month<10) line3+="0"; line3+=String(month)+"."+String(year);
      if(line3!=lastLine3){ lcd.setCursor(0,2); lcd.print(line3); lcd.print("                "); lastLine3=line3; }

      lcd.setCursor(0,3); lcd.print("                ");
    }

  }else{ // Textmodus
    if(!autoScroll){
      if(line1!=lastLine1){ lcd.setCursor(0,0); lcd.print(line1.substring(0,min((int)line1.length(),lcdCols))); lcd.print("                "); lastLine1=line1; }
      if(line2!=lastLine2){ lcd.setCursor(0,1); lcd.print(line2.substring(0,min((int)line2.length(),lcdCols))); lcd.print("                "); lastLine2=line2; }
      if(lcdRows>=4){
        if(line3!=lastLine3){ lcd.setCursor(0,2); lcd.print(line3.substring(0,min((int)line3.length(),lcdCols))); lcd.print("                "); lastLine3=line3; }
        if(line4!=lastLine4){ lcd.setCursor(0,3); lcd.print(line4.substring(0,min((int)line4.length(),lcdCols))); lcd.print("                "); lastLine4=line4; }
      }
    }else{
      unsigned long nowMillis=millis();
      if(nowMillis-scrollTimer>=scrollSpeed){
        scrollTimer=nowMillis; scrollPos++;
        String s1=line1+"                "; String sub1=""; for(int i=0;i<lcdCols;i++) sub1+=s1[(scrollPos+i)%s1.length()]; lcd.setCursor(0,0); lcd.print(sub1);
        String s2=line2+"                "; String sub2=""; for(int i=0;i<lcdCols;i++) sub2+=s2[(scrollPos+i)%s2.length()]; lcd.setCursor(0,1); lcd.print(sub2);
        if(lcdRows>=4){
          String s3=line3+"                "; String sub3=""; for(int i=0;i<lcdCols;i++) sub3+=s3[(scrollPos+i)%s3.length()]; lcd.setCursor(0,2); lcd.print(sub3);
          String s4=line4+"                "; String sub4=""; for(int i=0;i<lcdCols;i++) sub4+=s4[(scrollPos+i)%s4.length()]; lcd.setCursor(0,3); lcd.print(sub4);
        }
      }
    }
  }
  delay(10);
}
