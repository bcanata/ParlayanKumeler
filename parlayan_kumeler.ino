#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>

#include "led_controller.h"
#include "formula_parser.h"
#include "quiz_engine.h"
#include "web_assets.h"

static const char* AP_SSID = "ParlayanKumeler";
static const byte DNS_PORT = 53;

WebServer server(80);
DNSServer dnsServer;
LedController leds;
QuizEngine quiz;

void sendJson(int code, JsonDocument& doc) {
  String body;
  serializeJson(doc, body);
  server.send(code, "application/json", body);
}

void handleRoot() {
  server.sendHeader("Cache-Control","no-cache");
  server.send_P(200, "text/html", HTML_PAGE);
}

void handleFormula() {
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"error\":\"no body\"}"); return; }
  JsonDocument req;
  if (deserializeJson(req, server.arg("plain"))) {
    server.send(400,"application/json","{\"error\":\"JSON hatasi\"}"); return;
  }
  JsonArray toks = req["tokens"].as<JsonArray>();
  String err;
  int mask = evaluateFormula(toks, err);
  JsonDocument resp;
  if (mask < 0) {
    resp["error"] = err;
    sendJson(400, resp);
  } else {
    leds.setRegions((uint8_t)mask);
    resp["mask"] = mask;
    sendJson(200, resp);
  }
}

void handleClear() {
  leds.setRegions(0);
  server.send(200,"application/json","{\"ok\":true}");
}

void handleQuizNew() {
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"error\":\"no body\"}"); return; }
  JsonDocument req;
  deserializeJson(req, server.arg("plain"));
  uint8_t diff = req["difficulty"] | 0;

  QuizState qs;
  if (!quiz.newQuestion(diff, qs)) {
    server.send(500,"application/json","{\"error\":\"Soru olusturulamadi\"}"); return;
  }

  leds.setRegions(qs.correctMask);

  JsonDocument resp;
  resp["id"] = qs.id;
  resp["mask"] = qs.correctMask;
  JsonArray choices = resp["choices"].to<JsonArray>();
  for (int i = 0; i < 4; i++) {
    JsonObject ch = choices.add<JsonObject>();
    ch["display"] = entryToString(*qs.choiceEntries[i]);
    JsonArray tArr = ch["tokens"].to<JsonArray>();
    entryToJsonArray(*qs.choiceEntries[i], tArr);
  }
  sendJson(200, resp);
}

void handleQuizAnswer() {
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"error\":\"no body\"}"); return; }
  JsonDocument req;
  deserializeJson(req, server.arg("plain"));
  uint16_t id = req["id"];
  uint8_t choice = req["choice"];

  bool correct = quiz.checkAnswer(id, choice);
  if (correct) leds.startAnim(ANIM_REWARD);
  else         leds.startAnim(ANIM_WRONG);

  JsonDocument resp;
  resp["correct"] = correct;
  resp["correctIndex"] = quiz.lastCorrectChoice();
  resp["score"] = quiz.score;
  resp["total"] = quiz.total;
  sendJson(200, resp);
}

void redirectToRoot() {
  server.sendHeader("Location","http://192.168.4.1",true);
  server.send(302,"text/plain","");
}

void setup() {
  Serial.begin(115200);
  randomSeed(analogRead(0));

  leds.begin(); // boot animation

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  IPAddress ip = WiFi.softAPIP();
  Serial.print("AP IP: "); Serial.println(ip);

  dnsServer.start(DNS_PORT, "*", ip);

  if (MDNS.begin("parlayan")) {
    MDNS.addService("http","tcp",80);
    Serial.println("mDNS: parlayan.local");
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/formula", HTTP_POST, handleFormula);
  server.on("/api/clear", HTTP_POST, handleClear);
  server.on("/api/quiz/new", HTTP_POST, handleQuizNew);
  server.on("/api/quiz/answer", HTTP_POST, handleQuizAnswer);
  // Captive portal catch-all
  server.on("/generate_204", redirectToRoot);
  server.on("/hotspot-detect.html", redirectToRoot);
  server.on("/connecttest.txt", redirectToRoot);
  server.on("/ncsi.txt", redirectToRoot);
  server.onNotFound(redirectToRoot);

  server.begin();
  Serial.println("HTTP sunucu hazir.");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  leds.update();
}
