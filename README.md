# picoFace



The picoFace is an inexepensive hardware peripheral for the ZX Spectrum that uses a Raspberry Pi Pico to provide Multiface-style functionality.

![picoFace Pic](./picomenu.jpg)

This repository contains the original proof-of-concept work. It includes the complete hardware design, firmware, and ZX Spectrum source code. The device enables you to:
* **Modify ROM:** Replace the internal ROM with a custom image (optionally making it writable).
* **Manage Snapshots:** Load and save game snapshots directly.
* **Memory Manipulation:** Apply Pokes to loaded games.
* **Remote Control:** Operate the Spectrum remotely via a PC or smartphone, including the ability to transfer snapshots and memory blocks between devices.

**Note:** The [PicoMenu](https://github.com/tukicat/Picomenu) project has since developed an alternative firmware for the same hardware, offering enhanced features and a polished user experience.


For a demonstration of the device in action see this video:

[![picoFace Video](https://img.youtube.com/vi/BUWlcWCz8AM/0.jpg)](https://www.youtube.com/watch?v=BUWlcWCz8AM)


## Related repositories

* The KiCad circuit design is held in https://github.com/brianapps/picoface_kicad
* The Android Studio project for the phone loading application is held in https://github.com/brianapps/picoface_phone
* PicoMenu, an enhanced firmware for the PicoFace, is available at https://github.com/tukicat/Picomenu



## Building the pico firmware

The firmware build relies on the following being installed and on the path:

- [sjasmplus](https://github.com/z00m128/sjasmplus)
- Python 3.x
- Raspberry Pi Pico SDK 
- VSCode and VSCode Pico plugin.

Building is performed by CMake, for example on Linux:

```
mkdir build
cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release ../pico
ninja
```

or on Windows:

```
md build
cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release ../pico
ninja
```

This will create the `picoface.uf2` that can be uploaded to the Pico e.g. using the `picotool`

```
picotool load picoface.uf2 -f
```

## GALasm

The [gal](./gal) folder holds the logic design for the PLDs used by picoface.

The logic is used to multiplex the address lines, perform memory access decoding, and io request decoding for the joystick.

- `GALV22V10.pld` The original logic for the proof of concept design. Two identical GAL22V10s are used and some redudant logic is duplicated.
- `GAL16v8_A.pld` and `GAL16v8_B.pld`. The revised design for the prototype PCB. The logic was reworked to fit onto smaller chips and redudant logic removed.

The `.pld` should be compiled with [GALasm](https://github.com/daveho/GALasm) as follows:

```
galasm <filename.pld>
```

and this produces `.chp`, `.fus`, `.jed` and `.pin` files.

I programmed the chips using a XGecu T48 programmer using the [minipro](https://gitlab.com/DavidGriffith/minipro) programmer.

To program the GAL22V10D use:

```
minipro -p GAL22V10D -w GAL22V10.jed -u
```

And to program the ATF16V8Bs use


```
minipro -p ATF16V8B -w GAL16v8A.jed -u
```

The `-u` flag makes the chip unprotected so you can double check things worked with

`minipro -p GAL22V10D --verify GAL22V10.jed`

There's also a python script [`updatesym.py`](gal/updatesym.py) that updates a custom KiCad part library so that the pin names in KiCad match those specified in the .pld file. This ensures parts placed in the schematic have the correct labels (by using the Pin Helpers -> Net Label command in KiCad) and that they also mapped to the correct pin numbers on the footprint. This eliminates transcribing errors and helps ensure the PCB is designed and routed correctly.

## Code


The picoFace firmware in the Pico can be split into three main parts:
* The memory handler. This uses one core of the Pico to emulate physical memory chips by bit-banging. This core is given priority on the bus fabric to ensure the other core doesn't interrupt it. The timing is critical and incredibly tight, especially when dealing with the extra propagation delays of the multiplexer and the Pico's input stabilizers. It uses a couple of state machines in a single PIO device along with optimized code to communicate with SM FIFOs. I struggled to get the C compiler to do what I wanted because I needed it to optimize certain code paths at the expense of others, but the compiler provided the optimal choice across all paths. In the end, I learned enough ARM M0 to hand-craft the code in assembly.
* General-purpose code. This uses the other core in the Pico to handle all other tasks. Timing is not as critical here, making it much easier to write. The general-purpose code handles tasks such as polling the magic button, reading/writing from flash, SD card handling, responding to CLI requests, and managing interactions from the Spectrum.
* The NMI ROM. The code in the [nmirom](./nmirom) folder provides the picoFace menu handling. It is written in pure Z80 using the sjasmplus assembler. It provides a custom non-maskable interrupt handler at 0x66. The nmirom is automatically built by CMake via a custom command; the output from sjasmplus is converted (using the [asm_to_c_file.py](./pico/asm_to_c_file.py) script) into two files: `nmi.c`, which holds the binary, and `nmi.h`, which contains a selection of symbols. The memory handler pages the NMI ROM in when the interrupt is executed and pages it out when the NMI ROM code exits. The NMI ROM communicates with the Pico by writing to certain memory locations. For example, to list the snapshots on the SD card, we craft Z80 code to write a series of parameters into memory (e.g., what directory to list, the number of entries to read, and where to store the results). The Z80 then spins while waiting for the Pico to respond. In turn, the Pico firmware monitors these memory addresses and acts upon these instructions; when complete, it indicates so by modifying the content of the NMI ROM. The Z80 sees this change, exits its spin loop, and continues. It's a crude remote procedure call scheme, but it works.

The code bears all the signs of proof-of-concept/prototype work. Comprehensive error handling has been abandoned in favour of getting something working. Comments are not 100% up-to-date and redundant code is still present. They are signs of the blind alleys and dead ends followed in this kind of work.

## Scripts

Various Python scripts are included. Several use PySide6/QT and should be cross platform (they have been tested on Linux and Windows).

It is recommend to set up a virtual python environment and install the requirements given in `requirements.txt`. e.g.

on Windows
```
python -m venv env
env\bin\Activate
pip install -r requirements.txt
```

on Linux
```
python3 -m venv env
. env/bin/activate
pip install -r requirements.txt
```

The scripts include:

* `usb.py`. This script handles the command-line interface for the PicoFace. It uses the `pyserial` library to communicate with the Raspberry Pi Pico via the USB port.
* `convertZ80.py`. The PicoFace only supports SNA and uncompressed version 1 Z80 snapshots. This script attempts to convert Z80 snapshots into this format. While the PicoFace can read files using LZ4 frame compression, it turns out that Z80 snapshot compression actually harms the LZ4 compression ratio. It is more efficient to apply LZ4 to an uncompressed snapshot rather than a pre-compressed one (which I believe is also true for Zip/Deflate).
* `drag_drop.py`. A simple PySide6/Qt application that acts as a drop target for Z80 files. Dropping a file from a file explorer onto this window automatically uploads it to the PicoFace.
* `create_snaps_zip.py`. A script to extract snapshots from a popular Spectrum archive and re-zip them into `snap.zip` files for use by other programs like the [phone loader](https://github.com/brianapps/picoface_phone). Bundling all files into a single zip significantly speeds up copying files to another device, as only one large file needs to be moved instead of thousands of tiny files.
* `filemanager.py`. A PySide6/Qt application to help manage the snapshots and ROM images stored on the PicoFace.
![filemanager](./filemanager.png)
* `snap_uploader.py`. Similar to the phone loader, but designed to run on a PC.


## License

picoFace is free software: you can redistribute it and/or modify it under the terms of
the GNU General Public License as published by the Free Software Foundation, either
version 3 of the License, or (at your option) any later version.

picoFace is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; 
without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
See the GNU General Public License for more details.

A copy of the license is provided in the [LICENSE](./LICENSE) file.


## Acknowledgments

The picoface firmware includes the following libraries:

* [pico-littlefs](https://github.com/lurk101/pico-littlefs) by lurk101
* [no-OS-FatFS-SD-SDIO-SPI-RPi-Pico](https://github.com/carlk3/no-OS-FatFS-SD-SDIO-SPI-RPi-Pico) by Carl J Kugler III
* [lz4](https://github.com/lz4/lz4) by Yann Collet.
* [Carton](https://damieng.com/typography/zx-origins/carton/) font by Damien Guard

