# Universal ESP32 Car Alarm with SMS, GPS and Web App

> 📖 **Full article with step-by-step explanations (in Italian):**  
> **[Antifurto auto universale con ESP32 - www.emgi.it](https://www.emgi.it/2026/12/25/antifurto-auto-universale-esp32/)**
>
> More electronics, Arduino, ESP32, Home Assistant and 3D printing projects at **[www.emgi.it](https://www.emgi.it)**

![Universal ESP32 car alarm](images/cover.png)

Most car alarms either just make noise or need an app and a subscription. I designed a **universal ESP32 car alarm** around the switches already fitted in doors and bonnet. It sends an **SMS with the GPS position**, flashes the hazard lights and prevents the engine from being started. Everything is set from a phone, on a local web page with no cloud.

This project contains **design, schematics, calculations, firmware, four 3D printable cases and three guides** (guides in Italian). Current draw and battery life are **calculated** values, print times and weights are **slicer estimates**, and there is a list of bench tests to do before going anywhere near a car.

## Why universal

There is **one firmware**, not tied to a car model. Everything is chosen on the web page:

- **key** or **start button**
- **3 or 5 doors**, with zones to enable, exclude, rename, and NO or NC contacts
- hatchbacks, estates and saloons: only the position of case and antennas changes
- hazard light buttons that latch or spring back

**The real limit**: door and ignition signals must be reachable on a wire. On cars where they travel only on the **CAN bus** you have to find a point where the signal is still on a wire, or add magnetic contacts.

## What it does

- watches **6 zones**: up to 4 doors, tailgate and bonnet, with a 3 or 5 door profile
- arms and disarms from the **web page** or by **SMS**; it can also arm itself
- disarms in the car with a **hidden button**, held for one second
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

## Key start or start button

|  | Key start | Start button / keyless |
| --- | --- | --- |
| Doors | door switch wire to ground | microswitch wire in the lock, to be found with a multimeter |
| Ignition +15 | from the ignition switch | from a fuse under ignition |
| Hazard lights | usually a latching button: latching mode | usually a momentary button: momentary mode |
| Starter lock | NC contact in series with wire 50 | NC contact in series with the starter relay coil |
| When it trips | armed and ignition on | also during a door alarm |

## Hardware

**Base**

| Part | Qty | Notes |
| --- | --- | --- |
| ESP32-S3-DevKitC-1 N16R8 | 1 | the classic 30-pin DevKit runs out of pins |
| A7670E modem with GNSS, 5 V, 3.3 V logic | 1 | for example [Waveshare A7670E Cat-1/GNSS HAT](https://it.aliexpress.com/item/1005012025883571.html), 4G and 2G. Check the bands for your country |
| SIM with SMS | 1 | PIN disabled |
| MPU6050 GY-521 | 1 | tilt and vibration |
| LM2596 step-down module | 1 | trimmed to 7.2 V, charges the backup battery, with a 50 V input capacitor |
| XL6009 step-up/step-down module | 1 | trimmed to 5.1 V. It must step **up and down**: the step-up only XL6009 module does not work here |
| 6 V 4-4.5 Ah lead-acid battery | 1 | backup |
| 12 V 30/40 A car relay, 5 pins | 1 | starter lock |
| 5 V 4-relay module, optoisolated, low level trigger | 1 | siren, hazard lights, modem and the coil of the starter lock relay |
| 12 V outdoor piezo siren | 1 |  |
| BC337 | 5 | 4 relay module inputs and ignition sensing |
| 1N4007 / 1N4148 | 1 / 6 | car relay coil / zones |
| 1N5404 / 1N5822 | 1 / 2 | input / backup |
| 24 V TVS, SMCJ24CA type | 1 | input spikes |
| 1/4 W resistors |  | 1k × 11, 47k × 8, 10k × 5, 1M × 2, 220k × 2, 150 Ω × 1 |
| 10 Ω 1/2 W resistors | 2 | backup battery charge |
| Capacitors |  | 100 nF × 9, 1000 µF × 2, low ESR |
| Red 5 mm LED, push button | 1 + 1 | deterrent, hidden button |
| Fuses with holders | 4 | 5 A, 3 A, 2 A and 1 A |
| Pluggable terminal blocks, 5.08 mm | 3 | 6, 5 and 9 poles |
| Case hardware |  | M3 and M4 heat-set inserts, screws and cable ties: they depend on the case, full list in the guide |
| 25 mm straps with buckle | 2 | hold the case to the lashing eyes or by its own slots |

**Relay module**: some trigger on a high level, some on a low level, some are selectable. This design needs a **low level trigger with optocouplers**, driven by four BC337: with 3.3 V straight from the ESP32 a 5 V module can sit in an undefined state.

**Optional: remote control.** The alarm works without it. Add these parts only if you want one:

| Part | Qty | Notes |
| --- | --- | --- |
| 433.92 MHz 2-channel receiver, 12-24 V | 1 | [fixed and rolling code](https://it.aliexpress.com/item/1005003573496080.html) |
| Rolling code remote, HCS type | 1 | compatible with BFT, Benincà, Allmatic, Aprimatic, Gibidi, Sea or V2: confirm with the receiver seller |
| 1k resistor | 1 | GPIO 17 input |
| 0.5 A fuse with holder | 1 | receiver supply |
| Pluggable connector, 4 poles | 1 | +12 V, GND and channel 1 contact |
| Printed tray | 1 | only for cases B, C and D: about 1 h 38 min and 25 g |

Avoid fixed code remotes: they are easy to clone.

## Schematics

![Power supply and backup battery](schematics/1_alimentazione_tampone_en.png)

*Power supply and backup battery*

A 6 V lead-acid battery cannot be charged from 5 V, so there are **two converters in cascade**: an LM2596 step-down keeps the backup battery charged, an XL6009 step-up/step-down gives 5.1 V to ESP32, modem and relay module. The second one must also step up: with the battery at 6 V, minus the diode drop, a plain step-down does not have enough headroom.

- trim LM2596: backup battery disconnected, 7.2 V output. With the battery charged, adjust for 6.85 V at its terminals
- trim XL6009: 5.1 V before connecting ESP32 and modem
- **never use USB and the 5V pin together**

**Worst case on the 5.1 V rail (calculated)**: with siren, hazard lights and starter lock on while the modem transmits, about 2.7 A peak for less than a millisecond and 0.9 A average. The XL6009 covers the average, the two 1000 µF capacitors cover the peak. On the bench, check that the rail never drops below 4.8 V.

![Control unit: all ESP32-S3 connections](schematics/2_centralina_esp32_en.png)

*Control unit: all ESP32-S3 connections*

| GPIO | Function |
| --- | --- |
| 4, 5, 6, 7 | doors: front left, front right, rear left, rear right |
| 15, 16 | tailgate, bonnet |
| 17 | remote control, only with the optional kit |
| 11 | hidden button |
| 12 | ignition +15 |
| 1, 2 | car and backup voltage |
| 13, 21, 40, 47 | relay module channels 1-4: siren, hazard lights, modem (on at rest), coil of the starter lock relay |
| 14 | LED |
| 8, 9 | MPU6050 SDA, SCL |
| 41, 42 | modem TX, RX |

![Key start](schematics/3_variante_a_chiave_en.png)

*Key start*

![Start button](schematics/4_variante_b_start_en.png)

*Start button*

Both use the **normally closed** contact of a 30/40 A car relay fitted at the front, close to the starter wire. The module in the control unit only drives its coil: with a broken cable or the control unit off, the car starts.

## The web interface

The control unit creates its own Wi-Fi network: connect with your phone and open `http://192.168.4.1`. The drawing of the car shows live what is open. Labels are in Italian and nothing is loaded from the internet.

![Interface preview with simulated data](images/interface_car.png)

*Interface preview with simulated data*

- **Auto** (Car): status, commands, voltages, last position, plus **Traghetto** (ferry: no motion sensors for that time) and **Officina** (workshop: alarm off, starter released)
- **Impostazioni** (Settings): everything in the table below
- **Prove** (Tests): live zones, and tests for siren, LED, lights, SMS, GPS, sensor and starter lock
- **Registro** (Log): last 100 events with time and cause

![Interface preview with simulated data](images/interface_settings.png)

*Interface preview with simulated data*

![Interface preview with simulated data](images/interface_access.png)

*Interface preview with simulated data*

Without signing in, the page shows only a keypad. **There is no factory password**: at first access, which works only with the ignition on, you choose a **6-digit password** and a new Wi-Fi password. Until then the alarm cannot be armed from the page and SMS commands are refused.

- once signed in you can arm, disarm and stop the siren. The session ends after **10 minutes** without touching the page
- the password must be **typed again** to change password, network or phone numbers, to test the starter lock, for workshop mode, import and factory reset
- after **5 wrong attempts** access is locked for 5 minutes, then 15, then 60, even if power is removed. The same lock covers SMS; the hidden button always works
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
| Remote control | on or off, only with the optional kit | off |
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

- base, on the 12 V side: **70-93 mA** (ESP32-S3 with Wi-Fi always on 60-75, modem and GPS 10-18)
- with the optional receiver (up to 7 mA, seller data): **75-100 mA**
- 60 Ah car battery, using half of it: about **13-18 days** for the base, 12-17 with the receiver, alarm only
- 6 V 4 Ah backup battery with 12 V disconnected: about **15-20 hours**
- below 5.8 V of backup battery the last SMS with the position goes out, then the control unit switches off when the battery is empty

## Four cases, pick your compartment

The electronics are always the same, only the shape changes. **You print just one**, the one that fits your car.

![Render of the four shapes: A boot, B underfloor, C round, D two pieces](images/case_variants.png)

*Render of the four shapes: A boot, B underfloor, C round, D two pieces*

| Case | Outer size | Print time | Material | Where it goes |
| --- | --- | --- | --- | --- |
| A, boot | 304 × 135 × 66 mm | 28 h 52 min | 473 g | in the boot, against the rear seat |
| B, underfloor | 286 × 161 × 58 mm | 24 h 36 min | 404 g | in the compartment under the boot floor |
| C, round | Ø 259 × 58 mm, 62 mm centre hole | 28 h 41 min | 474 g | inside the rim of a space saver, or in the wheel well |
| D, two pieces | 204 × 161 × 48 mm and 135 × 114 × 55 mm | 23 h 9 min | 389 g | side compartment, close to the car battery |

Sizes include the strap lugs. Times and weights are **slicer estimates** with 0.2 mm layers, 4 walls, 20% infill, no supports. **ASA** is recommended, PETG is acceptable, PLA is not: a boot in the summer sun softens it.

- **A** follows the slope of the seat; a **base plate** stays strapped to the lashing eyes and the case hooks onto it
- **B** is a single layer, with 4 mm feet against water and a ribbed lid with columns for a boot floor resting on it. Its load capacity is not calculated
- **C** has a 62 mm centre hole, to sit in the rim of a space saver with the original wheel fixing
- **D** keeps electronics and battery apart, joined by a cable with the fuse next to the positive pole. The electronics box can stand upright, the battery must never be upside down

![Render of case A, open](images/case_open.png)

*Render of case A, open*

- all of them open **without tools**, with captive knobs
- three **pluggable terminal blocks**, so the control unit can be taken to the bench
- **no holes in the bodywork**: straps, hook-and-loop tape and, for B and C, a bracket on the original wheel fixing
- the starter lock relay is **not** in the case: it goes at the front, close to the starter wire
- the receiver of the optional remote already fits inside A; B, C and D take a separate printed tray

The models use the declared sizes of the modules: check yours with a caliper first (relay module and its holes, XL6009, ESP32 width, modem height, GY-521 holes, battery terminals).

## Which case for your car

Chosen from public road tests and manuals, **not verified on the individual cars**. Treat it as a hint: equipment changes with year, engine and trim. **Measure the compartment before printing.**

| Car | What is there | Case |
| --- | --- | --- |
| Fiat Panda (2012 onwards) | underfloor compartment that, according to an owner on a forum, also takes a full-size wheel | B without a wheel, C with a space saver |
| Dacia Sandero (from 2021) | about 78 litres under the floor without a spare wheel; the LPG version has its tank there | B; A on LPG |
| Dacia Duster (2018-2024) | on the LPG version the tank fills the wheel well | B; A on LPG |
| Jeep Avenger | adjustable floor, tyre repair kit underneath; less room in the 4xe | B; A on the 4xe |
| Toyota Yaris Cross | compartment under the adjustable floor on some front-wheel drive trims; less room in the AWD | B; A on the AWD |
| Renault Clio (from 2019) and Captur (from 2020) | underfloor compartment on non-hybrid versions; hybrids have the battery there | B; A on hybrids |
| Ford Puma | 80-litre MegaBox instead of the wheel well, washable and with a drain plug | B, raised and protected from water, or A |
| Peugeot 2008 | double floor and compartment with the repair kit under it | B |
| Peugeot 208 (from 2019) | well under the carpet, with kit or wheel depending on the version | B or C |
| VW Golf 7 | adjustable double floor; GTE and e-Golf have the battery there | B; A on electrified versions |
| Skoda Octavia (2013-2020) | underfloor compartments (max 15 kg each) and a side compartment (items up to 2.5 kg) | B or D |
| Kia Sportage (from 2022) | underfloor compartment on petrol versions, smaller on hybrids | B; A on hybrids |
| Hyundai Kona (from 2023) | large underfloor compartment; on the 2017-2023 series it is a shallow tray | B; A on the previous series |
| Opel Frontera and Grandland | underfloor compartment | B |
| Citroën C3 (from 2024) | one road test reports that there is no underfloor compartment | A |
| Alfa Romeo Giulia | 12 V battery in the boot, inside the right wing | D |
| Audi A4 (B8, B9), BMW 3 Series (many generations) | 12 V battery in the boot, usually on the right | D: short supply cable |

- B needs at least **310 × 210 × 65 mm**
- C needs at least **Ø 270 × 75 mm** inside the rim or the well, bracket included
- D needs at least **215 × 175 × 60 mm** for the electronics and **145 × 125 × 65 mm** for the battery
- for reference, spare wheel subwoofers ask for wells of about 58-65 cm in diameter and 12.5-16.5 cm in height, so B fits in an empty wheel well

**Watch the compartment:**

- **LPG tank and high voltage**: nothing on the LPG tank or near the orange cables of hybrids and electric cars
- **wheel, repair kit, towing eye and jack** must stay within reach
- **water** collects in the wells: use the feet and never block a drain
- **air**: do not seal the lead-acid battery in a closed space
- **antennas**: under the floor the metal shields them. Always run GPS and GSM outside, and test the Wi-Fi before fixing everything
- **heat**: the floor can get hot near the exhaust silencer

## Position, cables and antennas

![Generic boot: hatchback on the left, saloon on the right (render of case A)](images/case_in_boot.png)

*Generic boot: hatchback on the left, saloon on the right (render of case A)*

- **hatchback or estate**: case behind the rear seat, antennas under the parcel shelf, close to the rear window
- **saloon**: the boot is a metal box. Run the GPS and GSM antennas into the cabin, above the metal shelf. If Wi-Fi is weak too, use an ESP32-S3 board with the WROOM-1U module and an external antenna
- **cables**: along the door sill to the engine bay, through an existing grommet
- **always strap it down**: a loose case is a projectile under braking
- keep Isofix anchors, lashing eyes and spare wheel accessible

## Getting started and customising

1. Install `arduino-cli` or Arduino IDE with the **esp32** core by Espressif. No other libraries are needed
2. Copy `secrets.example.h` to `secrets.h` and change network name and password
3. Build and upload with the command below
4. Switch the ignition on, connect to the network, open `http://192.168.4.1` and complete the first access
5. Choose start type and doors
6. Save the phone numbers and send the test SMS

```
arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" firmware/antifurto_auto_esp32
```

| Parameter | Where | Example |
| --- | --- | --- |
| Network name | `AP_NOME_PREDEFINITO` in `secrets.h` | ESP-Setup (keep it neutral) |
| Wi-Fi password | `AP_PASSWORD_PREDEFINITA` in `secrets.h` | 8 to 63 characters |
| 6-digit password | web page, first access | never in the code |
| Case dimensions | top of `contenitore_antifurto.py` and `varianti.py` in `case/cad/` | CadQuery scripts |
| Phone numbers | web page, SMS section | never in the code |
| Pins | `config_pin.h` | avoid 0, 3, 19, 20, 35-37, 43-46 |

`secrets.h` is used only for the first connection, then the values are changed from the web page. **Do not publish that file.**

## Optional: remote control

The receiver takes the protected 12 V through a 0.5 A fuse, and the contact of its channel 1, in momentary mode, goes to GPIO 17. Then tick **Telecomando (optional)** in the settings and save: it is off by default and the input is ignored. A test line appears at the bottom of the Tests page, where a press is only counted. From then on each press arms or disarms.

## Before installing it in a car

⚠️ This works on the wiring of a car. **If you have no experience, go to an auto electrician.** Bench tests first:

1. **Relay module**, before connecting the car: one channel at a time, checking the contacts with a multimeter. At power-up the relays must stay still
2. Idle current, backup battery charging voltage and every zone
3. Disconnect the 12 V: the ESP32 must not restart
4. Time the siren: total length **under 3 minutes**
5. SMS out and in, also with the 12 V disconnected. Test the thresholds with a bench supply and check that a short dip, as when cranking, sends no SMS
6. Starter lock: with the control unit off the contact must stay closed and the car must start
7. A real move of more than 100 m: the right position must arrive
8. Finally 48 hours armed in the car, measuring the battery before and after

- **Fuses** close to where you take power, on every supply: 3 A control unit, 5 A siren, 2 A backup battery, 1 A ignition
- **Curtain airbags**: on the pillar the LED wire must never run in front of or over the airbag. Leave the yellow connectors alone. Disconnect the battery negative and wait before working near airbags
- **Check every wire with a multimeter**: colours change from model to model
- **Starter lock on the starter only**, never on fuel pump or ignition: stopping a moving car is dangerous
- **Siren under 3 minutes**, as required in Italy by art. 350 of the highway code regulations. The firmware accepts no more than 170 seconds. Check the rules of your country
- **Warranty and insurance** may be affected: ask first

**Known limits**: if the **car battery is disconnected** siren and lights stay off and only the SMS goes out; a siren with its own battery is needed for more. Without coverage no SMS is sent, and indoors the GPS gives the last known position. With the optional kit, whoever holds the remote can disarm even after `BLOCCA`, and the receiver is off without the car battery.

## Files

| Folder | Content |
|---|---|
| `firmware/antifurto_auto_esp32/` | Arduino sketch for ESP32-S3, comments in Italian |
| `case/` | the four 3D printable cases and the optional receiver tray: STL, STEP, 3MF plates and the CadQuery sources |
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
