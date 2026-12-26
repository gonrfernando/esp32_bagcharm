#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include <TFT_eSPI.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TJpg_Decoder.h>

String accessToken;
WiFiClientSecure client;
HTTPClient songHttp;

TFT_eSPI tft = TFT_eSPI();
int centerX = tft.width() / 2;

//Test tft
// void setup() {
//   tft.init();
//   tft.setRotation(2);
//   tft.fillScreen(TFT_BLACK);
//   tft.setTextColor(TFT_WHITE, TFT_BLACK);
//   tft.drawString("Hello!", 10, 10);
// }

bool drawBlock(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *pixels) {
  tft.pushImage(x, y, w, h, pixels);
  return true;
}

void downloadArt(const String &url) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.begin(client, url);
  int status = http.GET();
  int length = http.getSize();

  if (status == 200 && length > 0) {
    uint8_t *buffer = (uint8_t *)malloc(length);

    if (buffer) {
      size_t received = http.getStream().readBytes(buffer, length);
      Serial.printf("Art: got %u of %d bytes\n", (unsigned)received, length);
      if (received == (size_t)length) {
        TJpgDec.drawJpg(27, 15, buffer, length);
      }
      free(buffer);
    }
  } else {
    Serial.printf("Art failed: status %d, length %d\n", status, length);
  }

  http.end();
}

void requestSong() {
  songHttp.begin(client, "https://api.spotify.com/v1/me/player/currently-playing");
  songHttp.addHeader("Authorization", "Bearer " + accessToken);

  int status = songHttp.GET();

  Serial.print("Song status: ");
  Serial.println(status);

    if (status == 200) {
    JsonDocument filter;
    filter["item"]["name"] = true;
    filter["item"]["artists"][0]["name"] = true;
    filter["item"]["album"]["images"][0]["url"] = true;

    JsonDocument doc;
    DeserializationError error = deserializeJson(
        doc, songHttp.getString(), DeserializationOption::Filter(filter));

    if (error) {
      Serial.println("Could not read the JSON");
    } else {
      String title = doc["item"]["name"] | "Unknown title";
      String artist = doc["item"]["artists"][0]["name"] | "Unknown artist";
      String artUrl = doc["item"]["album"]["images"][1]["url"] | "";

      Serial.println(title + " - " + artist);
      Serial.println(artUrl);

      
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString(title, centerX, 97);
      tft.drawString(artist, centerX, 107);
      if (artUrl.length() > 0) {
        downloadArt(artUrl);
      }
    }
  }

  songHttp.end();
}

void requestToken() {
  HTTPClient http;
  http.begin(client, "https://accounts.spotify.com/api/token");
  http.setAuthorization(SPOTIFY_CLIENT_ID, SPOTIFY_CLIENT_SECRET);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  
  String body = "grant_type=refresh_token&refresh_token=" + String(SPOTIFY_REFRESH_TOKEN);
  int status = http.POST(body);
  
  Serial.print("Token status: ");
  Serial.println(status);

  if (status == 200) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, http.getString());
    
    if (error) {
      Serial.println("Could not read the JSON");
    } else {
      accessToken = doc["access_token"].as<String>();
      Serial.print("Token length: ");
      Serial.println(accessToken.length());
    }
  }
  
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  tft.init();
  tft.setRotation(2);
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TC_DATUM);

  
  TJpgDec.setJpgScale(4);
  TJpgDec.setSwapBytes(true);
  TJpgDec.setCallback(drawBlock);

  client.setInsecure();
  Serial.println("Network to join:");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  requestToken();
  requestSong();
}

void loop() {


}