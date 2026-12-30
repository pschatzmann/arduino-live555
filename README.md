## Arduino LIVE555 Streaming Media 

[LIVE555](http://www.live555.com/) is a set of open source (LGPL) C++ libraries developed by Live Networks, Inc. for multimedia streaming. The libraries support open standards such as RTP/RTCP and RTSP for streaming, and can also manage video RTP payload formats such as MPEG, AAC, AMR, AC-3 and Vorbis.

It is used internally by well-known software such as VLC and mplayer.

In order to make the library available for Arduino I have 

- Created the src directory with small wrapper files that `#include` the original sources (no symlinks are used, so the library also works on file systems without symlink support)
- Deactivated exceptions (with the help of #defines)
- Used lwip as network interface
- Replaced printf(stderr, ...) with a separate LOG() method, so that we can handle them properly in Arduino
- Renamed inet.c to inet.cpp so that we can use c++ classes
- Applied plenty of additional corrections, so that the library runs on an Arduino-ESP32 
- Used a file abstraction layer (`FileDriver`) to replace the stdio.h operations so that we can use different SD libraries

The biggest challenge was with the last point. Unfortunately Arduino does not provide a proper stdio.h implementation that can be used to access files. On the other hand most projects assume that stdio.h is available and therfore do not use any additional abstraction layer: live555 is here not an exception.

### Use Cases

- Stream Audio or Video to a Microcontroller
- Stream Audio or Video from a Microcontroller and play it e.g. with the help of the VLC Player

### Class Documentation

Here is the [generated class documentation](https://pschatzmann.github.io/arduino-live555/html/classes.html)

### Project Status

Tested on an ESP32 (Arduino ESP32 core 4.0.0) with an SD card:

- The RTSP player works.
- The RTSP media server works: files on the SD card (e.g. MP3) can be played from any RTSP client (VLC, ffplay, ffmpeg) with a URL, see [Quick Start](#quick-start-rtsp-media-server). 
- The multicast MP3 streamer works: a 128 kbps MP3 is sent in real time without packet loss.
- The multicast WAV streamer works: even a 24 bit / 48 kHz stereo file (2.3 Mbit/s) is sent in real time without packet loss.

The earlier problems with the streaming (crashes and breaking up sound) were caused by configuration and porting bugs, which are fixed:

- `RTP_PAYLOAD_PREFERRED_SIZE` was larger than `RTP_PAYLOAD_MAX_SIZE`. The packet buffer was therefore never allocated and the first packet crashed the ESP32.
- `OutPacketBuffer::maxSize` was fixed to 2 MB, which can not be allocated on an ESP32. It is now taken from `MAX_SIZE_555` in [Config.hh](UsageEnvironment/include/Config.hh).
- The streamer classes were still using the old `AbstractFile` and did not compile with the `FileDriver` file abstraction.
- `time_t` is 64 bit in the current ESP32 toolchain: printing it with `%ld` crashed the generation of the SDP description (DESCRIBE).
- File names with spaces (or other characters that are URL encoded) were not found by the RTSP server, and the RTSP URLs that were sent back to the client were not URL encoded.
- Each `select()` call takes about 0.5 ms on the ESP32, even with a 0 timeout, and was called 4 times per packet. For high bitrate streams (e.g. 24 bit / 48 kHz PCM with more than 200 packets per second) this was too slow and the stream played only at about 70% of the real speed. The `SimpleTaskScheduler` now processes all due tasks first and polls the sockets at most every 2 ms.
- On the desktop, `NetCommon.cpp` (Arduino only) redefined `close()` which resulted in an endless recursion.

### Quick Start: RTSP Media Server

The media server serves the files of an SD card on demand. The file type is determined by the file name extension (.mp3, .wav, .aac, .ac3, .amr, .264, .265, .mkv, .ogg, .ts, ...).
See [MediaServer.ino](examples/MediaServer/MediaServer.ino): set the WiFi `ssid` and `password`, upload it and open the serial monitor. A client can then play any file with

```
ffplay rtsp://<ip-of-the-esp32>/<path-on-the-sd-card>
```

e.g. `rtsp://192.168.1.33/Music/Neil%20Young/After%20the%20Gold%20Rush/05%20Till%20the%20Morning%20Comes.mp3`. Spaces in the file name must be written as `%20`.

### Quick Start: Multicast Streaming

The examples [Mp3Streamer](examples/Mp3Streamer/Mp3Streamer.ino) and [WavStreamer](examples/WavStreamer/WavStreamer.ino) send a file from the SD card as multicast RTP. They contain no RTSP server, so the players need a SDP file that describes the stream, e.g. for a MP3 file

```
v=0
c=IN IP4 239.255.42.42/1
m=audio 8554 RTP/AVP 14
a=rtpmap:14 MPA/90000
```

and then `ffplay -protocol_whitelist file,udp,rtp stream.sdp`.

### Tips

- `SimpleMP3Streamer` and the other simple streamers only remember the file driver in the constructor: all setup and allocations (scheduler, environment, sockets) happen in `begin()`, so they are safe to define as global variables. Call `begin()` from `setup()` after the network is up.
- Switch off the WiFi power saving with `WiFi.setSleep(false)` to get a stable real time stream.
- The detailed debug logging (printed for each packet) is switched off. Activate it only for debugging with `#define LIVE555_DEBUG` (e.g. with the build flag `-DLIVE555_DEBUG`).
- For high bitrates read the SD card with `SD_MMC` (1 bit mode: 1.2 MB/s) instead of SPI (327 KB/s with the default settings, 826 KB/s with `SD.begin(cs, SPI, 20000000)`), e.g. `FileDriverSDMMC fd("/sdcard", true, 14, 15, 2);` for a SPI SD card module that is connected to CLK=14, MOSI=15, MISO=2 and CS=13: these are the pins of the SDMMC slot 1. A card that has been used with SPI stays in SPI mode until its power is cut: power cycle the board (unplug USB) before you use `SD_MMC`.
- The SD card access is configured with a `FileDriver` e.g. `FileDriverSD fd(PIN_SD_CARD_CS, "/sd");`: file names are resolved relative to the path.

### Installation

For Arduino you can download the library as zip and call include Library -> zip library. Or you can git clone this project into the Arduino libraries folder e.g. with

```
cd  ~/Documents/Arduino/libraries
git clone pschatzmann/arduino-live555.git
```

I recommend to use the git method, so that you can simply get updates by executing the ```git pull``` command in the arduino-live555 library folder.

For building and running the code on your desktop we use CMake (the original make files have been replaced):

```
cmake -S . -B build
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

The tests start the `live555MediaServer` and receive a stream with `openRTSP`. Further details can be found in the [build instructions](BUILD.md).

