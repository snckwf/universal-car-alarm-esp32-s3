# Car alarm with ESP32-S3: SMS, GPS and starter lock

> 📖 **Full article with step-by-step explanations (in Italian):**  
> **[Antifurto auto con ESP32-S3: SMS, GPS e blocco motore - www.emgi.it]({{URL_ARTICOLO_EMGI}})**
>
> More electronics, Arduino, ESP32, Home Assistant and 3D printing projects at **[www.emgi.it](https://www.emgi.it)**

![Car alarm with ESP32-S3](images/cover.png)

Most car alarms either just make noise or need an app and a subscription. I designed this one around the switches already fitted in doors and bonnet. It sends an **SMS with the GPS position**, flashes the hazard lights and prevents the engine from being started. Everything is set from a phone, on a local web page with no cloud.

This project contains **design, schematics, calculations and firmware**. Current draw and battery life are **calculated** values, and there is a list of bench tests to do before going anywhere near a car.

## What it does

- watches **6 zones**: up to 4 doors, tailgate and bonnet, with a 3 or 5 door profile
- arms and disarms with a **rolling code remote**, from the web page or by SMS
- on alarm: **siren** (4 s on, 1 s off), **hazard lights** and **SMS**
- locks the **starter** with a relay that lets the car start when at rest
- detects a car that is **lifted or moved**: more than 3 degrees of tilt, long vibration or more than 100 m from where it was armed
- sends a new position every 2 minutes while the car moves, up to 20 SMS per event
- has a **backup battery**: with the car battery disconnected, control unit, modem and GPS stay on and the SMS goes out
- watches the **car battery** and warns when it is low
- keeps a **log** of the last 100 events

**What it does not do**: it does not drive the central locking, does not talk to the CAN bus and never acts while the engine is running.

![Block diagram](schematics/5_schema_blocchi_en.png)

*Block diagram*

## Two variants, one firmware

|  | Key start | Start button / keyless |
| --- | --- | --- |
| Doors | door switch wire to ground | microswitch wire in the lock, to be found with a multimeter |
| Ignition +15 | from the ignition switch | from a fuse under ignition |
| Hazard lights | usually a latching button: latching mode | usually a momentary button: momentary mode |
| Starter lock | NC contact in series with wire 50 | NC contact in series with the starter relay coil |
| When it trips | armed and ignition on | also during a door alarm |

## Hardware

| Part | Qty | Notes |
| --- | --- | --- |
| ESP32-S3-DevKitC-1 N16R8 | 1 | the classic 30-pin DevKit runs out of pins |
| A7670E modem with GNSS, 5 V, 3.3 V logic | 1 | for example [Waveshare A7670E Cat-1/GNSS HAT](https://it.aliexpress.com/item/1005012025883571.html), 4G and 2G. Check the bands for your country |
| SIM with SMS | 1 | PIN disabled |
| 433.92 MHz 2-channel receiver, 12-24 V | 1 | [fixed and rolling code](https://it.aliexpress.com/item/1005003573496080.html) |
| Rolling code remote, HCS type | 1 | compatible with BFT, Benincà, Allmatic, Aprimatic, Gibidi, Sea or V2: confirm with the receiver seller |
| MPU6050 GY-521 | 1 | tilt and vibration |
| LM2596 step-down module | 1 | trimmed to 7.2 V, charges the backup battery, with a 50 V input capacitor |
| XL6009 step-up/step-down module | 1 | trimmed to 5.1 V. It must step **up and down**: the step-up only XL6009 module does not work here |
| 6 V 4-4.5 Ah lead-acid battery | 1 | backup |
| 12 V 30/40 A car relay, 5 pins | 1 | starter lock |
| SRD-12VDC-SL-C relay | 2 | siren, hazard lights |
| SRD-05VDC-SL-C relay | 1 | modem restart |
| 12 V outdoor piezo siren | 1 |  |
| BC337 | 5 | 4 relays and ignition sensing |
| 1N4007 / 1N4148 | 4 / 6 | coils / zones |
| 1N5404 / 1N5822 | 1 / 2 | input / backup |
| 24 V TVS, SMCJ24CA type | 1 | input spikes |
| 1/4 W resistors |  | 1k × 11, 47k × 8, 10k × 5, 1M × 2, 220k × 2, 330 Ω × 1, 150 Ω × 1 |
| 10 Ω 1/2 W resistors | 2 | backup battery charge |
| Capacitors |  | 100 nF × 9, 1000 µF × 1 |
| Red 5 mm LED, push button | 1 + 1 | deterrent, hidden button |
| Fuses with holders | 4 | 5 A, 3 A, 2 A and 1 A |

Avoid fixed code remotes: they are easy to clone.

## Schematics

![Power supply and backup battery](schematics/1_alimentazione_tampone_en.png)

*Power supply and backup battery*

A 6 V lead-acid battery cannot be charged from 5 V, so there are **two converters in cascade**: an LM2596 step-down keeps the backup battery charged, an XL6009 step-up/step-down gives 5.1 V to ESP32 and modem. The second one must also step up: with the battery at 6 V, minus the diode drop, a plain step-down does not have enough headroom.

- trim LM2596: backup battery disconnected, 7.2 V output. With the battery charged, adjust for 6.85 V at its terminals
- trim XL6009: 5.1 V before connecting ESP32 and modem
- **never use USB and the 5V pin together**

![Control unit: all ESP32-S3 connections](schematics/2_centralina_esp32_en.png)

*Control unit: all ESP32-S3 connections*

| GPIO | Function |
| --- | --- |
| 4, 5, 6, 7 | doors: front left, front right, rear left, rear right |
| 15, 16 | tailgate, bonnet |
| 17 | remote control |
| 11 | hidden button |
| 12 | ignition +15 |
| 1, 2 | car and backup voltage |
| 13, 21, 47, 40 | relays: siren, hazard lights, starter lock, modem |
| 14 | LED |
| 8, 9 | MPU6050 SDA, SCL |
| 41, 42 | modem TX, RX |

![Key start variant](schematics/3_variante_a_chiave_en.png)

*Key start variant*

![Start button variant](schematics/4_variante_b_start_en.png)

*Start button variant*

Both variants use a **normally closed** contact: with the control unit off or faulty, the car starts.

## The web interface

The control unit creates its own Wi-Fi network: connect with your phone and open `http://192.168.4.1`. The drawing of the car shows live what is open. Labels are in Italian and nothing is loaded from the internet.

![Interface preview with simulated data](images/interface_car.png)

*Interface preview with simulated data*

- **Auto** (Car): status, commands, voltages, last position, plus **Traghetto** (ferry: no motion sensors for that time) and **Officina** (workshop: alarm off, starter released)
- **Impostazioni** (Settings): everything in the table below
- **Prove** (Tests): live zones, and tests for remote, siren, LED, lights, SMS, GPS, sensor and starter lock
- **Registro** (Log): last 100 events with time and cause

![Interface preview with simulated data](images/interface_settings.png)

*Interface preview with simulated data*

Disarming, tests and settings need the **PIN**. After 5 wrong attempts it is locked for 15 minutes.

| Section | What you set | Default |
| --- | --- | --- |
| Car | key or start button, 3 or 5 doors | key, 5 doors |
| Zones | name, active or excluded, instant or delayed, NO or NC contact | all active, instant, NO |
| Times | exit and entry (5-60 s), alarm length (20-170 s), alarms per zone (1-3) | 15 s, 15 s, 150 s, 3 |
| Siren and chirps | confirmation chirps, silent at night | yes, no (22:00-7:00) |
| Hazard lights | momentary or latching, timing, flashes | latching, 1 and 2 flashes |
| Starter lock | enabled, when it trips | yes, with ignition on |
| Motion | tilt (1-15°), vibration, GPS radius (50-2000 m) | 3°, 100 m |
| SMS | 3 numbers with different alerts, position interval (1-30 min), maximum per event (1-50) | 2 min, 20 SMS |
| Batteries | thresholds, reading calibration, Wi-Fi off on low battery | car 12.0 V, backup 5.8 V, Wi-Fi 11.9 V |
| Comfort | automatic arming, re-arming if no door is opened | off |
| Network and access | Wi-Fi name and password, PIN | change them at once |
| Copy | export and import (without password, PIN and numbers), factory reset |  |

## SMS commands

Accepted only from the saved numbers, three at most. The commands are in Italian.

| SMS | PIN | Effect |
| --- | --- | --- |
| `STATO` | no | status, open zones and voltages |
| `POSIZIONE` | no | map link |
| `INSERISCI` | no | arms, if the ignition is off |
| `SIRENA OFF` | no | stops the siren |
| `DISINSERISCI pin` | yes | disarms |
| `BLOCCA pin` | yes | prevents the next start. With the ignition on it waits until it is switched off |
| `SBLOCCA pin` | yes | releases the starter |

PIN commands stay disabled while the default PIN is in use. The sender of an SMS can be spoofed, so sensitive actions always ask for the PIN.

## Current draw and battery life (calculated)

- total on the 12 V side: **75-100 mA** (ESP32-S3 with Wi-Fi always on 60-75, modem and GPS 10-18, receiver up to 7)
- 60 Ah car battery, using half of it: about **12-17 days**, alarm only
- 6 V 4 Ah backup battery with 12 V disconnected: about **15-20 hours**
- below 5.8 V of backup battery the last SMS with the position goes out, then the control unit switches off when the battery is empty

## Getting started and customising

1. Install `arduino-cli` or Arduino IDE with the **esp32** core by Espressif. No other libraries are needed
2. Copy `secrets.example.h` to `secrets.h` and change network name, password and PIN
3. Build and upload with the command below
4. Connect to the network, open `http://192.168.4.1`, choose variant and doors
5. Save the phone numbers and send the test SMS

```
arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" firmware/antifurto_auto_esp32
```

| Parameter | Where | Example |
| --- | --- | --- |
| Network name | `AP_NOME_PREDEFINITO` in `secrets.h` | ESP-Setup (keep it neutral) |
| Wi-Fi password | `AP_PASSWORD_PREDEFINITA` in `secrets.h` | 8 to 63 characters |
| PIN | `PIN_PREDEFINITO` in `secrets.h` | 4 to 8 digits |
| Phone numbers | web page, SMS section | never in the code |
| Pins | `config_pin.h` | avoid 0, 3, 19, 20, 35-37, 43-46 |

`secrets.h` is used only at first start, then the values are changed from the web page. **Do not publish that file.**

## Before installing it in a car

⚠️ This works on the wiring of a car. **If you have no experience, go to an auto electrician.** Bench tests first:

1. Idle current, backup battery charging voltage and every zone
2. Disconnect the 12 V: the ESP32 must not restart
3. Time the siren: total length **under 3 minutes**
4. SMS out and in, also with the 12 V disconnected. Test the thresholds with a bench supply and check that a short dip, as when cranking, sends no SMS
5. Starter lock: with the control unit off the contact must stay closed and the car must start
6. A real move of more than 100 m: the right position must arrive
7. Finally 48 hours armed in the car, measuring the battery before and after

- **Fuses** close to where you take power, on every supply: 3 A control unit, 5 A siren, 2 A backup battery, 1 A ignition
- **Curtain airbags**: on the pillar the LED wire must never run in front of or over the airbag. Leave the yellow cables alone
- **Check every wire with a multimeter**: colours change from model to model
- **Starter lock on the starter only**, never on fuel pump or ignition: stopping a moving car is dangerous
- **Siren under 3 minutes**, as required in Italy by art. 350 of the highway code regulations. The firmware accepts no more than 170 seconds. Check the rules of your country
- **Warranty and insurance** may be affected: ask first

**Known limits**: if the **car battery is disconnected** siren, lights and receiver stay silent and only the SMS goes out; a siren with its own battery is needed for more. Without coverage no SMS is sent, and indoors the GPS gives the last known position. Whoever holds the remote can disarm even after `BLOCCA`.

## Files

| Folder | Content |
|---|---|
| `firmware/antifurto_auto_esp32/` | Arduino sketch for ESP32-S3, comments in Italian |
| `tests/` | tests of the alarm logic that run on a PC with g++ |
| `schematics/` | five diagrams in SVG and PNG, with the Python (schemdraw) source |
| `images/` | cover and interface previews |

To run the tests: `g++ -std=c++17 -I firmware/antifurto_auto_esp32 tests/test_logica.cpp -o test_logica && ./test_logica`

Last modified: 24/12/2026

## License

- Code: [MIT](LICENSE)
- Schematics and images: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

Brand names are used only to describe compatibility.

---

**Author:** Massimiliano Sandrin - **[eMGi.it](https://www.emgi.it)** · Questions and comments below the article on the website.
