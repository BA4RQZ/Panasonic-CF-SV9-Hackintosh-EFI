# Panasonic Let's note CF-SV9 Hackintosh EFI & `CflCdClkFix`

**English** | [简体中文](README_ZH.md) | [日本語](README_JA.md)

Complete, daily-driver **OpenCore 1.0.8** EFI configuration and custom Lilu plugin **`CflCdClkFix.kext`** for the **Panasonic Let's note CF-SV9** (Comet Lake-U62) running **macOS Ventura 13.7.8 (22H730)**.

> **Highlights**
> - **Cold-boot 60 Hz HDMI video & audio** with zero Pipe Underruns (fixes Panasonic UEFI GOP locking `CDCLK` at 337.5 MHz → upgraded cleanly to 675 MHz on cold boot via `CflCdClkFix.kext`).
> - **Native onboard VGA (D-Sub 15-pin) / CRT output** working out of the box (fixes `AppleIntelCFLGraphicsFramebuffer` erroneously enabling eDP Alternate Scrambler Reset `0xFFFE` on the onboard Realtek RTD2166 DP-to-VGA bridge).
> - **S0ix Modern Standby / Deep Idle** working with `S0ixStandby.kext` + `SSDT-DEEPIDLE.aml`.
> - **Full laptop hardware integration**: Synaptics I2C circular Wheel Pad, O2 Micro SDXC card reader, ambient light sensor (auto-brightness), Gigabit Ethernet, Wi-Fi 6 / Bluetooth, brightness hotkeys, and 32 MB locked-DVMT framebuffer tuning.

---

## Hardware Configuration

| Component | Specification |
| :--- | :--- |
| **Model** | Panasonic Let's note CF-SV9 |
| **CPU** | Intel Core i7-10710U (Comet Lake-U62, 6C/12T) |
| **iGPU** | Intel UHD Graphics (`0x9BCA`, spoofed to `0x9BC5`, `AAPL,ig-platform-id = 00009b3e`) |
| **BIOS DVMT** | Hard-locked at **32 MB** (Intel GFX GOP `9.0.1107`) |
| **Memory** | 16 GB LPDDR3-2133 (onboard) |
| **Display** | 12.1" 1920×1200 WUXGA 16:10 (eDP `FB0`) |
| **External Video** | HDMI (`FB2`, DDI-C) + Onboard VGA via Realtek RTD2166 DP 1.2→VGA (`FB1`, DDI-B) |
| **Audio** | Realtek ALC295 (`0x10EC0295`, `AppleALC` `alcid=13`) + Intel SST/cAVS DMIC |
| **Wi-Fi / BT** | Intel Wi-Fi 6 AX201 + Bluetooth |
| **Ethernet** | Intel I219-LM Gigabit Ethernet |
| **Card Reader** | O2 Micro FuJin2 SDXC (`1217:8520`, spoofed to `pci14e4,16bc`) |
| **Touchpad** | Synaptics I2C Circular Wheel Pad (`TPD0`) |
| **USB-C / TB3** | Intel JHL7340 Titan Ridge 2C (`8086:15e7/15e8/15e9`) |
| **SMBIOS / OS** | `MacBookPro16,1` · macOS Ventura 13.7.8 (22H730) · OpenCore 1.0.8 |

---

## Compatibility Status

