# Pico-genesisPlus

A Sega Genesis/Mega Drive emulator for the Raspberry Pi Pico 2 (RP2350). It plays games from an SD card and puts the picture on your TV or monitor over HDMI. Besides HDMI, LCD screens are supported, starting with the [Fruit Jam Touch Deck](#fruit-jam-touch-deck) and the [PicoPocket handhelds](#picopocket-and-picopocket-royale). Connect a game controller, pick a game from the menu and play.

Based on [Gwenesis](https://github.com/bzhxx/gwenesis) by bzhxx, with the Sega CD hardware from [PicoDrive](https://github.com/irixxxx/picodrive).

## Screenshots

<table>
  <tr>
    <td><img width="400" alt="The list of games, with the box art and details of Sonic The Hedgehog beside it" src="assets/screenshots/list.png" /></td>
    <td><img width="400" alt="The settings menu over a running game" src="assets/screenshots/settings.png" /></td>
  </tr>
  <tr>
    <td align="center">Game list with box art</td>
    <td align="center">Settings over the running game</td>
  </tr>
  <tr>
    <td><img width="400" alt="The splash screen, with a game playing on a television" src="assets/screenshots/splash.png" /></td>
    <td><img width="400" alt="Sonic The Hedgehog on the emulator" src="assets/screenshots/game.png" /></td>
  </tr>
  <tr>
    <td align="center">Splash screen</td>
    <td align="center">Sonic The Hedgehog</td>
  </tr>
</table>

The menu is described under [Graphical menu](#graphical-menu).

## Features

**Games**
- Genesis/Mega Drive cartridge roms (`.md`, `.bin`) from every region. The region, and with it 50 or 60 Hz, follows the rom header.
- Roms larger than 4 MB that switch banks, such as *Super Street Fighter II*, and on boards with HSTX video, PSRAM and 16 MB of flash roms of up to about 15 MB, such as *Demons of Asteborg*. See [Large games](#large-games).
- Sega CD/Mega-CD discs as `.cue`/`.bin`, on boards with HSTX video and PSRAM. A Sega CD BIOS is needed. Some games run, others still have bugs and graphical artifacts. Most are too slow to be playable. See [Sega CD and MD+](#sega-cd-and-md).
- MD+ games, cartridge games patched to play CD audio, and cartridge games that use an attached Sega CD, such as *Pier Solar* with its *Enhanced Soundtrack Disc*. See [MD+ games](#md-games) and [Cartridge games with a Sega CD disc](#cartridge-games-with-a-sega-cd-disc).
- Battery-backed cartridge saves, *Pier Solar*'s EEPROM and the Sega CD's backup memory, kept on the SD card in the file layouts PC emulators use. See [Saved games](#saved-games).

**Picture and sound**
- 60 Hz HDMI output with sound on boards with HSTX video. Other boards use the PicoDVI driver at 77.1 Hz, and games run slower there. See [Supported boards](#supported-boards).
- On the Fruit Jam, the [Fruit Jam Touch Deck](#fruit-jam-touch-deck) display instead of a monitor.
- The [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale) handhelds, with their own display, buttons and speaker.
- Screen modes with and without scanlines, [frame skip](#frame-skip) and a framerate display.
- On the Fruit Jam, sound also through the built-in speaker and the headphone jack, with volume control and a VU meter on the board's LEDs. On the Pimoroni Pico DV Demo Base and the Murmulator M1, sound through the line-out jack. On the Olimex RP2040-PICO-PC, sound also through the audio jack. On the Pico Computer 3 and the PCB for the Waveshare RP2350-PiZero, sound through HDMI or the audio jack.

**Controllers**
- USB controllers (Dual Shock/Dual Sense, PSClassic, XInput, Genesis Mini 1 and 2, Retro-Bit Arcade Pad, NES and SNES style pads), NES and SNES controllers on the GPIO port, SNES Classic and Wii Classic Pro controllers on the Fruit Jam and the Pico Computer 3, Bluetooth controllers through BlueRetro on the PCB for the Waveshare RP2350-PiZero, and a USB keyboard. See [Controllers and buttons](#controllers-and-buttons).
- 3 and 6 button controllers, chosen per game from the cartridge header or set in the settings menu. Non-Genesis controllers are mapped by the position of their buttons. See [3 and 6 button games](#3-and-6-button-games).

**Menu**
- A [graphical menu](#graphical-menu) with folders, [box art and game information](#metadata), a screensaver and a list of [recently played games](#recently-played-games).
- A settings menu, also available while a game runs, with a controller test.
- [USB drive mode](#usb-drive-mode): the SD card appears as a USB drive on a computer, so games can be added without removing the card.

**Other**
- PSRAM is detected at boot. With PSRAM a game starts as soon as it is picked; without it the rom is first written to flash. See [PSRAM](#psram).
- Runs standalone, or with [pico-bootLoader](#several-emulators-on-one-board) next to other emulators on the same board.
- An optional 504 MHz overclock on the Fruit Jam and on a Pico 2 or Pico Plus 2 in the `-c2` build, off by default and not advised. See [Overclocking](#overclocking).
- A [PC test harness](#pc-test-harness) that runs the emulator core on Linux, for developers.

See [Known limitations](#known-limitations) for what is not supported.

## Getting started

1. **Flash the firmware.** The possible configurations are listed under [Supported boards](#supported-boards), with the file name for each board. Download the `.uf2` for your board from the [releases page](https://github.com/PicoPlus-devel/pico-genesisPlus/releases/latest). Hold the BOOTSEL button while you connect the board to your computer, then copy the file to the drive that appears.
2. **Prepare an SD card.** Format it as FAT32 (recommended) or exFAT and copy your roms into a `/roms/MD` folder — that is where the menu opens, and it falls back to the root of the card when the folder is not there. Subfolders are fine, the menu lets you browse them. Needless to say, you must own the games you put on the card.
3. **Add box art (optional).** See [Metadata](#metadata).
4. **Insert the card, connect a controller and switch the board on.** Browse the card, pick a game and play. Settings are saved on the card automatically. On a board without PSRAM it takes longer before a game starts, because the rom is written to flash first — see [PSRAM](#psram).

Wiring depends on the board. The hardware is the same as for the NES emulator, so the setup instructions are in the pico-infonesPlus readme:

| Board | Setup instructions |
| ----- | ------------------ |
| Adafruit Fruit Jam, also with the Fruit Jam Touch Deck | [Fruit Jam](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#adafruit-fruit-jam) |
| Pico 2 on a breadboard with Adafruit breakouts, or on the PicoNES PCB | [Adafruit hardware and breadboard](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-with-adafruit-hardware-and-breadboard), [PicoNES PCB](#picones-pcb) |
| Adafruit Metro RP2350 | [Metro RP2350](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#adafruit-metro-rp2350) |
| Pimoroni Pico DV Demo Base | [Pimoroni Pico DV Demo Base](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-for-pimoroni-pico-dv-demo-base) |
| Pimoroni Pico Plus 2, wired the same as the Pico 2 above | [Adafruit hardware and breadboard](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-with-adafruit-hardware-and-breadboard), [PicoNES PCB](#picones-pcb) (needs v2.6 or v2.8 with male headers) |
| PicoNES, PicoNES Mini or PicoNES Micro PCB | [Custom PCBs](#custom-pcbs) |
| Olimex RP2040-PICO-PC with a Pico 2 | [Olimex RP2040-PICO-PC](#olimex-rp2040-pico-pc) |
| Pico Computer 3 | [Pico Computer 3](#pico-computer-3) |
| PCB for the Waveshare RP2350-PiZero | [PCB with Waveshare RP2350-PiZero](#pcb-with-waveshare-rp2350-pizero) |
| PicoPocket and PicoPocket Royale handhelds | [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale) |



## Supported boards

Everything runs on the RP2350 (Pico 2) with the arm core. RP2040 boards and RISC-V builds are not supported.

Ready-made `.uf2` files for all of these are on the [releases page](https://github.com/PicoPlus-devel/pico-genesisPlus/releases/latest).

| Board | Video output | Build command | Release binary |
| ----- | ------------ | ------------- | -------------- |
| Adafruit [Fruit Jam](https://www.adafruit.com/product/6200) — **recommended** | HSTX, 60 Hz | `./bld.sh -c8` | `picogenesisPlus_AdafruitFruitJam_arm_piousb.uf2` |
| Adafruit [Fruit Jam](https://www.adafruit.com/product/6200) with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) | 320x240 display, see [below](#fruit-jam-touch-deck) | `./bld.sh -c19` | `picogenesisPlus_AdafruitFruitJamTouchDeck_arm_piousb.uf2` |
| Pico 2 or Pimoroni Pico Plus 2 on a breadboard or on the [PicoNES PCB](#picones-pcb), with an [Adafruit DVI breakout](https://www.adafruit.com/product/4984) + microSD breakout | HSTX, 60 Hz | `./bld.sh -c2 -2` | `picogenesisPlus_AdafruitDVISD_pico2_arm.uf2` |
| Same, but with a Pico 2 W — *untested* | HSTX, 60 Hz | `./bld.sh -c2 -2 -w` | `picogenesisPlus_AdafruitDVISD_pico2_w_arm.uf2` |
| Adafruit Metro RP2350 | HSTX, 60 Hz | `./bld.sh -c5` | `picogenesisPlus_AdafruitMetroRP2350_arm.uf2` |
| Murmulator M2 — *untested* | HSTX, 60 Hz | `./bld.sh -c13` | `picogenesisPlus_MurmulatorM2_arm.uf2` |
| [Olimex RP2040-PICO-PC](#olimex-rp2040-pico-pc) with a Pico 2 | HSTX, 60 Hz | `./bld.sh -c15` | `picogenesisPlus_OlimexPicoPC_arm.uf2` |
| [Pico Computer 3](#pico-computer-3) — *untested* | HSTX, 60 Hz | `./bld.sh -c17` | `picogenesisPlus_PicoComputer3_arm.uf2` |
| [PCB for the Waveshare RP2350-PiZero](#pcb-with-waveshare-rp2350-pizero) | HSTX, 60 Hz | `./bld.sh -c18` | `picogenesisPlus_WaveShareRP2350PiZeroLiuPCB_arm_piousb.uf2` |
| [PicoPocket](https://github.com/Megazoids-Hut/PicoPocket) and [PicoPocket Royale](https://github.com/Megazoids-Hut/PicoPocket-Royale) handhelds | 320x240 display, see [below](#picopocket-and-picopocket-royale) | `./bld.sh -c20 -2` | `picogenesisPlus_PicoPocket_arm.uf2` |
| Pimoroni [Pico DV Demo Base](https://shop.pimoroni.com/products/pimoroni-pico-dv-demo-base?variant=39494203998291) | PicoDVI, 77.1 Hz, runs slower | `./bld.sh -c1 -2` | `picogenesisPlus_PimoroniDVI_pico2_arm.uf2` |
| Waveshare RP2350-Zero on the [PicoNES Mini PCB](#picones-mini-pcb) | PicoDVI, 77.1 Hz, runs slower | `./bld.sh -c6 -2` | `picogenesisPlus_WaveShareRP2350ZeroWithPCB_arm.uf2` |
| Waveshare RP2350-USB-A, on its own or on the [PicoNES Micro PCB](#picones-micro-pcb) | PicoDVI, 77.1 Hz, runs slower | `./bld.sh -c9` | `picogenesisPlus_WaveShare2350USBA_arm_piousb.uf2` |
| [Spotpear HDMI board](https://spotpear.com/index/product/detail/id/1207.html) — *untested* | PicoDVI, 77.1 Hz, runs slower | `./bld.sh -c10 -2` | `picogenesisPlus_SpotpearHDMI_pico2_arm.uf2` |
| Murmulator M1 — *untested* | PicoDVI, 77.1 Hz, runs slower | `./bld.sh -c12 -2` | `picogenesisPlus_MurmulatorM1_pico2_arm.uf2` |

Boards marked *untested* build and are released, but have not been tried on real hardware. The Spotpear and Murmulator boards also have no setup section in the table above: wire the Spotpear board according to [its own documentation](https://spotpear.com/index/product/detail/id/1207.html), and for the Murmulator boards see [murmulator.ru](https://murmulator.ru/) and [#150](https://github.com/PicoPlus-devel/pico-infonesPlus/issues/150).

### Fruit Jam Touch Deck

<img src="assets/TouchDeck.jpg" width="400" alt="The Fruit Jam Touch Deck 2.8-inch display (Rev A) on a Fruit Jam">

The [Adafruit Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) is a 320x240 display that plugs onto the Fruit Jam. The picture is shown on the display at its original size, without scaling or scanlines, and there is no HDMI output. Audio is output through the speaker or the headphone jack of the Fruit Jam. The touch screen and the buttons of the Touch Deck are not used. USB controllers connect to the two USB-A ports of the Fruit Jam. The USB-C port of the Fruit Jam appears on a computer as a serial port that carries the emulator's log messages, and in [USB drive mode](#usb-drive-mode) also as a drive.

### PicoPocket and PicoPocket Royale

| PicoPocket | PicoPocket Royale |
|:--|:--|
| <img src="assets/PicoPocket.jpg" height="320" alt="A PicoPocket handheld"> | <img src="assets/PicoPocketRoyale.jpg" height="320" alt="A PicoPocket Royale with the pico-infonesPlus menu on its display"> |
| Photo: [Megazoid](https://github.com/Megazoids-Hut) | Photo: [Gavin Knight](https://github.com/DynaMight1124) |

The [PicoPocket](https://github.com/Megazoids-Hut/PicoPocket) and the [PicoPocket Royale](https://github.com/Megazoids-Hut/PicoPocket-Royale) are handhelds by Megazoid's Hut, built around a Raspberry Pi Pico or Pico 2, with a 320x240 display, a D-pad, four buttons, a speaker and a microSD card slot. The PicoPocket is also described on [Hackster.io](https://www.hackster.io/megazoid/picopocket-cb00f7). Both use the same file, `picogenesisPlus_PicoPocket_arm.uf2`. This emulator needs an RP2350, so it runs only on the Pico 2 versions of the handhelds. The picture is shown on the display at its original size. Sound comes from the speaker, and on the PicoPocket Royale also from the headphone jack; *Volume* in the settings menu, or START + LEFT/RIGHT during a game, sets the level.

- **Buttons:** A, B and X (top left) are Genesis A, B and C, and Y (top right) is Start. X also acts as SELECT for the [in-game shortcuts](#while-a-game-is-running), so X + Y opens the settings menu.
- **Colors:** the display of the PicoPocket (2 inch) needs its colors inverted, the display of the PicoPocket Royale (2.8 inch) does not. Colors are not inverted by default. If the picture looks like a photographic negative, set **Invert Colors** in the settings menu to ON. The choice is stored in `/lcd.txt` on the SD card and applies to every emulator and to [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader). The file can also be written on a computer: the line `INVERT=1` inverts the colors, `INVERT=0` does not.
- **Limits:** the handhelds have no PSRAM and 4 MB of flash. Games are written to flash before they start, games larger than the free flash do not start, and Sega CD discs are not supported.

> [!WARNING]
> **Only HSTX boards deliver proper 60 Hz output and universal monitor compatibility; non‑HSTX (PicoDVI) builds set the refresh rate to 77.1 Hz and may be rejected by some displays.**  
> The high refresh rate on non-HSTX boards is related to the high overclocking of the RP2350.
> This can't be lowered using PicoDVI. See [#4](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/4)
> If you experience problems, try using a **different monitor or TV**.  
> **Games also run slower on these boards**, see [Speed on PicoDVI boards](#speed-on-picodvi-boards).

Support for these handhelds was contributed by Gavin Knight ([DynaMight1124](https://github.com/DynaMight1124)).

### Speed on PicoDVI boards

Boards without HSTX use the PicoDVI driver to put the picture on screen, and making
that picture takes so much of the board's attention that the emulator does not get
enough left over. Games run slower than they should: the action, the music and the
sound all drag a little, and how noticeable it is depends on the game. Everything
else works the same as on any other board.

These are the boards it applies to:

| Board | Build command |
| ----- | ------------- |
| Pimoroni [Pico DV Demo Base](https://shop.pimoroni.com/products/pimoroni-pico-dv-demo-base?variant=39494203998291) | `./bld.sh -c1 -2` |
| Waveshare RP2350-Zero on the [PicoNES Mini PCB](#picones-mini-pcb) | `./bld.sh -c6 -2` |
| Waveshare RP2350-USB-A, on its own or on the [PicoNES Micro PCB](#picones-micro-pcb) | `./bld.sh -c9` |
| [Spotpear HDMI board](https://spotpear.com/index/product/detail/id/1207.html) | `./bld.sh -c10 -2` |
| Murmulator M1 | `./bld.sh -c12 -2` |

For games at full speed you want one of the HSTX boards from the table above: the
Adafruit Fruit Jam, a Pico 2 or Pimoroni Pico Plus 2 with an Adafruit DVI breakout
(also on the PicoNES PCB), the Adafruit Metro RP2350, the Murmulator M2, the Olimex
RP2040-PICO-PC with a Pico 2, the Pico Computer 3 or the PCB for the Waveshare
RP2350-PiZero.

This is not something that can be tuned away. The board is already clocked as high
as it will go, so there is nothing left to hand to the emulator.

### PSRAM

PSRAM is worth having: the rom is loaded straight into it and the game starts the moment you pick it. Without PSRAM the rom is first written to flash, which takes several seconds (though [recently played games](#recently-played-games) can skip that).

**Without PSRAM, be patient after picking a game.** The board restarts and writes the
rom to flash: a few seconds for a small game, considerably longer for a big one. On
boards with HSTX video and on the PicoPocket, a progress bar shows how far it is. On
[PicoDVI boards](#speed-on-picodvi-boards) the screen stays blank until it is done.
There, the LED on the board flashes on and off the whole time, so as long as it keeps
blinking the rom is still being written. Boards with no onboard LED (and a Pico 2 W)
cannot show this. Do not switch the board off or reset it until the game appears.
Games in the [recently played](#recently-played-games) list marked `[READY]` skip the
wait altogether.

It is detected at boot, so no separate binary is needed. You have it on the Fruit Jam, the Metro RP2350 and the Pico Computer 3, on a Murmulator or an RP2350-PiZero with a PSRAM chip fitted, and on a [Pimoroni Pico Plus 2](https://shop.pimoroni.com/products/pimoroni-pico-plus-2?variant=42092668289107) in any build that takes a Pico-shaped board — the breadboard/[PicoNES PCB](#picones-pcb) build (`-c2`), the Pimoroni Pico DV Demo Base (`-c1`) and the Spotpear board (`-c10`).

Roms that are too large for the memory the board has are left out of the list in the menu. Games larger than 8 MB are covered under [Large games](#large-games).

### Large games

Most games are 4 MB or smaller. A few are larger and switch between parts of the cartridge while they run. *Super Street Fighter II* (5 MB) is the only original cartridge of that kind; some newer homebrew games are considerably larger, such as *Demons of Asteborg* (15 MB).

- **Up to 8 MB**, such a game plays like any other on a board with PSRAM, or on a board without PSRAM whose flash has room for it.
- **Larger than 8 MB**, the game does not fit in PSRAM. On a board with HSTX video, PSRAM and 16 MB of flash, such as the Adafruit Fruit Jam or a Pimoroni Pico Plus 2 in the `-c2` build, it runs from flash instead, with the part that does not fit there held in PSRAM. The limit is about 15 MB. Boards that use the PicoDVI driver do not support this.

The first time such a game is started, the console asks before it writes the game to flash. Writing takes about a minute, a progress bar shows how far it is, and the console restarts and starts the game when it is done. Do not switch the board off while it is writing. After that the game starts in a few seconds, until another game of that size is started and takes its place. [pico-snesPlus](https://github.com/PicoPlus-devel/pico-snesPlus) uses the same part of the flash for its largest games, so starting one of those replaces it as well.

### Olimex RP2040-PICO-PC

The [Olimex RP2040-PICO-PC](https://www.olimex.com/Products/MicroPython/PICO/RP2040-PICO-PC/) is a carrier board for a Raspberry Pi Pico with an HDMI connector, a microSD card slot, a USB-A port and an audio jack. Fitted with a Raspberry Pi Pico 2, it runs the `-c15` build.

- **Video:** HSTX, 60 Hz, on the HDMI connector.
- **Sound:** through HDMI and the audio jack at the same time. *Volume* in the settings menu, or START + LEFT/RIGHT during a game, sets the level of the audio jack.
- **Controllers:** USB controllers and a USB keyboard on the USB-A port. A NES or SNES controller can be connected to the UEXT connector: clock on GPIO 5, latch on GPIO 9 and data on GPIO 20. There is no second controller port and no Wii Classic controller support.
- **PSRAM:** a Pico 2 has none, so a game is written to flash before it starts, see [PSRAM](#psram). The last 260 KB of flash are reserved on this board and never used for games, so the largest game that fits is 260 KB smaller than with a Pico 2 on other boards.
- **Pico 2 W:** there is no Pico 2 W binary. On a Pico 2 W, GPIO 23, which this build uses to reduce noise on the audio jack, is connected to the wireless chip.

Support for this board was contributed by [DnCraptor](https://github.com/DnCraptor).

### Pico Computer 3

The [Pico Computer 3](https://github.com/UKTailwind/Pico-Computer-3) (PC3) is an RP2350B computer board with an HDMI connector, a microSD card slot, 8 MB PSRAM, a USB hub and an audio jack. It runs the `-c17` build.

> [!NOTE]
> Support for this board is new and has not been tested with this emulator yet. The pin assignment and other details below may change in a future release.

- **Video:** HSTX, 60 Hz, on the HDMI connector.
- **Sound:** through HDMI, or through the audio jack with *External Audio* in the settings menu.
- **Controllers:** USB controllers and a USB keyboard on the USB-A ports. Up to two NES or SNES controllers on the external I/O header H4:

  | | Clock | Latch | Data |
  |:--|:--|:--|:--|
  | Port 1 | GPIO 4 | GPIO 5 | GPIO 6 |
  | Port 2 | GPIO 4 | GPIO 5 | GPIO 7 |

  Both ports share the clock and latch lines.

  A SNES Classic or Wii Classic Pro controller connects to I2C0: SDA on GPIO 20 and SCL on GPIO 21.
- **PSRAM:** fitted on the board. Games are loaded from the SD card into PSRAM.
- **LED:** the heartbeat LED on GPIO 25 is used when jumper H5 is set to 1-2.

Support for this board was contributed by [javavi](https://github.com/javavi).

### PCB with Waveshare RP2350-PiZero

This PCB, designed by Liu Szuping ([szuping](https://github.com/szuping)), carries a [Waveshare RP2350-PiZero](https://www.waveshare.com/rp2350-pizero.htm) and adds an HDMI port, an audio jack, NES and SNES controller ports and a socket for an ESP32 module. It runs the `-c18` build.

> [!NOTE]
> The PCB design is not yet available.

The RP2350-PiZero is supported on this PCB, with one known issue: during play, some TVs and monitors lose the picture for a few seconds at a time, while others show it without interruption. This is a limitation of the RP2350-PiZero at 384 MHz, the clock this emulator requires. The HDMI port of the PCB does not avoid it, see also [#7](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/7). Programs that run at 252 MHz are not affected.

- **Video:** HSTX, 60 Hz, on the HDMI port of the PCB. The mini HDMI port of the RP2350-PiZero is not used.
- **Sound:** through HDMI, or through the audio jack with *External Audio* in the settings menu.
- **Controllers:** a USB controller or a USB keyboard on the PIO-USB port of the RP2350-PiZero, and up to two NES or SNES controllers in the controller ports of the PCB.
- **Bluetooth controllers:** with an ESP32 module running [BlueRetro](https://github.com/darthcloud/blueretro) in the socket, Bluetooth controllers are used instead of the controller ports. BlueRetro is set up with its [configuration tool](https://darthcloud.github.io/BlueRetroWebCfg_Beta/). Remove the ESP32 module to use the controller ports.
- **PSRAM:** optional, it has to be soldered onto the RP2350-PiZero. Without it a game is written to flash before it starts, see [PSRAM](#psram). Boards that combine PSRAM with a non-Winbond flash chip need a one-time fix first, see [PSRAM with a non-Winbond flash chip](https://github.com/PicoPlus-devel/pico-infonesPlus#psram-with-a-non-winbond-flash-chip).

See also [PCB with Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero) in the pico-infonesPlus readme.

| <img src="assets/WaveShareRP2350PiZeroLiuPCB_top.jpg" width="380" alt="The PCB seen from above, with the RP2350-PiZero, the ESP32 module, two NES and two SNES controller ports"> | <img src="assets/WaveShareRP2350PiZeroLiuPCB_inuse.jpg" width="380" alt="The PCB in use, with a DualShock 4 controller"> |
|:--:|:--:|
| <img src="assets/WaveShareRP2350PiZeroLiuPCB_side.jpg" width="380" alt="The PCB seen from the side"> | <img src="assets/WaveShareRP2350PiZeroLiuPCB_front.jpg" width="380" alt="The front of the PCB, with its HDMI port below the RP2350-PiZero"> |

### Other build configurations

`bld.sh` has a few more configurations that belong to related projects but are not supported here: `-c3` and `-c4` are RP2040 boards, `-c7` (the Waveshare RP2350-PiZero on its own, with video on its mini HDMI port) is disabled because the picture flickers on it, see [#7](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/7), `-c11` is deprecated, and `-c14` (Adafruit Feather RP2350 with TLV320DAC3100) builds but has no release binary. The RP2350-PiZero is supported on the [PCB for the Waveshare RP2350-PiZero](#pcb-with-waveshare-rp2350-pizero) (`-c18`), with the known issue described there. Run `./bld.sh -h` for the full list of options.

### Several emulators on one board

The binaries above are standalone: one board, one emulator. With [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader) you can instead keep several emulators, and a *Doom* port, on the same board and pick one from an on-screen menu at power-on, without a computer. The bootloader and an SD card archive containing this emulator are on the [pico-bootLoader releases page](https://github.com/PicoPlus-devel/pico-bootLoader/releases).

Started that way, the settings menu gains an extra item, **Return to boot loader**, which takes you back to that boot menu. To build a bootloader version yourself, add `-b` to the build command, for example `./bld.sh -c8 -b`; the `.uf2` ends up in `releases_bl`.

## Custom PCBs

Four community PCB designs turn a supported board and its breakouts into a small console. Nothing changes in the firmware: flash the binary for that configuration. Parts lists, ordering instructions, assembly notes, the pin assignment, the 3D-printed cases and the older design versions are described in the [PCB README](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md). The Gerber files are attached to every [release](https://github.com/PicoPlus-devel/pico-genesisPlus/releases/latest) of this project.

| Design | Picture | Controller ports | Board it carries | Build | Designed by |
| --- | --- | --- | --- | --- | --- |
| [PicoNES v2.6](#picones-pcb) | <img src="https://raw.githubusercontent.com/PicoPlus-devel/pico_shared/main/PCB/images/picones_v2.6_assembled.jpg" width="240" alt="PicoNES v2.6 with a Pimoroni Pico Plus 2"><br><sub>See note</sub> | 2 × NES | Pico 2, Pico 2 W or Pimoroni Pico Plus 2 | `-c2` | [John Edgar Park](https://twitter.com/johnedgarpark) |
| [PicoNES v2.8](#picones-pcb) | <img src="https://raw.githubusercontent.com/PicoPlus-devel/pico_shared/main/PCB/images/picones_v2.8s_assembled.jpg" width="240" alt="PicoNES v2.8 with SNES controller ports"><br><sub>See note</sub> | 2 × SNES | Pico 2, Pico 2 W or Pimoroni Pico Plus 2 | `-c2` | [John Edgar Park](https://twitter.com/johnedgarpark) |
| [PicoNES Mini](#picones-mini-pcb) | <img src="https://github.com/user-attachments/assets/13933b1d-af00-402e-a0a0-8456de4a82da" width="240" alt="PicoNES Mini"> | 2 × NES | Waveshare RP2350-Zero | `-c6` | [Gavin Knight](https://github.com/DynaMight1124) |
| [PicoNES Micro](#picones-micro-pcb) | <img src="https://github.com/user-attachments/assets/59c8a31b-dc3e-47b0-8ffb-89e1eab2a75b" width="240" alt="PicoNES Micro"> | None, USB controller only | Waveshare RP2350-USB-A | `-c9` | [Gavin Knight](https://github.com/DynaMight1124) |

> [!NOTE]
> The PicoNES v2.6 and v2.8 are shown with a Pimoroni Pico Plus 2. A Raspberry Pi Pico 2 or Pico 2 W can also be fitted.

A fifth design, the [PCB for the Waveshare RP2350-PiZero](#pcb-with-waveshare-rp2350-pizero) by Liu Szuping, is supported by the emulator, but the design is not yet available.

> [!NOTE]
> Sellers on AliExpress have copied the PicoNES design and sell ready-made boards. For questions about those, contact the seller.

### PicoNES PCB

The PicoNES PCB carries the microcontroller board, the DVI and microSD breakouts and two controller ports. It comes in two versions, which differ only in the controller ports: **v2.6** with NES controller ports and **v2.8** with SNES controller ports.

A Pico 2 or Pico 2 W can be soldered flat onto the PCB or mounted on male pin headers. A [Pimoroni Pico Plus 2](https://shop.pimoroni.com/products/pimoroni-pico-plus-2?variant=42092668289107) must be mounted on pin headers, because the SP/CE connector on its back prevents it from lying flat. Optional female socket headers, soldered into the PCB, let the board be plugged in and swapped without desoldering.

Controllers on the two GPIO controller ports:

- **v2.8:** original SNES controllers plug in directly.
- **v2.6:** NES controllers plug in directly. A NES controller has no C button; [SELECT stands in for it](#controllers-and-buttons) while a game runs. A SNES controller works as well, but needs a [SNES-to-NES adapter cable you make yourself](https://github.com/PicoPlus-devel/pico-snesPlus/blob/main/snestonescontroller.md), one per port. Ready-made cables exist but are hard to find, and some do not work as expected.

Two controllers give a two-player setup. A USB controller for player 1 and a controller in either port for player 2 works as well.

The parts lists and assembly notes are in the PCB README: [PicoNES v2.6](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md#picones-v26-nes-controller-ports) and [PicoNES v2.8](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md#picones-v28-snes-controller-ports).

| NES controller ports (v2.6) | SNES controller ports (v2.8) |
| --------------------------- | ---------------------------- |
| <img src="https://raw.githubusercontent.com/PicoPlus-devel/pico_shared/main/PCB/images/picones_v2.6_assembled.jpg" width="400" alt="PicoNES v2.6 with NES controller ports"> | <img src="https://raw.githubusercontent.com/PicoPlus-devel/pico_shared/main/PCB/images/picones_v2.8s_assembled.jpg" width="400" alt="PicoNES v2.8 with SNES controller ports"> |

#### Which binary to flash

- Pico 2 **and** Pimoroni Pico Plus 2 — `picogenesisPlus_AdafruitDVISD_pico2_arm.uf2`
- Pico 2 W — `picogenesisPlus_AdafruitDVISD_pico2_w_arm.uf2` (untested on real hardware)

The Pimoroni Pico Plus 2 needs no separate build. The emulator reads the real flash size from the chip at boot and detects PSRAM at runtime, so the same `pico2` image adapts to whichever board is plugged in.

#### What the Pimoroni Pico Plus 2 adds

The Pimoroni Pico Plus 2 brings 8 MB of PSRAM and 16 MB of flash. The PSRAM is what you notice: roms are loaded into it and a game starts the moment you select it, instead of after the several seconds a plain Pico 2 needs to write the rom to its flash. It also lifts the limit on rom size — larger roms that a 4 MB Pico 2 has to leave out of the list will show up and play. See [PSRAM](#psram).

#### 3D printed case

Gavin Knight ([DynaMight1124](https://github.com/DynaMight1124)) designed an NES-like case for the v2.6 PCB: [thingiverse.com/thing:6689537](https://www.thingiverse.com/thing:6689537). It does not fit the v2.8 PCB. Two top covers are available, one with a button that presses the BOOTSEL button for firmware updates and one without. All parts are shown in the [PCB README](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md#3d-printed-case). For questions about the case, please contact the designer on the Thingiverse page.

> [!IMPORTANT]
> If the Pico is mounted with male headers, download the **latest** top cover. Headers raise the Pico, and only the newest cover leaves room for the USB cable — the older ones assume a Pico soldered flat onto the PCB.

| Top cover | Base |
| --------- | ---- |
| <img src="https://github.com/user-attachments/assets/c6205db3-580e-41e9-83e4-66c9534c6519" width="380" alt="Top cover"> | <img src="https://github.com/user-attachments/assets/256bbd1b-b6db-485d-a59c-fd22fd017887" width="380" alt="Base with the PCB fitted"> |

### PicoNES Mini PCB

The PicoNES Mini, by Gavin Knight ([DynaMight1124](https://github.com/DynaMight1124)), is a smaller PCB for a Waveshare RP2350-Zero, with two NES controller ports. It uses cheaper components that are harder to solder, and is recommended only for builders with good soldering skills.

Flash `picogenesisPlus_WaveShareRP2350ZeroWithPCB_arm.uf2`. The design also exists in an RP2040-Zero flavour, which this emulator cannot use — it is RP2350-only.

The parts list and build instructions are in the [Instructables guide, step 1](https://www.instructables.com/PicoNES-RaspberryPi-Pico-Based-NES-Emulator/#step1). See also [PicoNES Mini](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md#picones-mini-waveshare-rp2040-zero--rp2350-zero) in the PCB README. The 3D-printed case is available on [Thingiverse](https://www.thingiverse.com/thing:7041536).

<img src="https://github.com/user-attachments/assets/732384bd-062d-43ca-97cb-a16a39607c41" width="480" alt="PicoNES Mini in its 3D-printed case">

### PicoNES Micro PCB

The PicoNES Micro, by Gavin Knight ([DynaMight1124](https://github.com/DynaMight1124)), is a very small PCB for the Waveshare RP2350-USB-A, for one player with a USB controller. It uses 0603-size SMD components and requires micro-soldering skills.

Flash `picogenesisPlus_WaveShare2350USBA_arm_piousb.uf2`. The game controller plugs into the USB-A port; the USB-C port is for power and for flashing the firmware.

The parts list, build instructions and case are in the [Instructables guide, steps 2 and 3](https://www.instructables.com/PicoNES-RaspberryPi-Pico-Based-NES-Emulator/#step2). See also [PicoNES Micro](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md#picones-micro-waveshare-rp2350-usb-a) in the PCB README.

<img src="https://github.com/user-attachments/assets/1d6051f2-1393-40e1-aad0-e39ffb7717a0" width="480" alt="PicoNES Micro in its 3D-printed case">

## Controllers and buttons

Supported controllers:

- Dual Shock/Dual Sense and PSClassic
- Xbox style controllers (XInput)
- Genesis Mini 1 and 2, and the [Retro-Bit 8 button Arcade Pad with USB](https://www.retro-bit.com/controllers/genesis/#usb)
- NES and SNES controllers on the GPIO port of a PCB or breadboard setup, on the UEXT connector of the [Olimex RP2040-PICO-PC](#olimex-rp2040-pico-pc), on the I/O header of the [Pico Computer 3](#pico-computer-3), or in the controller ports of the [PCB for the Waveshare RP2350-PiZero](#pcb-with-waveshare-rp2350-pizero)
- AliExpress NES and SNES USB controllers
- Fruit Jam and Pico Computer 3: SNES Classic and Wii Classic Pro controllers over I2C. Connect the controller to an [Adafruit Wii Nunchuck Breakout Adapter](https://www.adafruit.com/product/4836).
- PCB for the Waveshare RP2350-PiZero: Bluetooth controllers through an ESP32 module running [BlueRetro](https://github.com/darthcloud/blueretro), see [PCB with Waveshare RP2350-PiZero](#pcb-with-waveshare-rp2350-pizero).
- USB keyboard

### Buttons in the menu

The menus use three buttons, called Button1, Button2 and Button3 throughout this readme:

|     | (S)NES | Genesis | XInput | Dual Shock/Sense |
| --- | ------ | ------- | ------ | ---------------- |
| Button1 | B  |    A    |   A    |    X             |
| Button2 | A  |    B    |   B    |   Circle         |
| Button3 | X (SNES only)  |    C    |   Y    |   Triangle       |
| Select  | select | Mode (C on a 3 button controller) | Select | Select     |

### Buttons in a game

Genesis controllers are used as they are. Every other controller is mapped by the position of its buttons: Genesis A, B and C are the right, left and bottom face buttons, and Genesis X, Y and Z are the left shoulder button, the top face button and the right shoulder button. Most games attack with B and jump with C, so these land on the buttons that do the same in most SNES games. ([#40](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/40))

| Genesis | Genesis Mini 2, Retro-Bit Arcade Pad | SNES, Wii Classic | NES | XInput | Dual Shock/Sense | Keyboard |
| ------- | ------------------------------------ | ----------------- | --- | ------ | ---------------- | -------- |
| A       | A | A | Select | B  | Circle   | Z |
| B       | B | Y | B      | X  | Square   | X |
| C       | C | B | A      | A  | Cross    | C |
| X       | X | L | –      | LB | L1       | Q |
| Y       | Y | X | –      | Y  | Triangle | W |
| Z       | Z | R | –      | RB | R1       | E |
| Start   | Start | Start | Start | Start | Options | S |

X, Y and Z only reach games that use a 6 button pad, see [3 and 6 button games](#3-and-6-button-games). The Genesis Mini 1 has A, B and C only, and the PSClassic controller has no buttons for X and Z. The Mode button is not passed to games; like SELECT on the other controllers, it is used for the [in-game shortcuts](#while-a-game-is-running).

### NES controllers

A NES controller has only two buttons, which play Genesis B and C. **SELECT doubles as the Genesis A button while a game runs.** SELECT keeps all its other jobs, and A is not sent while START is held, so SELECT + START still opens the settings menu.

This applies to the NES controller on the NES/SNES GPIO port and to the AliExpress NES USB controller.

### 3 and 6 button games

The Genesis had two controllers: the original one with three buttons, and a later one with six. Games made for six buttons, such as *Super Street Fighter II*, detect which one is connected. Some older games do not work correctly with a 6 button controller, on the original console as well.

**Genesis pad** in the settings menu selects the controller a game sees:

- **Auto** (default): a 6 button controller for games whose cartridge header says they support one, a 3 button controller for all other games.
- **3 button** or **6 button**: that controller for every game.

Choose **6 button** for a game that supports six buttons without saying so in its header. Some games look for the controller only when they start, so reset the game after changing the setting.

### NES and SNES pads on the GPIO port

The two sockets speak one protocol but the pads send their buttons in a different order, so the port works out for itself which one is plugged in. A NES pad says so on every read, and anything else is taken for a SNES pad — including a SNES pad behind a home-made adapter cable, which works fully from the first button press with no need to wake it up first. Both then get the mapping from the [table above](#buttons-in-a-game). On a SNES pad on this port SELECT also acts as Genesis A, for the reason below.

A NES pad is recognised by grounding the shift register outputs it does not use, which is what an original Nintendo pad does, and most aftermarket ones with it. A clone that leaves them floating cannot be told from a SNES pad, but it plays the same as any other NES pad: SELECT, B and A are Genesis A, B and C. ([#28](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/28), [#34](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/34))

## Menu

Gamepad buttons:
- UP/DOWN: next/previous item in the menu.
- LEFT/RIGHT: next/previous page.
- Button2: open folder, or start the selected game.
- Button1: back to the parent folder.
- START: show [the box art and game information](#metadata).
- Button3: show the list of [recently played games](#recently-played-games).
- SELECT: open the settings menu. Here you can change things like the screen mode, scanlines, the game sound, [frame skip](#frame-skip), [usb drive mode](#usb-drive-mode), the framerate display, the [Genesis pad](#3-and-6-button-games), the [theme](#graphical-menu), the overscan fix for the menus and settings specific to your board. The same menu can be opened while a game is running.

**Overscan fix in menu** is meant for TVs that cut off the edges of the picture: **Rows** leaves the top and bottom text rows of the menus blank, **Rows & columns** also leaves the first and last columns blank. The effect is shown while the setting is changed, and it applies to the menus only, not to the game picture. Changes are saved when the settings are closed, see [Graphical menu](#graphical-menu).

**Controller Test** shows which buttons a controller sends. Hold SELECT + UP for two seconds to leave it.

When using a USB keyboard:
- Cursor keys: up, down, left, right
- Z: back to the parent folder
- X: open folder, or start the selected game
- S: show the box art and game information
- C: show the list of recently played games
- A: acts as the SELECT button

## Graphical menu

![The graphical menu: list of games, game information, settings during a game and splash screen](assets/screenshots/menu.png)

- The list shows the box art and details of the selected game. This requires the [metadata pack](#metadata); without it a QR code with the download link of the pack is shown. With **Box art in list** in the settings menu turned off, the list uses the full width of the screen; START still shows the game information.
- The settings, the screens opened from them and messages open in a panel. During a game, the game remains visible around and through the panel.
- Changed settings are saved when the settings are closed, also when that is done with an entry such as *Quit game*. **UNDO** takes back the changes made since the settings were opened, and **DEFAULT** restores the default values; SELECT goes to these two buttons. A change that restarts the board asks for confirmation first.
- The colors are selected with **Theme** in the settings menu: *Dark*, *Light* or *NES grey*.
- The picture of the splash screen shows a game playing on the television: a title screen and a few seconds of the game, repeated for as long as the splash screen is shown.
- A short tune is played with the splash screen, and the line under the title ends in a firework on its last chord. After that the title changes color. The menu then opens as a circle from the firework. On HDMI and DVI the tune starts 4 seconds after the video signal, because a monitor needs a few seconds before it shows a picture. Any button closes the splash screen and ends the tune. The tune can be turned off with **Startup tune** in the settings menu.
- With **Button clicks** in the settings menu, a short click is heard when a button is pressed in the menu. It is off by default.
- **System info** in the settings menu shows the version, the board the program was built for, a QR code that links to this repository, and the available space and size of the SD card, the flash memory, the internal SRAM and, when it is fitted, PSRAM.

## Frame skip

**Frame Skip** in the settings menu draws two out of every three frames instead of all of
them. The game itself keeps running at full speed — only the picture is refreshed less
often, which is what keeps the action and the sound up to speed. It is switched on by
default.

European (PAL) games run at 50 Hz and so leave more time for each frame. Frame Skip can
usually be switched off for those, which gives a smoother picture without slowing the game
down. Try it and switch it back on if the game starts to drag.

Switching the game sound off in the settings menu switches Frame Skip off as well: without
sound to keep up with, there is room to draw every frame.

## Overclocking

By default the RP2350 is overclocked to 384 MHz on boards with HSTX video and to 324 MHz on
the others. These are the clocks the emulator is developed and tested with.

On HW_CONFIG 2 (Pimoroni Pico Plus 2 or a Pico 2 with Adafruit DVI breakout, also on the
PicoNES PCB), HW_CONFIG 8 (Adafruit Fruit Jam) and HW_CONFIG 19 (Adafruit Fruit Jam with the
Touch Deck), the settings menu has an optional
overclock, **Run CPU at high clock**, that raises the clock to 504 MHz at a core voltage of
1.70 V. It is only offered in the settings menu of the rom browser, not during a game, and
the board restarts to apply it. It is not offered on the other boards.

> [!WARNING]
> **The 504 MHz option is not advised. Leave it off.**
>
> - **It has not been tested with this emulator.** Cartridge games already run at full speed at 384 MHz. Whether it makes Sega CD games run faster has not been measured.
> - **It raises the core voltage and makes the chip run considerably hotter.** Sustained operation at that clock and voltage can overheat, destabilise or permanently damage the RP2350 and the board it is on, and shorten its lifetime.
> - **It can cause instability and crashes**, which is why it is off by default.
>
> The option exists for experimenting only. If you enable it, you do so entirely at your own risk.

## Recently played games

The menu remembers the last 20 games you started, most recent first. Press Button3 in the rom browser to open the list, or pick **Recently played** in the settings menu (SELECT). The settings menu route also works on controllers without a third button, such as a NES pad on the GPIO port.

In the list:
- UP/DOWN: move through the games.
- Button2: start the highlighted game.
- SELECT: remove it from the list.
- START: show box art and game info.
- Button1: back to the rom browser.

Starting a game from the rom browser adds it to the list, or moves it back to the top if it is already there. Picking a game that is no longer on the SD card tells you so and offers SELECT to drop it. The list lives in `/recent_MD.txt` in the root of the card and is plain text, so you can edit or delete it from a PC.

The list is only available from the rom browser, not while a game is running.

On boards without PSRAM, roms are copied into flash before they start. The game whose rom is already in flash is marked `[READY]`: starting it skips the copy and begins in about a second instead of the usual several. Any other game is copied to flash as before. This also applies to starting a game the normal way from the rom browser.

## USB drive mode

The SD card can be handed to a computer as an ordinary USB mass storage device, so games can be added or removed without moving the card to a card reader.

Press **Select** in the ROM browser to open the settings menu, select **USB drive mode**, and connect the board's USB port to a computer. The emulator unmounts the card and it appears on the computer as a removable drive. Copy or delete files, then eject the drive on the computer: the emulator remounts the card and returns to the ROM browser, re-reading the current directory so that added or removed games are listed immediately.

**B** also leaves the screen. If no computer has claimed the drive within twenty seconds, it closes by itself.

Points to note:

- The entry is present only when the settings menu is opened from the ROM browser.
- Eject the drive on the computer before leaving the screen, as with any removable drive.
- Gamepads on the GPIO controller ports, and USB controllers on boards that have a second USB port for them, keep working while the card is mounted.
- A board with only one USB port needs that port for the computer, and is powered through it, so a USB controller cannot be attached at the same time and the cables cannot be exchanged while the emulator is running. Connect the board to the computer first and open the screen with a gamepad on a GPIO controller port. 
- The card must be readable when the screen is opened. A missing or unreadable card is reported instead.
- On the Fruit Jam with the Touch Deck (HW_CONFIG 19), the USB-C port is also the serial port for log messages. Entering and leaving USB drive mode disconnects and reconnects the port for about a second, as the drive is added to it and removed again.


## While a game is running

Gamepad buttons:
- **SELECT + START**, or the Xbox button: open the settings menu. From there you can quit the game and go back to the SD card menu, or change a setting and resume.
- **SELECT + UP**: scanlines on or off.
- **START + Button1**: show or hide the framerate.
- **SELECT + LEFT** (Pimoroni Pico DV Demo Base and Murmulator M1): switch the sound between HDMI and the line-out jack. The choice is remembered.
- **SELECT + DOWN**: show performance figures on the serial console, for a Sega CD game including how busy its two processors are. Handy when reporting a problem, not something you need day to day.
- **START + LEFT / START + RIGHT** (Fruit Jam, Olimex RP2040-PICO-PC and PicoPocket): volume down and up. *Volume* in the settings menu sets it as well; a short tune plays while it is selected.
- **Fruit Jam**:
  - SELECT + RIGHT, or pushbutton 2 on the board: turn the VU meter on or off (the NeoPixel LEDs light up in time with the music).
  - pushbutton 1 on the board: mute the built-in speaker. Sound keeps coming out of the audio jack.
- **NES controllers**: SELECT on its own acts as the Genesis A button, see [above](#nes-controllers). All the SELECT + ... combinations keep working.
- **Genesis Mini controller**: on the 3 button version, press C for SELECT. On the 6 button version and the 8 button Arcade Pad, press MODE.

When using a USB keyboard:
- Cursor keys: up, down, left, right
- A: SELECT
- S: START
- Z, X, C: Genesis A, B, C
- Q, W, E: Genesis X, Y, Z

## Saved games

Cartridges that carried a battery-backed memory chip — *Sonic the Hedgehog 3*, *Sonic & Knuckles*, the *Phantasy Star* and *Shining Force* games, *Story of Thor*, the NHL series and many more — can save, and the save is kept on the SD card. Nothing to switch on: a game that has save memory picks it up when it starts.

The save is written back when you quit the game, when you reset it, and when you open the settings menu with SELECT + START. That last one is what makes it safe to leave through **Enter bootsel mode** or **Return to boot loader** ([bootloader builds only](#several-emulators-on-one-board)), which restart the board there and then. Nothing is written while you are playing, so switching the board off in the middle of a game loses whatever the game has saved since you last opened the menu — open the menu first if you have just saved and want to be sure.

The files live in the `/SAVES` folder on the card, one per game, named after the rom with a `.srm` extension. They are 64 KB and use the same layout as Genesis Plus GX and Kega, so a save can be copied to a PC emulator and back.

Some games — many of the homebrew ones built with SGDK — declare a much larger save memory than they use. On a board with PSRAM those get their memory there, which costs nothing since save memory is only touched when a game loads or stores progress. On a board without PSRAM such a game plays normally but cannot save, and says so on the serial console.

Games with a serial EEPROM instead of a RAM chip are not covered: *Wonder Boy in Monster World*, *NBA Jam*, *Micro Machines 2*, *Mega Man: The Wily Wars*. They play, but cannot save. *Pier Solar* is the exception, on boards with HSTX video and PSRAM: its EEPROM is emulated and saved to a 64 KB `.srm` file in the layout PicoDrive uses.

Sega CD games save to the console's own backup memory instead, see [Sega CD and MD+](#sega-cd-and-md).

## Sega CD and MD+

On a board with HSTX video and PSRAM — the Adafruit Fruit Jam, the Adafruit Metro RP2350 with PSRAM, a Pimoroni Pico Plus 2 in the `-c2` build — the emulator also plays Sega CD (Mega-CD) discs and MD+ games. The disc is read from the SD card while the game runs; everything the Sega CD adds to the console is held in PSRAM. Boards without PSRAM, and builds that use the PicoDVI driver, do not list disc images.

> [!NOTE]
> Some Sega CD games run, others still have bugs and graphical artifacts. Most are too slow to be playable. MD+ games run well.

### Disc images

- **`.cue` with `.bin`**, as one file for the whole disc or one file per track (the Redump layout). A `.cue` may also refer to `.iso` data tracks and `.wav` audio tracks.
- `.chd` images are not supported.
- Audio tracks in MP3 or OGG format are not supported; convert them to WAV.

Keep each game in a folder of its own; the discs of a game on several discs go in the same folder. In a folder that holds a `.cue` file, the menu lists only the disc images and hides the track files, a BIOS file and an MD+ rom next to them. Select the `.cue` file to start the game.

### Games on several discs

Some games come on more than one disc. Keep all discs of such a game in one folder, and either name them the way Redump does, with `(Disc 1)`, `(Disc 2)` and so on in the file name, for example `Night Trap (USA) (Disc 1).cue` and `Night Trap (USA) (Disc 2).cue`, or list them in an `.m3u` playlist: a text file with one disc image per line, in disc order, relative to the playlist's folder. Start the game from disc 1, or from the playlist.

When the game asks for another disc, open the settings menu with SELECT + START. While a game on several discs runs, the first entry of the menu is **Change disc**: choose the disc with LEFT and RIGHT and press Button2. The menu closes, the Sega CD reports its lid open for about a second, as when a disc is swapped on the console, and then finds the new disc. Choosing **Reset** in the same entry resets the game instead.

A game that opens the disc tray itself, which the model 1 Sega CD can do, gets the next disc of the set automatically, and finds it when it closes the tray again.

### BIOS

A Sega CD needs its BIOS, which is not included. Copy one or more BIOS files to a folder named `bios` at the root of the SD card; the menu hides that folder. A BIOS file is 128 KB and usually has a `.md` or `.bin` extension; the file name does not matter, the emulator identifies each file by its contents.

When a disc is started, the emulator uses the BIOS that matches the region of the disc: a Sega CD BIOS for an American disc, a European Mega-CD BIOS for a European disc, a Japanese Mega-CD BIOS for a Japanese disc. With several matching files it prefers a known original dump, and among those the Sega CD 2 / Mega-CD 2 versions. A BIOS placed in the game's own folder is used before the ones in `/bios`. When no BIOS matches the disc's region, another one is tried; only region-free modified BIOS files accept a disc from another region. The BIOS region also sets the console region, so a European disc runs at 50 Hz.

### Backup memory

The Sega CD's internal backup memory holds the saved games of all Sega CD games together, as on the console. It is kept in the `/SAVES` folder as `scd_U.brm`, `scd_E.brm` or `scd_J.brm`, one per BIOS region. The files are 8 KB and use the same layout as Genesis Plus GX and PicoDrive. As with cartridge saves, the file is written when you quit the game, when you reset it, and when you open the settings menu with SELECT + START.

### MD+ games

MD+ games are cartridge games patched to play CD-quality music through the interface of the MegaSD flash cartridge. They do not need a Sega CD BIOS. Put the patched rom and its disc image in the same folder, and select the disc image. The rom that goes with the disc is the one with the same name, for example `Streets of Rage 2 MD+.md` next to `Streets of Rage 2 MD+.cue`; failing that, the only Mega Drive rom in the folder. A rom too large to share PSRAM with the disc is written to flash first, as described in [Large games](#large-games). The `REM LOOP` and `REM NOLOOP` lines that some MD+ `.cue` files use to set where a track loops are supported.

### Cartridge games with a Sega CD disc

A few cartridge games use a Sega CD when one is attached, such as *Pier Solar and the Great Architects* with its *Enhanced Soundtrack Disc*. Put the rom and the disc image in the same folder, following the MD+ rule above, and select the disc image. When the disc is a Sega CD disc and a BIOS is present, the cartridge starts with the Sega CD attached; without a BIOS it starts as an MD+ game. The BIOS is chosen by the region the cartridge runs in rather than by the disc: a multi-region cartridge such as *Pier Solar* runs as an American game and uses a Sega CD BIOS, whatever region the disc reports.

*Pier Solar* keeps its saved games in a memory chip of its own, which is saved like cartridge save memory, see [Saved games](#saved-games). At 8 MB the rom does not fit in PSRAM beside the disc, so it is written to flash the first time, as described in [Large games](#large-games).

## Metadata

Download the [metadata pack](https://github.com/PicoPlus-devel/pico-genesisPlus/releases/latest/download/GenesisPlusMetadata.zip) and extract its contents to the root of the SD card. It contains box art and game information for many games. The menu shows them for the selected game; press START for the full description. The screensaver shows random box art.

<img src="assets/screenshots/info.png" width="640" alt="Box art, details and the description of Sonic The Hedgehog on the information screen">

Copying the pack with a card reader is much faster than with [USB drive mode](#usb-drive-mode).

Cartridge games are recognized by their contents, so the file name does not matter. [MD+ games](#md-games) are recognized by the name of the disc image: the title of the original game with `MD+` before or after it, for example `Streets of Rage 2 MD+.cue`. Text in parentheses or brackets is ignored. The pack does not contain Sega CD games.

## Known limitations

- **No saves on cartridges with a serial EEPROM**, such as *Wonder Boy in Monster World*, *NBA Jam*, *Micro Machines 2* and *Mega Man: The Wily Wars*; *Pier Solar* is the exception. Ordinary battery-backed cartridges do save, see [Saved games](#saved-games). ([#20](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/20))
- **Roms larger than 8 MB** need a board with HSTX video, PSRAM and 16 MB of flash, and roms larger than about 15 MB do not run at all. See [Large games](#large-games).
- **Region follows the rom header.** A Europe-only rom runs at 50 Hz, everything else at 60 Hz. Multi-region roms (marked `JUE`) run at 60 Hz, as they would on an American console — there is no setting to force 50 Hz. ([#24](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/24))
- **Sound is mono.** Both sound chips are mixed into one channel that goes to the left and the right speaker alike, so a game that puts a sound on one side — the stereo effects in *Sonic* or *Streets of Rage* — plays it in the middle instead. ([#22](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/22))
- **Double-resolution interlace shows every other line.** The two-player mode of *Sonic the Hedgehog 2* draws a picture of 448 lines; only its even lines are shown, so some fine detail, such as parts of the larger lettering, is missing. ([#23](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/23))
- **77.1 Hz on non-HSTX boards**, which not every monitor accepts. See the [warning above](#supported-boards) and [#4](https://github.com/PicoPlus-devel/pico-genesisPlus/issues/4).
- **Games run slower on PicoDVI boards.** Boards without HSTX cannot keep up with full speed, see [Speed on PicoDVI boards](#speed-on-picodvi-boards).
- **Mega Drive roms and Sega CD discs only.** Files that are neither are refused with a message instead of starting the emulator on whatever the file happens to contain.
- **Sega CD games run too slow.** Some games run, others still have bugs and graphical artifacts. Most are too slow to be playable. MD+ games are not affected. Disc images need a board with HSTX video and PSRAM, and only `.cue`/`.bin` images are supported, not `.chd`. There is no support for the backup RAM cartridge or for CD+G.

## For developers

### Building from source

Clone the repository and run the build command for your board from the [supported boards](#supported-boards) table:

````bash
git clone https://github.com/PicoPlus-devel/pico-genesisPlus.git
cd pico-genesisPlus
git submodule update --init
./bld.sh -c8            # Adafruit Fruit Jam, see the table for other boards
````

The resulting `.uf2` is copied to the `releases` folder. `./bld.sh -h` lists all options, and `./buildAll.sh` builds every configuration that has a release binary.

### Emulator core

The emulator core in `gwenesis/` is a copy of the upstream [Gwenesis](https://github.com/bzhxx/gwenesis) sources with a small set of port changes. Every one of those changes is documented in [gwenesis/PORTING.md](gwenesis/PORTING.md), so the core can be refreshed from upstream later without losing them. The Pico-specific glue (sound engine, memory management, frame loop) lives in `port/`.

### Measuring the cost of cartridge save RAM

The save-RAM check sits in the 68000 read path, which the opcode handlers expand
thousands of times, so it is the one part of the feature that can affect frame
rate. To measure it, build the same board twice and compare the same scene with
SELECT + DOWN (`underruns` must stay 0, and `emu avg` must stay under the frame
period — 16667 us for NTSC, 20000 for PAL):

````bash
./bld.sh -c8                                    # normal build
cmake -S . -B build -DGENESIS_CART_SRAM=0       # flip the switch, keep everything else
cmake --build build -j$(nproc)                  # build without save RAM
````

`GENESIS_CART_SRAM=0` removes the test from the read paths and the bus mapper
entirely; saves do not work in such a build, so it is a measurement tool, not a
configuration. Set it back to 1 (or re-run `./bld.sh`) afterwards.

`GENESIS_ROM_MAPPER=0` does the same for the cartridge bank switching that games
larger than 4 MB need (`port/gwmapper.h`): it restores the previous, direct rom
fetch, and such games do not work in that build.

### PC test harness

`hosttest/` builds the same emulator core as a normal Linux program, which makes it possible to investigate emulation bugs without hardware. It renders frames to PPM files and writes the audio to WAV files, and runs under AddressSanitizer.

````bash
./hosttest/build.sh                                   # build hosttest/gen_host
./hosttest/gen_host <rom.md> 600 60 hosttest/out      # 600 frames, dump every 60th
python3 hosttest/ppm2png.py 'hosttest/out/*.ppm'      # PPM -> PNG
````

This writes `mixed.wav` (the final 44.1 kHz output) plus `ym.wav` and `psg.wav` (the FM and PSG chips separately, at their native rate), which is useful when tracking down a sound problem in one specific chip.

To reproduce bugs that only appear when a game is started after another one, run a warm-up game first; the second game's output must be identical to starting it on its own:

````bash
GEN_FIRST_ROM=roms/sonic.md ./hosttest/gen_host roms/other.md 400 200 hosttest/out
````

Cartridge save memory can be exercised too. `GEN_SRM` names a `.srm` file to load before the run and write after it, in the same format the firmware uses, and `GEN_SRAM_SELFTEST=1` writes a pattern through the 68000 bus and reads it back, which checks detection and mapping without having to drive a game's save screen:

````bash
GEN_SRAM_SELFTEST=1 GEN_SRM=/tmp/s3.srm ./hosttest/gen_host roms/sonic3.md 600 0 hosttest/out
````

Sega CD discs and MD+ games run in the harness as well. Pass the `.cue`, `.chd` or `.m3u` file instead of a rom; a rom next to it is picked up by the firmware's rules, including the Sega CD for a cartridge with a Sega CD disc; `GEN_SCD_DISC="700:2"` changes to disc 2 of the set at frame 700, as the settings menu does; `GEN_SCD_BIOS` names a BIOS file, or `GEN_SCD_BIOS_DIR` a folder to pick one from as the firmware does. Besides `mixed.wav`, a disc run writes `pcm.wav` and `cdda.wav`, the Sega CD's PCM chip and CD audio separately. `GEN_SCD_BRM` names a backup memory file to load and write, `GEN_SCD_STATS=<n>` prints every n frames how busy both processors are, `GEN_SCD_PROFILE=<from>:<to>` shows where their time goes between two frames, and `GEN_PRESS_UP/DOWN/LEFT/RIGHT` hold the d-pad in the same way `GEN_PRESS_START` holds START:

````bash
GEN_SCD_BIOS_DIR=~/roms/MD/BIOS GEN_PRESS_START=400:410 \
  ./hosttest/gen_host "roms/Sonic CD (USA)/Sonic CD (USA).cue" 1500 100 hosttest/out
````

`GEN_OP_HIST=<file>` counts the instructions each 68000 executes, by opcode, and writes the counts to `<file>.main` and `<file>.sub`; `GEN_OP_HIST_FRAMES=<from>:<to>` limits the count to those frames. `hosttest/ophist.py` lists the opcode handlers by their share of the count.

Test roms placed in `hosttest/roms/` are ignored by git.

## Credits

### Emulator core

- [Gwenesis](https://github.com/bzhxx/gwenesis) by **bzhxx** — the Genesis/Mega Drive emulator core this project is built on. `gwenesis/` is a vendored copy of upstream commit `168e466`; every port change is written up in [gwenesis/PORTING.md](gwenesis/PORTING.md).

Gwenesis is itself built out of other people's work:

- **Musashi**, the 68000 emulator, by **Karl Stenerud**, with the modifications **Eke-Eke** made for Genesis Plus GX.
- The **Z80** emulator by **Marat Fayzullin**.
- **YM2612** FM synthesis from MAME by **Jarek Burczynski** and **Tatsuyuki Satoh**, with additional code and fixes by **Eke-Eke** for Genesis Plus GX.
- The **SN76489** PSG by **Maxim**, with the SMS Plus modifications by **Charles MacDonald**.

### Sega CD

- The Sega CD hardware — the gate array between the two processors, the CD drive and its controller, the graphics chip and the PCM sound chip — and the MD+ support come from [PicoDrive](https://github.com/irixxxx/picodrive) by **notaz** and **irixxxx**. `scd/` is a vendored copy of upstream commit `26ecb2b6`; every port change is written up in [scd/PORTING.md](scd/PORTING.md). PicoDrive's CD drive, CD controller and graphics chip emulation are in turn by **Eke-Eke**, from Genesis Plus GX.
- The Sega CD's second 68000 is a second instance of the Musashi core above, the way Genesis Plus GX runs it.
- The disc image code (`.cue` parsing and CHD reading) and the BIOS lookup follow [pico-pcePlus](https://github.com/PicoPlus-devel/pico-pcePlus).
- The *Pier Solar* cartridge hardware (bank switching and copy protection) follows PicoDrive; its SPI EEPROM is **Eke-Eke**'s from Genesis Plus GX, by way of PicoDrive.
- CHD images (not in the release builds): [libchdr](https://github.com/rtissera/libchdr) by **Romain Tisserand** and contributors, with the LZMA SDK by **Igor Pavlov**, [miniz](https://github.com/richgel999/miniz) and [zstd](https://github.com/facebook/zstd).

### Drivers and libraries

- HSTX HDMI/DVI output with audio: [pico_hdmi](https://github.com/fliperama86/pico_hdmi) by [fliperama86](https://github.com/fliperama86), who also helped getting it working here.
- DVI output and utility code: [pico_lib](https://github.com/shuichitakano/pico_lib) by [Shuichi Takano](https://github.com/shuichitakano), whose work much of `pico_shared` — the USB HID and gamepad handling in particular — also comes from. The TMDS encoder in libdvi descends from [PicoDVI](https://github.com/Wren6991/PicoDVI) by **Luke Wren**.
- XInput controllers: [tusb_XInput](https://github.com/Ryzee119/tusb_XInput) by [Ryzee119](https://github.com/Ryzee119).
- SD card: [pico_fatfs](https://github.com/elehobica/pico_fatfs) by [elehobica](https://github.com/elehobica), on top of [FatFs](http://elm-chan.org/fsw/ff/) by **ChaN**.
- PSRAM: [PicoPlusPsram](https://github.com/AndrewCapon/PicoPlusPsram) by [AndrewCapon](https://github.com/AndrewCapon), with [lwmem](https://github.com/MaJerle/lwmem) by [Tilen Majerle](https://github.com/MaJerle) as its allocator.
- I2S audio: [pico-extras](https://github.com/raspberrypi/pico-extras) by Raspberry Pi (Trading) Ltd.
- The TLV320DAC3100 codec register script used on the Fruit Jam is adapted from [jepler/fruitjam-doom](https://github.com/jepler/fruitjam-doom).

### Hardware

- The **PicoNES PCB** was designed by **John Edgar Park** ([@johnedgarpark](https://twitter.com/johnedgarpark)).
- The **PicoNES Mini** and **PicoNES Micro** PCBs, and the 3D-printed cases for all of them, were designed by **Gavin Knight** ([DynaMight1124](https://github.com/DynaMight1124)).
- Support for the **Olimex RP2040-PICO-PC**, including sound through its audio jack, was contributed by [DnCraptor](https://github.com/DnCraptor) ([pico_shared #100](https://github.com/PicoPlus-devel/pico_shared/pull/100)).
- Support for the **Pico Computer 3** was contributed by [javavi](https://github.com/javavi).
- The **PCB for the Waveshare RP2350-PiZero** was designed by Liu Szuping ([szuping](https://github.com/szuping)).

### Suggestions

- [szuping](https://github.com/szuping) suggested looking at the PLL configuration of the system clock, which led to the 384 MHz clock setup that keeps the HDMI picture free of dots while the built-in USB port remains available.

### AI assistance

[Anthropic Claude Opus 4.7, Opus 5, Opus 5.5 and Opus 5.6](https://www.anthropic.com/claude/opus) assisted with:

- rebuilding the emulator core from clean upstream Gwenesis sources, and writing up every port change in `gwenesis/PORTING.md`
- the new sound engine: the catch-up timestamps, the resampling, and moving sound generation onto the second core
- cartridge save RAM — `.srm` files on the SD card, claimed on first use with a fallback to PSRAM
- running PAL games at 50 Hz
- the edge-triggered Z80 reset that lets SGDK games boot with sound
- fixing heap corruption and leftover state when one game is started after another
- refusing files that are not Mega Drive roms
- the `hosttest/` PC test harness
- linking the emulator into a pinned slot for [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader)
- cartridge bank switching for games larger than 4 MB, and running games too large for PSRAM from flash
- 6 button controller support and the position-based button layout
- porting the Sega CD, MD+ and *Pier Solar* support from PicoDrive, with the multi-disc handling and the BIOS selection
- the Video Clock Fix setting, and the HDMI clock setup at 384 MHz that replaced it
- interlace mode, for the two-player mode of *Sonic the Hedgehog 2*
- the graphical menu, its splash picture and tune, and the additions to the metadata pack
- general bug fixes, and rewrites of this readme and the changelog
