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
