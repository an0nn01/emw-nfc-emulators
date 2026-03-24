# EMV NFC Card Emulator for Flipper Zero

A custom Flipper Zero application for emulating EMV contactless payment cards (Visa, Mastercard, Amex, Maestro).

## ⚠️ DISCLAIMER

**FOR EDUCATIONAL AND RESEARCH PURPOSES ONLY**

This software is provided for educational purposes. Unauthorized use for fraudulent activities is illegal.

## Features

- 🎫 Multiple card type support (Visa, Mastercard, American Express, Maestro)
- 📱 Contactless NFC emulation  
- 🔐 EMV protocol implementation
- 💾 Card profile management
- 🔄 Transaction counter (ATC) support

## Prerequisites

- Flipper Zero device
- USB-C cable
- Computer with development tools
- qFlipper utility

## Installation

### Method 1: Pre-compiled FAP (Easiest)

1. Download `.fap` file from Releases
2. Copy to SD card: `/apps/` folder
3. Restart Flipper Zero
4. Open Apps → EMV NFC Emulator

### Method 2: Build from Source

```bash
git clone https://github.com/flipperdevices/flipperzero-firmware.git
cd flipperzero-firmware
git clone https://github.com/an0nn01/emw-nfc-emulator.git applications_user/emv_nfc
./fbt
```

Then use qFlipper to flash the firmware.

## License

MIT License