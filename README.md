# CityTech Baggage Rush - JFK Airport Edition

**CET 2411 | C/C++ Programming for Embedded Systems | Fall 2026**  
New York City College of Technology (CUNY)  
Week 12: Wireless Communication and HTTP APIs

## Overview

In this project, we use the Raspberry Pi Pico 2 W to communicate with web services using HTTP requests.

We first retrieve the current New York time and weather. We then build a four-button game controller to participate in a shared multiplayer game, CityTech Baggage Rush.

## Game

[Open CityTech Baggage Rush](https://baggage-rush.m-a-rhode.workers.dev/)

Players move through a shared airport terminal and push luggage into one of four exits.

- The number on each piece of luggage indicates its point value.
- Delivering luggage to its matching exit earns its full value.
- Delivering luggage to a different exit earns 20% of its value.
- Delivering a train of luggage can earn a score multiplier.

## Development Environment

- Raspberry Pi Pico 2 W
- Visual Studio Code
- Raspberry Pi Pico C/C++ SDK
- Wokwi for VS Code
- USB serial terminal
- 2.4 GHz Wi-Fi connection for physical hardware

## Provided Files

| File | Description |
|---|---|
| baggage_rush.cpp | Starter program for HTTP communication |
| http_client.h | Wi-Fi connection and HTTPClient class |
| wifi_config.h | Wi-Fi configuration for Wokwi and physical hardware |
| lwipopts.h | lwIP network configuration |
| diagram.json | Starter Wokwi circuit |
| wokwi.toml | Wokwi simulation configuration |

Create a new Pico 2 W C/C++ project named `baggage_rush` and follow the Week 12 lecture instructions.

## Game Controller

Extend the provided starter circuit by adding three pushbuttons.

| Button | GPIO | Direction |
|---|---|---|
| Blue | GP19 | Up |
| Yellow | GP18 | Left |
| Red | GP17 | Right |
| White | GP16 | Down |

All four buttons connect between their corresponding GPIO pins and GND. Internal pull-up resistors are enabled in the BUTTON class.

## HTTP API

The game can be controlled directly by entering URLs into a web browser or by sending HTTP requests from the Pico.

| Endpoint | Parameters | Function |
|---|---|---|
| /api/join | id, name | Register a player |
| /api/move | id, action | Move a player |
| /api/state | id | Retrieve player information |
| /api/heartbeat | id | Keep a player active |
| /api/leave | id | Unregister a player |

Supported movement actions: `up`, `down`, `left`, `right`.

Players are automatically removed after approximately 90 seconds of inactivity.

Choose your own unique player ID when testing in the browser or Wokwi. The physical Pico uses its unique board ID.

## Wokwi and Physical Hardware

Set `WOKWI` to:

- `1` for Wokwi simulation.
- `0` for the physical Pico 2 W.

Wokwi networking may be considerably slower than physical hardware. Wait for each HTTP response before pressing another button.

Use Wokwi to verify the application and the physical Pico to play the game.

## Wi-Fi Configuration

Enter your local Wi-Fi credentials in `wifi_config.h` when using physical hardware.

Do not publish or submit your Wi-Fi password.

The provided HTTPClient supports plain HTTP on port 80. Do not use it to transmit sensitive information.


## Course Material

CET 2411 - C/C++ Programming for Embedded Systems  
Department of Computer Engineering Technology  
New York City College of Technology (CUNY)

## Pico 2 W Wi-Fi Diagnostics

The firmware assumes buttons, LEDs, or other components may already be
connected. It uses USB serial and leaves the exposed GPIO pins alone.
The LED GPIO check reads an internal pin on the onboard wireless chip.

1. Hold BOOTSEL while connecting the Pico 2 W with a USB data cable.
   Copy **wifi_diagnostics.uf2** to the RP2350 drive. The board will restart.
   Flashing replaces the firmware currently running on the board. Reflash
   baggage_rush.uf2 when you are ready to return to the game.
2. Open the Pico's USB serial port. Use 115200 baud, 8N1, no flow control,
   and local echo off. On macOS the port is usually /dev/cu.usbmodem*,
   on Linux /dev/ttyACM*, and on Windows COM*. Press Enter for help.
3. Type scan to check for your 2.4 GHz network. Type join, enter the exact
   SSID, choose its security mode, and enter its passphrase. The terminal
   should display no characters as you type the passphrase.
4. Run test even if join failed. It reports the board ID, uptime, Wi-Fi
   driver initialization, and whether the onboard wireless chip answers
   an LED GPIO read. If the link is down, test also scans for nearby
   2.4 GHz networks. If the link reports UP, test runs the network probes.
   Save the output with your join log if you need to share a report.

Reading the report

- An LED GPIO read checks communication with the wireless chip. It does
  not check whether the LED lights or measure antenna or power health.
- If the scan sees no networks, repeat beside a known-good 2.4 GHz access
  point. Compare with a second Pico 2 W using the same firmware, USB cable,
  port, position, and orientation. A successful join exercises Wi-Fi
  transmission and reception.

- NONET: The Pico did not find a matching access point. Check the SSID,
  2.4 GHz availability, signal, and whether the SSID is hidden.
- BADAUTH: Check the password and security mode. The menu supports open
  and personal Wi-Fi. Enterprise/802.1X needs a different client.
- NOIP: Wi-Fi association succeeded. Check DHCP and device registration.
- Gateway ping times out: ICMP may be filtered. Compare with the public
  TCP result before concluding that routing failed.
- Public TCP fails: The probe checks one external destination on port 443.
  Try tcp with another known reachable destination to compare.
- Public TCP succeeds but DNS fails: Check the DHCP-provided DNS servers.
  A cached answer tells you what the Pico already knows.
- Game host resolves but TCP port 80 fails: Check plain HTTP filtering
  and whether the service is reachable from the same network.
- HTTP returns a status: An HTTP responder is reachable. A redirect may
  be normal or come from a sign-in portal. The probe uses HEAD / and
  does not join a game or verify game API behavior.

Use dns, ping, tcp, and http for individual probes. Use leave to disconnect.
Passwords are entered each time you join and are not stored in flash.
