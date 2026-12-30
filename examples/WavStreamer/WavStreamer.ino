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
// A simple demo sketch that streams a WAV file from the SD card via multicast RTP/RTCP.
// The stream can be played from a SDP file, e.g. with ffplay:
//   ffplay -protocol_whitelist file,udp,rtp stream.sdp
// where stream.sdp contains (for a 16 bit, 44.1 kHz stereo file use "L16/44100/2" and payload type 10):
//   v=0
//   c=IN IP4 239.255.42.43/1
//   m=audio 8554 RTP/AVP 96
//   a=rtpmap:96 L24/48000/2
//
// The SD card is accessed with SD_MMC in 1 bit mode: this is the fastest way to read it (a 24 bit/48 kHz
// stereo file needs 281 KB/s: SPI at the default speed provides only 327 KB/s, SD_MMC more than 1 MB/s).
// The pins of a SPI SD card module are the SD_MMC pins of slot 1: CLK=14, CMD=15 (MOSI), D0=2 (MISO), D3=13 (CS).
// Note: a card that has been used with SPI stays in SPI mode until you cut its power: power cycle the
// board (unplug USB) before you use SD_MMC.
//
// If you prefer SPI, replace the file driver with
//   FileDriverSD fd(PIN_SD_CARD_CS, "/sd");
// and mount the card with  SPI.begin(14, 2, 15, 13);  SD.begin(13, SPI, 20000000);

#include "FileAccess.hh"
#include "RTSPSimpleStreamer.hh"

FileDriverSDMMC fd("/sdcard", true /* 1 bit mode */, 14 /* clk */, 15 /* cmd */, 2 /* d0 */);
// Create the streamer in setup(): it can not be constructed during the static initialization
SimpleWAVStreamer *streamer = nullptr;

void setup() {
  Serial.begin(115200);

  // connect to WiFi and disable the power saving, which is required for a stable real time stream
  WiFi.mode(WIFI_STA);
  WiFi.begin("SSID", "password");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  WiFi.setSleep(false);
  Serial.println(WiFi.localIP());

  streamer = new SimpleWAVStreamer(fd);
  auto cfg = streamer->defaultConfig();
  cfg.destinationAddress = "239.255.42.43"; // multicast address
  cfg.filePath = "/test/test.wav"; // relative to the root of the SD card
  cfg.isAutoRestart = true;

  if (streamer->begin(cfg)) {
    streamer->play();
  }
}

void loop() {
  streamer->singleStep();
}