| Feature | Status | Notes |
| :--- | :---: | :--- |
| **iGPU Acceleration (QE/CI)** | ✅ | Full Metal acceleration; safe under BIOS-locked 32 MB DVMT (`stolenmem=19MB`, `fbmem=9MB`) |
| **Internal eDP Display & Backlight** | ✅ | Native 1920×1200, smooth brightness control + `Fn` brightness keys + auto-brightness (`ALSD`) |
| **HDMI Video & Audio (Cold Boot)** | ✅ | 60 Hz with 0 Pipe Underruns on cold boot via `CflCdClkFix.kext` (`CDCLK` 337.5 → 675 MHz) |
| **Onboard VGA (D-Sub / CRT)** | ✅ | Verified on CRT monitor (e.g., Samsung SyncMaster) via `CflCdClkFix.kext` external-DP ASR fix |
| **Audio (Speakers / 3.5 mm Jack / HDMI)** | ✅ | `AppleALC` with `alcid=13`; 3.5 mm combo jack headphones & microphone supported |
| **Internal Microphone (Intel SST DMIC)** | ❌ | Hardware-connected to Intel cAVS/SST (`8086:02C8` / `IntcDMic`); unsupported on macOS. Use 3.5 mm jack, USB, or Bluetooth mic |
| **Wi-Fi 6 & Bluetooth** | ✅ | `AirportItlwm` 2.3.0 (Ventura) + `IntelBluetoothFirmware` / `IntelBTPatcher` / `BlueToolFixup` (AirDrop / Continuity unavailable on Intel Wi-Fi) |
| **Gigabit Ethernet (I219-LM)** | ✅ | `IntelMausi` 1.0.8 |
| **S0ix Deep Idle / Sleep & Wake** | ✅ | `S0ixStandby` 0.6.11 + `SSDT-DEEPIDLE.aml` + `SSDT-GPRW.aml` (prevents `GPE 0x6D` / `XHC`/`XDCI` instant wake) + `-s0ixd3 -s0ixlans0ix -s0ixhdapm -s0ixwifipm` |
| **Battery Status & Power Management** | ✅ | `ECEnabler` + `SMCBatteryManager` + `SSDT-PLUG` XCPM |
| **Keyboard & Circular Touchpad** | ✅ | `VoodooPS2Controller` + `VoodooI2C` + `VoodooRMI` (multi-touch gestures supported) |
| **O2 Micro SDXC Card Reader** | ✅ | `SSDT-O2SD.aml` cold-boot init + `CtlnaSDXC` 1.9.0 |
| **USB 3.1 / Type-C Data & PD Charging** | ✅ | Works via `AppleUSBXHCITR` |
| **Thunderbolt 3 PCIe Tunneling** | ⚠️ | `AppleThunderboltNHI` is intentionally blocked in `Kernel -> Block` to prevent D3 hangs and preserve S0ix deep sleep |
| **Optical Drive / 4G LTE (Model-dependent)** | ✅ | Built-in SATA optical/Blu-ray drive & Sierra Wireless EM7430 work on equipped trims |

---

## Technical Deep Dive: `CflCdClkFix.kext`

The source code and standalone `Makefile` live in [`CflCdClkFix/`](CflCdClkFix/). Because `AppleIntelCFLGraphicsFramebuffer.kext` resides in `SystemKernelExtensions.kc` on macOS Ventura (not `BootKernelExtensions.kc`), OpenCore `Kernel -> Patch` cannot patch it directly; `CflCdClkFix.kext` is a lightweight Lilu plugin that applies **5 targeted runtime patches** inside `AppleIntelCFLGraphicsFramebuffer`:

### 1. Cold-Boot HDMI Flicker / 60 Hz Pipe B Underrun (`CDCLK` 337.5 → 675 MHz)
- **Root Cause**: Panasonic's UEFI GOP (`9.0.1107`) boots with `CDCLK_CTL (0x46000) = 0x080002a1` (**337.5 MHz**). During cold boot, `AppleIntelFramebufferController::start()` inherits the GOP clock instead of running `initDisplayEngine()`, and because `SupportDynamicCDClk` is `0` on `0x3E9B0000` (and `fPSR == NULL` on non-Apple TCON panels), `CDCLK` remains stuck at 337.5 MHz until a sleep/wake cycle raises it to 675 MHz (`0x0c000544`).
- **Fix (Patches 1–4)**:
  1. `start()`: sets target `fCDClk = 0x0c000544` (675 MHz) instead of copying GOP `0x080002a1`.
  2. `paramsFbCompare()`: bypasses the `SupportDynamicCDClk == 0` early return so `FB0` performs a single clean Complete Modeset (turning off Pipe A before changing CDCLK per Intel Gen9.5 BSpec).
  3. `EnableClocks()`: bypasses the `SupportDynamicCDClk == 0` guard.
  4. `EnableClocks()`: skips the `fNeedCDClkUpdate` / `fPSR` gates directly to Apple's native `(fCDClk & 0x7FF) > (HW_CDCLK & 0x7FF)` check, executing Apple's own PCode `cmd=7` + `0x46000` upgrade once on cold boot.

