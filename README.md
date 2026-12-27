# STM32 Mini Oscilloscope and Waveform Generator

A small oscilloscope and signal generator built on a NUCLEO-F401RE. The board makes a square, sine or triangle wave, measures it with its own ADC, and shows it on an OLED and in a web dashboard.

I came to this from Arduino, so the aim was to understand what libraries usually hide. The peripheral code works directly on registers. The project calls no HAL functions, though it does use ST's CMSIS headers, startup file and linker script.

## What it does

- Samples one analog input using a timer-triggered ADC and DMA
- Triggers on a rising edge (auto or normal) so the trace stays still
- Measures peak-to-peak voltage, mean and frequency on the board
- Generates square, sine and triangle waves using PWM, DMA and an RC filter
- Changes the wave with a push button and the frequency with a potentiometer
- Shows readings on a 128x64 I2C OLED
- Streams captures to a PC with a CRC on every frame
- Accepts settings back from the browser

## How it fits together

```
button, pot -> wave table -> DMA -> PWM (PB0) -> RC filter
                                                     |
                                                     v
              TIM2 -> ADC (PA0) -> DMA -> trigger and measurements
                                             |             |
                                          OLED (I2C)    UART frames
                                                           |
                                              FastAPI <-> Next.js
```

The F401 has no DAC, so the generator fakes one. A table of 256 values sets the PWM duty cycle, and the filter averages the pulses into a smooth voltage.

On the measuring side, DMA fills a 1024-sample circular buffer. It interrupts at the halfway point and at the end, so one half can be processed while the other is being filled.

## Hardware

- NUCLEO-F401RE
- SSD1306 OLED, 128x64, I2C (address 0x3C)
- 10 k potentiometer
- Push button
- 2 resistors and 2 capacitors for the filter (220 ohm with 100 nF, or 1 k with 47 nF)
- Breadboard and jumper wires

### Wiring

| Nucleo pin | Header | Goes to |
|---|---|---|
| PB0 | A3 | Filter input |
| PA0 | A0 | Filter output (scope input) |
| PA1 | A1 | Potentiometer middle pin |
| PA10 | D2 | Button, other side to GND |
| PB8 | D15 | OLED SCL |
| PB9 | D14 | OLED SDA |
| 3V3 | | OLED VCC, one end of the pot |
| GND | | OLED, pot, button, capacitors |

The filter has two identical stages:

```
PB0 --R--+--R--+-- PA0
         C     C
         |     |
        GND   GND
```

**PA0 and PA1 must stay between 0 and 3.3 V.** There is no input protection.

## Running it

### Firmware

1. In STM32CubeIDE: File > Import > Existing Projects into Workspace, and choose `firmware/`.
2. Build and run.

The project is still named `Camera_drybox`, from an idea I dropped. Don't use "Generate Code" on the `.ioc` file. The pins are set up in the drivers, and regenerating can overwrite the source.

### Backend

```bash
cd backend
pip install fastapi "uvicorn[standard]" pyserial numpy
uvicorn server:app --port 8000
```

Set `PORT` in `server.py` to your ST-LINK virtual COM port first. Only one program can open the port, so close any serial terminal.

`scope_viewer.py` is a simpler matplotlib viewer. Set its `PORT` too, and don't run it at the same time as the server. It needs `matplotlib`.

### Dashboard

Needs a recent Node.js (20.9 or later).

```bash
cd frontend
npm install
npm run dev
```

Open http://localhost:3000.

## Using it

- Press the button to move through square, sine and triangle.
- Turn the pot to set the frequency, roughly 20 to 200 Hz.
- Use the dashboard to change sample rate and trigger settings.
- At low frequencies, pick 5k so that a few cycles fit on screen.

The dashboard also has frequency buttons. They hold until the pot is moved. The 2000 Hz button does nothing, because the generator accepts 20 to 1000 Hz.

## Serial protocol

115200 baud, 8N1.

Board to PC, binary:

| Bytes | Field |
|---|---|
| 2 | `AA 55` |
| 1 | Type |
| 1 | Sequence number |
| 2 | Payload length |
| 12 | Sample rate, Vpp, frequency, mean, trigger flag, overruns |
| 1024 | 512 samples, 16 bits each |
| 2 | CRC-16/CCITT-FALSE |

Multi-byte values are little-endian. If the transmit buffer has no room, the frame is dropped so that sampling never waits for the UART.

PC to board, one text line each:

| Command | Meaning |
|---|---|
| `R20000` | Sample rate in Hz (1000 to 100000, must divide 1 MHz) |
| `L1650` | Trigger level in mV |
| `M0` / `M1` | Auto / normal trigger |
| `F500` | Generator frequency in Hz |

## Code layout

| File | Job |
|---|---|
| `systick.c` | 1 ms tick |
| `uart.c`, `ring.h` | Interrupt-driven UART |
| `i2c.c`, `ssd1306.c`, `font5x7.c` | OLED, from the bus up |
| `adc_dma.c` | Timer, ADC and DMA for capture |
| `scope.c` | Trigger and measurements |
| `wavegen.c` | Generator, button and pot |
| `frame.c`, `crc16.h`, `cmd.c` | Protocol |
| `ui.c` | OLED screen |

`adc.c` and `testsig.c`, if present, are earlier experiments that the final program doesn't call.

## Results

- At 20 kSPS the buffer halves arrived 39 times a second, as expected (20000 / 512).
- With a 500 Hz test square wave: 500 Hz and 3300 mV peak-to-peak.
- 298 frames received with no CRC errors and no sequence gaps. The overrun counter stayed at 1.

These were taken before the generator was added. The test signal and the sampling ran from the same clock, so they show the chain works, not that it is accurate. I haven't compared it against a bench instrument.

## Things I ran into

- **OLED full of static.** All the pixel data was landing in one page. Page addressing fixed it.
- **Uneven square wave.** I was toggling the pin in the main loop, which was busy processing. Moving it to a hardware timer fixed it.
- **Redeclaration errors.** Missing include guards.

## Limitations

- One channel, 0 to 3.3 V, no isolation or protection
- You see snapshots, not a continuous stream
- About 117 kSPS at most with the current ADC settings
- Runs from the internal 16 MHz oscillator, uncalibrated
- No SPI and no watchdog yet

## Next

- Run from the PLL at 84 MHz
- Add input protection and an attenuator
- Calibrate against a real oscilloscope
