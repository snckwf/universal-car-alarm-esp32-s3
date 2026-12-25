# Universal ESP32 Car Alarm with SMS, GPS and Web App

> 📖 **Full article with step-by-step explanations (in Italian):**  
> **[Antifurto auto universale con ESP32 - www.emgi.it]({{URL_ARTICOLO_EMGI}})**
>
> More electronics, Arduino, ESP32, Home Assistant and 3D printing projects at **[www.emgi.it](https://www.emgi.it)**

![Universal ESP32 car alarm](images/cover.png)

Most car alarms either just make noise or need an app and a subscription. I designed a **universal ESP32 car alarm** around the switches already fitted in doors and bonnet. It sends an **SMS with the GPS position**, flashes the hazard lights and prevents the engine from being started. Everything is set from a phone, on a local web page with no cloud.

This project contains **design, schematics, calculations, firmware, a 3D printable case and three guides** (guides in Italian). Current draw and battery life are **calculated** values, print times and weights are **slicer estimates**, and there is a list of bench tests to do before going anywhere near a car.

## Why universal

There is **one firmware**, not tied to a car model. Everything is chosen on the web page:

- **key** or **start button**
- **3 or 5 doors**, with zones to enable, exclude, rename, and NO or NC contacts
- hatchbacks, estates and saloons: only the position of case and antennas changes
- hazard light buttons that latch or spring back

**The real limit**: door and ignition signals must be reachable on a wire. On cars where they travel only on the **CAN bus** you have to find a point where the signal is still on a wire, or add magnetic contacts.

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
| Pluggable terminal blocks, 5.08 mm | 3 | 6, 5 and 9 poles |
| Case hardware |  | heat-set inserts 4 × M3 and 3 × M4, screws M3×8, M3×12, M4×14 and M4×16 |
| 25 mm straps with buckle | 2 | hold the case to the boot lashing eyes |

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

![Interface preview with simulated data](images/interface_access.png)

*Interface preview with simulated data*

Without signing in, the page shows only a keypad. **There is no factory password**: at first access, which works only with the ignition on, you choose a **6-digit password** and a new Wi-Fi password. Until then the alarm cannot be armed from the page and SMS commands are refused.

- once signed in you can arm, disarm and stop the siren. The session ends after **10 minutes** without touching the page
- the password must be **typed again** to change password, network or phone numbers, to test the starter lock, for workshop mode, import and factory reset
- after **5 wrong attempts** access is locked for 5 minutes, then 15, then 60, even if power is removed. The same lock covers SMS; remote and hidden button always work
- **forgotten password**: a code sent by SMS to number 1, valid for 10 minutes, or in the car with ignition on, alarm disarmed and hidden button held for 10 seconds. If both are lost, erase the flash over USB and upload the firmware again

**How much it protects**: 6 digits are enough because attempts are limited and because an attacker must first join the Wi-Fi network, so use a **long Wi-Fi password**, at least 16 characters. The page is plain HTTP inside the WPA2 network of the control unit, and whoever takes the unit apart and reads its flash can work out the code.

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
| Network and access | Wi-Fi name and password, 6-digit password | chosen at first access |
| Copy | export and import (without passwords and numbers), factory reset |  |

## SMS commands

Accepted only from the saved numbers, three at most. The commands are in Italian.

| SMS | Password | Effect |
| --- | --- | --- |
| `STATO` | no | status, open zones and voltages |
| `POSIZIONE` | no | map link |
| `INSERISCI` | no | arms, if the ignition is off |
| `SIRENA OFF` | no | stops the siren |
| `DISINSERISCI password` | yes | disarms |
| `BLOCCA password` | yes | prevents the next start. With the ignition on it waits until it is switched off |
| `SBLOCCA password` | yes | releases the starter |

The password is the same 6 digits used on the web page. The sender of an SMS can be spoofed, so sensitive actions always ask for it. The message stays in the memory of your phone: delete it after sending.

## Current draw and battery life (calculated)

- total on the 12 V side: **75-100 mA** (ESP32-S3 with Wi-Fi always on 60-75, modem and GPS 10-18, receiver up to 7)
- 60 Ah car battery, using half of it: about **12-17 days**, alarm only
- 6 V 4 Ah backup battery with 12 V disconnected: about **15-20 hours**
- below 5.8 V of backup battery the last SMS with the position goes out, then the control unit switches off when the battery is empty

## 3D printable case

The case measures **304 × 135 × 66 mm** and is designed to sit in the boot against the rear seat, with the backup battery inside. One side follows the slope of the seat, the other is slanted so that bags slide over it.

![Render of the open case](images/case_open.png)

*Render of the open case*

- opens **without tools**, with two captive knobs
- the modules sit on a **sled**: two screws and it lifts out, with the radio receiver below
- three **pluggable terminal blocks**, so the control unit can be taken to the bench
- a **base plate** stays strapped to the lashing eyes and the case hooks onto it: no holes in the floor
- the starter lock relay is **not** in the case: it goes at the front, close to the starter wire

| Part | Estimated time | Estimated material |
| --- | --- | --- |
| Base | 11 h 28 min | 195 g |
| Lid | 8 h 27 min | 142 g |
| Base plate | 5 h 48 min | 95 g |
| Sled | 1 h 55 min | 28 g |
| Battery bridge, cable clamp, 3 knobs | 56 min | 14 g |
| Total | about 28 h 30 min | 474 g |

**Slicer estimates** with 0.2 mm layers, 4 walls, 20% infill, no supports. **ASA** is recommended, PETG is acceptable, PLA is not: a boot in the summer sun softens it. The model uses the declared sizes of the modules: check yours with a caliper first (XL6009, ESP32 width, modem height, GY-521 holes, battery terminals).

## Where it goes in the car

![Generic boot: hatchback on the left, saloon on the right (render)](images/case_in_boot.png)

*Generic boot: hatchback on the left, saloon on the right (render)*

- **hatchback or estate**: case behind the rear seat, antennas under the parcel shelf, close to the rear window
- **saloon**: the boot is a metal box. Run the GPS and GSM antennas and the receiver wire into the cabin, above the metal shelf. If Wi-Fi is weak too, use an ESP32-S3 board with the WROOM-1U module and an external antenna
- **cables**: along the door sill to the engine bay, through an existing grommet
- **always strap it down**: a loose case is a projectile under braking
- keep Isofix anchors, lashing eyes and spare wheel accessible

## Getting started and customising

1. Install `arduino-cli` or Arduino IDE with the **esp32** core by Espressif. No other libraries are needed
2. Copy `secrets.example.h` to `secrets.h` and change network name and password
3. Build and upload with the command below
4. Switch the ignition on, connect to the network, open `http://192.168.4.1` and complete the first access
5. Choose variant and doors
6. Save the phone numbers and send the test SMS

```
arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" firmware/antifurto_auto_esp32
```

| Parameter | Where | Example |
| --- | --- | --- |
| Network name | `AP_NOME_PREDEFINITO` in `secrets.h` | ESP-Setup (keep it neutral) |
| Wi-Fi password | `AP_PASSWORD_PREDEFINITA` in `secrets.h` | 8 to 63 characters |
| 6-digit password | web page, first access | never in the code |
| Case dimensions | top of `case/cad/contenitore_antifurto.py` | CadQuery script |
| Phone numbers | web page, SMS section | never in the code |
| Pins | `config_pin.h` | avoid 0, 3, 19, 20, 35-37, 43-46 |

`secrets.h` is used only for the first connection, then the values are changed from the web page. **Do not publish that file.**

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
- **Curtain airbags**: on the pillar the LED wire must never run in front of or over the airbag. Leave the yellow connectors alone. Disconnect the battery negative and wait before working near airbags
- **Check every wire with a multimeter**: colours change from model to model
- **Starter lock on the starter only**, never on fuel pump or ignition: stopping a moving car is dangerous
- **Siren under 3 minutes**, as required in Italy by art. 350 of the highway code regulations. The firmware accepts no more than 170 seconds. Check the rules of your country
- **Warranty and insurance** may be affected: ask first

**Known limits**: if the **car battery is disconnected** siren, lights and receiver stay silent and only the SMS goes out; a siren with its own battery is needed for more. Without coverage no SMS is sent, and indoors the GPS gives the last known position. Whoever holds the remote can disarm even after `BLOCCA`.

## Files

| Folder | Content |
|---|---|
| `firmware/antifurto_auto_esp32/` | Arduino sketch for ESP32-S3, comments in Italian |
| `case/` | 3D printable case: STL, STEP, 3MF plates and the CadQuery source |
| `guides/` | assembly, control unit wiring and car wiring guides (HTML, in Italian: download and open in a browser) |
| `tests/` | tests of alarm logic and web access that run on a PC with g++ |
| `schematics/` | five diagrams in SVG and PNG, with the Python (schemdraw) source |
| `images/` | cover and interface previews |

To run the logic tests: `g++ -std=c++17 -I firmware/antifurto_auto_esp32 tests/test_logica.cpp -o test_logica && ./test_logica`

The web access tests build the real sketch with the stub libraries in `tests/finti/` (copy `secrets.example.h` to `secrets.h` first): `g++ -std=c++17 -I tests/finti -I firmware/antifurto_auto_esp32 tests/test_accesso.cpp -o test_accesso && ./test_accesso`

Last modified: 25/12/2026

## License

- Code: [MIT](LICENSE)
- Schematics, case, guides and images: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

Brand names are used only to describe compatibility.

---

**Author:** Massimiliano Sandrin - **[eMGi.it](https://www.emgi.it)** · Questions and comments below the article on the website.