### 2. Native VGA No Signal / Blinking CRT LED (Realtek RTD2166 External-DP ASR Bug)
- **Root Cause**: The CF-SV9's physical VGA port is driven by an onboard **Realtek RTD2166** DP 1.2 → VGA converter (`OUI: sivar`) on `FB1` (DDI-B, `busid=04`). RTD2166 advertises `DPCD[0x0D] = 0x0B` (eDP Alternate Scrambler Reset bit 0 = `1`). `AppleIntelFramebufferController::LinkTraining()` blindly sets `ASREnabled = 1` and writes `DPCD[0x10A] = 0x01`, switching RTD2166 to the eDP `0xFFFE` scrambler seed—even though Intel Gen9.5 external `DP_TP_CTL_B (0x64140)` has no hardware ASR support and still transmits standard `0xFFFF` scrambling. Link Training succeeds, macOS detects the display, but every video packet is scrambled garbage and the monitor stays asleep.
- **Fix (Patch 5)**:
  - Patches `LinkTraining()` to compute `ASREnabled = fPortType & 1` (`3` = internal eDP → `1`; `2` = external DP → `0`), preserving ASR on the internal eDP panel while disabling it on external DP / VGA bridges.

### Building `CflCdClkFix.kext` from Source
Requires macOS Xcode Command Line Tools (`xcode-select --install`):
```bash
cd CflCdClkFix
make
# Output: CflCdClkFix/build/CflCdClkFix.kext
```

> [!WARNING]
> **macOS Build Specificity & Safe Rollback**
> - The 5 byte patterns in `CflCdClkFix.cpp` target `AppleIntelCFLGraphicsFramebuffer.kext` from **macOS Ventura 13.7.8 (22H730)**. On other macOS versions, patterns may fail to match safely (logged via `IOLog`) or require updating offsets.
> - Add **`-nocdclkfix`** to `boot-args` at any time to disable all 5 patches without modifying `config.plist` kext entries.
> - Verify after boot:
>   ```bash
>   /usr/bin/log show --last 5m --predicate 'eventMessage CONTAINS "CflCdClkFix"'
>   ```

---

## Included ACPI SSDTs & Kexts

<details>
<summary><strong>ACPI SSDTs (10 files)</strong></summary>

| File | Purpose |
| :--- | :--- |
| `SSDT-SV9-INIT.aml` | Sets `STAS=1` (RTC) and `GPHD=0` (`GPI0 INT34BB`) in root `_INI` for CF-SV9 |
| `SSDT-EC-USBX-LAPTOP.aml` | Fake Embedded Controller (`EC`) and USBX power properties |
| `SSDT-PMC.aml` | PMC NVRAM device for 400-series chipsets |
| `SSDT-PLUG.aml` | Enables native XCPM (`plugin-type=1`) on `PR00` |
| `SSDT-XOSI.aml` | Spoofs Windows `_OSI` (`OSYS >= 0x07DC`) for I2C touchpad (`TPD0`) |
| `SSDT-PNLF.aml` | Backlight control device (`PNLF`) under `_SB.PCI0.GFX0` |
| `SSDT-O2SD.aml` | Cold-boot power/init for O2 Micro FuJin2 (`1217:8520`) SDXC reader |
| `SSDT-DEEPIDLE.aml` | Exposes `_SB.LPS0` and `_GPE.LXEN` for `S0ixStandby.kext` |
| `SSDT-ALSD.aml` | Enables DSDT ambient light sensor (`ACPI0008`) under Darwin |
| `SSDT-GPRW.aml` | Disables `GPE 0x6D`/`0x0D` wake under Darwin (fixes `XDCI`/`XHC` instant wake while preserving lid/power-button wake) |

