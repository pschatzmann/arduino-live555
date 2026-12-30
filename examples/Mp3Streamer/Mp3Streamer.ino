/**********
This library is free software; you can redistribute it and/or modify it under
the terms of the GNU Lesser General Public License as published by the
Free Software Foundation; either version 3 of the License, or (at your
option) any later version. (See <http://www.gnu.org/copyleft/lesser.html>.)

This library is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for
more details.

You should have received a copy of the GNU Lesser General Public License
along with this library; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA
**********/
// Copyright (c) 2021 Phil Schatzmann
// A simple demo sketch that streams a MP3 file from the SD card via multicast RTP/RTCP.
// The stream can be played from a SDP file, e.g. with ffplay:
//   ffplay -protocol_whitelist file,udp,rtp stream.sdp
// where stream.sdp contains:
//   v=0
//   c=IN IP4 239.255.42.42/1
//   m=audio 8554 RTP/AVP 14
//   a=rtpmap:14 MPA/90000
// If you prefer to play a file with a URL, use the MediaServer example.

#include "FileAccess.hh"
#include "RTSPSimpleStreamer.hh"

#define PIN_SD_CARD_CS 13  
#define PIN_SD_CARD_MISO 2
#define PIN_SD_CARD_MOSI 15
#define PIN_SD_CARD_CLK  14

FileDriverSD fd(PIN_SD_CARD_CS, "/sd"); // file names are resolved relative to the root of the SD card
// Create the streamer in setup(): it can not be constructed during the static initialization
SimpleMP3Streamer *streamer = nullptr;

void setup() {
  Serial.begin(115200);

  // setup the SD card
  SPI.begin(PIN_SD_CARD_CLK, PIN_SD_CARD_MISO, PIN_SD_CARD_MOSI, PIN_SD_CARD_CS);
  if (!SD.begin(PIN_SD_CARD_CS)) {
    Serial.println("SD.begin failed");
  }

  // connect to WiFi and disable the power saving, which is required for a stable real time stream
  WiFi.mode(WIFI_STA);
  WiFi.begin("SSID", "password");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  WiFi.setSleep(false);
  Serial.println(WiFi.localIP());

  streamer = new SimpleMP3Streamer(fd);
  auto cfg = streamer->defaultConfig();
  cfg.destinationAddress = "239.255.42.42"; // multicast address
  cfg.filePath = "/test/test.mp3"; // relative to the root of the SD card
  cfg.isAutoRestart = true;

  if (streamer->begin(cfg)) {
    streamer->play();
  }
}

void loop() {
  streamer->singleStep();
}