</details>

<details>
<summary><strong>Kexts (22 top-level bundles)</strong></summary>

- **Core**: `Lilu` 1.7.2, `VirtualSMC` 1.3.8 (`SMCProcessor`, `SMCSuperIO`, `SMCBatteryManager`, `SMCLightSensor`), `WhateverGreen` 1.7.1, `CflCdClkFix` 1.1.0
- **Audio & Storage**: `AppleALC` 1.9.8, `NVMeFix` 1.1.3, `CtlnaSDXC` 1.9.0
- **Networking**: `AirportItlwm` 2.3.0, `IntelBluetoothFirmware` 2.4.0, `IntelBTPatcher` 2.4.0, `BlueToolFixup` 2.7.2, `IntelMausi` 1.0.8
- **Input & Power**: `ECEnabler` 1.0.6, `VoodooPS2Controller` 2.3.7, `VoodooI2C` 2.9.1, `VoodooRMI` 1.4.2, `BrightnessKeys` 1.0.3, `S0ixStandby` 0.6.11

</details>

---

## Installation & Usage

1. **Generate Your Own SMBIOS (Mandatory)**
   All personal identifiers in [`EFI/OC/config.plist`](EFI/OC/config.plist) have been scrubbed. Use [GenSMBIOS](https://github.com/corpnewt/GenSMBIOS) to generate a fresh **`MacBookPro16,1`** identity and replace the placeholder values under `PlatformInfo -> Generic`:
   - `SystemSerialNumber` (`CHANGE_ME_SERIAL`)
   - `MLB` (`CHANGE_ME_MLB_17_CHARS`)
   - `SystemUUID` (`00000000-0000-0000-0000-000000000000`)
   - `ROM` (`112233445566` → your NIC MAC address or a random 6-byte hex value)

2. **BIOS Settings**
   - Disable **Secure Boot**
   - Disable **Fast Boot** (if present)
   - Keep **UEFI Boot** enabled

3. **Important Caveats**
   - **Do NOT remove** `framebuffer-stolenmem` (`00003001`, 19 MB) or `framebuffer-fbmem` (`00009000`, 9 MB) from `DeviceProperties -> PciRoot(0x0)/Pci(0x2,0x0)` — CF-SV9's BIOS locks DVMT Pre-Allocated to 32 MB, and removing these will cause an immediate kernel panic on boot.
   - **Do NOT disable** the `com.apple.driver.AppleThunderboltNHI` block under `Kernel -> Block` unless you intentionally want to test Thunderbolt 3 at the expense of S0ix sleep stability.
   - **Keep a bootable fallback USB** before updating OpenCore, kexts, or macOS point releases.

---

## Credits & Acknowledgments

- [Acidanthera](https://github.com/acidanthera) for OpenCore, Lilu, VirtualSMC, WhateverGreen, AppleALC, NVMeFix, ECEnabler, IntelMausi, BrightnessKeys, and VoodooPS2
- [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C) & [VoodooRMI](https://github.com/VoodooSMBus/VoodooRMI) teams
- [OpenIntelWireless](https://github.com/OpenIntelWireless) for AirportItlwm & IntelBluetoothFirmware
- [CtlnaSDXC](https://github.com/cholonam/Sinetek-rtsx) / [S0ixStandby](https://github.com/hieplpvip) and the Hackintosh community

## License

Licensed under the [MIT License](LICENSE). Third-party binaries inside `EFI/` retain their respective upstream licenses.
