# Panasonic Let's note CF-SV9 黑苹果 EFI 与 `CflCdClkFix`

[English](README.md) | **简体中文** | [日本語](README_JA.md)

适用于 **松下 Panasonic Let's note CF-SV9**（Comet Lake-U62）的完整日用 **OpenCore 1.0.8** EFI 配置与自研 Lilu 插件 **`CflCdClkFix.kext`**，已于 **macOS Ventura 13.7.8 (22H730)** 完整实测验证。

> **核心亮点**
> - **冷启动 HDMI 60Hz 音视频直出（零花屏 / 零 Pipe Underrun）**：彻底解决松下 UEFI GOP 将 `CDCLK` 锁死在 337.5 MHz 导致的冷启动花屏与掉帧问题，`CflCdClkFix.kext` 在冷启动阶段安全升频至 675 MHz。
> - **原生板载 VGA（D-Sub 15 针）与 CRT 显示器点亮**：根治 `AppleIntelCFLGraphicsFramebuffer` 在板载 Realtek RTD2166 DP→VGA 桥接芯片上误开启 eDP 交替加扰重置（ASR `0xFFFE`）导致的“识别信号却黑屏/电源灯闪烁”顽疾。
> - **S0ix 现代待机 / 深度睡眠**：集成 `S0ixStandby.kext` + `SSDT-DEEPIDLE.aml`，合盖睡死耗电低、秒唤醒。
> - **整机外设高度完善**：Synaptics I2C 圆形轮盘触控板多指手势、O2 Micro SDXC 读卡器、环境光传感器（自动亮度）、千兆有线网口、Wi-Fi 6 / 蓝牙、亮度快捷键，并针对 BIOS 锁死 32 MB DVMT 做了安全显存缓冲配置。

---

## 硬件配置

| 组件 | 规格 |
| :--- | :--- |
| **机型** | Panasonic Let's note CF-SV9 |
| **处理器** | Intel Core i7-10710U（Comet Lake-U62，6 核 12 线程） |
| **核显** | Intel UHD Graphics（`0x9BCA`，仿冒 `0x9BC5`，`AAPL,ig-platform-id = 00009b3e`） |
| **BIOS DVMT** | 硬件锁死 **32 MB**（Intel GFX GOP `9.0.1107`） |
| **内存** | 16 GB LPDDR3-2133（板载） |
| **内屏** | 12.1 英寸 1920×1200 WUXGA 16:10（eDP `FB0`） |
| **视频输出** | HDMI（`FB2`，DDI-C）+ 原生 VGA（板载 Realtek RTD2166 DP 1.2→VGA 桥接，`FB1`，DDI-B） |
| **声卡** | Realtek ALC295（`0x10EC0295`，`AppleALC` `alcid=13`）+ Intel SST/cAVS 数字麦克风 |
| **无线 / 蓝牙** | Intel Wi-Fi 6 AX201 + 蓝牙 |
| **有线网卡** | Intel I219-LM 千兆以太网 |
| **读卡器** | O2 Micro FuJin2 SDXC（`1217:8520`，仿冒 `pci14e4,16bc`） |
| **触控板** | Synaptics I2C 圆形滚轮触控板（`TPD0`） |
| **USB-C / 雷电 3** | Intel JHL7340 Titan Ridge 2C（`8086:15e7/15e8/15e9`） |
| **机型 / 系统** | `MacBookPro16,1` · macOS Ventura 13.7.8 (22H730) · OpenCore 1.0.8 |

---

## 驱动与功能状态

| 功能项 | 状态 | 说明 |
| :--- | :---: | :--- |
| **核显硬件加速（QE/CI）** | ✅ | 完整 Metal 加速；针对 32 MB 锁定 DVMT 配置了 `stolenmem=19MB`、`fbmem=9MB` |
| **内屏显示与背光调节** | ✅ | 原生 1920×1200，平滑亮度调节 + `Fn` 亮度快捷键 + 环境光自动亮度（`ALSD`） |
| **HDMI 音视频输出（冷启动）** | ✅ | `CflCdClkFix.kext` 将 `CDCLK` 从 337.5 MHz 升至 675 MHz，冷启动 60Hz 零 Underrun |
| **板载原生 VGA（支持 CRT）** | ✅ | 经 Samsung SyncMaster CRT 实机验证点亮，得益于 `CflCdClkFix.kext` 外部 DP ASR 修复 |
| **音频（扬声器 / 3.5mm / HDMI）** | ✅ | `AppleALC`（`alcid=13`）；3.5mm 二合一接口耳机与外接麦克风均正常 |
| **内置麦克风（Intel SST DMIC）** | ❌ | 硬件直连 Intel cAVS/SST（`8086:02C8` / `IntcDMic`），macOS 无驱动；请使用 3.5mm 耳机麦、USB 或蓝牙麦克风 |
| **Wi-Fi 6 与蓝牙** | ✅ | `AirportItlwm` 2.3.0（Ventura）+ `IntelBluetoothFirmware` / `IntelBTPatcher` / `BlueToolFixup`（Intel 网卡不支持隔空投送 AirDrop） |
| **千兆有线网卡（I219-LM）** | ✅ | `IntelMausi` 1.0.8 |
| **S0ix 深度睡眠与唤醒** | ✅ | `S0ixStandby` 0.6.11 + `SSDT-DEEPIDLE.aml` + `SSDT-GPRW.aml`（屏蔽 `GPE 0x6D` / `XHC`/`XDCI` 即时唤醒）+ `-s0ixd3 -s0ixlans0ix -s0ixhdapm -s0ixwifipm` |
| **电池电量与 CPU 变频** | ✅ | `ECEnabler` + `SMCBatteryManager` + `SSDT-PLUG` 原生 XCPM |
| **键盘与圆形触控板** | ✅ | `VoodooPS2Controller` + `VoodooI2C` + `VoodooRMI`（支持多指手势） |
| **O2 Micro SDXC 读卡器** | ✅ | `SSDT-O2SD.aml` 冷启动初始化 + `CtlnaSDXC` 1.9.0 |
| **Type-C USB 3.1 与 PD 充电** | ✅ | 通过 `AppleUSBXHCITR` 正常工作 |
| **雷电 3（PCIe 隧道）** | ⚠️ | 为防止 D3 卡死并确保 S0ix 深度睡眠，已在 `Kernel -> Block` 主动屏蔽 `AppleThunderboltNHI` |
| **光驱 / 4G LTE（视子型号而定）** | ✅ | 带蓝光光驱及 Sierra Wireless EM7430 4G 模块的版本可正常识别使用 |

---

## 技术原理解析：`CflCdClkFix.kext`

源码与独立 `Makefile` 位于 [`CflCdClkFix/`](CflCdClkFix/)。由于 macOS Ventura 将 `AppleIntelCFLGraphicsFramebuffer.kext` 打包在 `SystemKernelExtensions.kc`（而非 `BootKernelExtensions.kc`）中，OpenCore 自带的 `Kernel -> Patch` 无法直接对其打补丁。为此编写了轻量级 Lilu 插件 `CflCdClkFix.kext`，在内核加载时动态注入 **5 处精确补丁**：

### 1. 冷启动 HDMI 花屏 / 60Hz Pipe B Underrun（`CDCLK` 337.5 → 675 MHz）
- **根因**：松下 UEFI GOP（`9.0.1107`）开机后将 `CDCLK_CTL (0x46000)` 设为 `0x080002a1`（**337.5 MHz**）。`AppleIntelFramebufferController::start()` 冷启动时直接继承 GOP 时钟，而不会调用 `initDisplayEngine()`；又因 `0x3E9B0000` 的 `SupportDynamicCDClk` 为 `0` 且非苹果 TCON 面板无 `fPSR`，导致 `CDCLK` 一直锁死在 337.5 MHz，直到睡醒一次才升频至 675 MHz（`0x0c000544`）。
- **修复（Patch 1–4）**：
  1. `start()`：将目标 `fCDClk` 设为 `0x0c000544`（675 MHz）而非读取 GOP 的 `0x080002a1`。
  2. `paramsFbCompare()`：绕过 `SupportDynamicCDClk == 0` 提前返回，使 `FB0` 触发一次完整的 Complete Modeset（遵循 Intel Gen9.5 BSpec，先关 Pipe A 再升频）。
  3. `EnableClocks()`：绕过 `SupportDynamicCDClk == 0` 检查。
  4. `EnableClocks()`：跳过 `fNeedCDClkUpdate` / `fPSR` 检查，直达苹果原生 `(fCDClk & 0x7FF) > (HW_CDCLK & 0x7FF)` 判断，仅在冷启动时执行一次原生 PCode `cmd=7` 与 `0x46000` 升频。

### 2. 板载 VGA 有信号但黑屏 / CRT 电源灯闪烁（Realtek RTD2166 外部 DP ASR 缺陷）
- **根因**：CF-SV9 机身 VGA 口由板载 **Realtek RTD2166** DP 1.2 → VGA 桥接芯片（`OUI: sivar`）挂在 `FB1`（DDI-B，`busid=04`）实现。RTD2166 汇报了 `DPCD[0x0D] = 0x0B`（eDP 交替加扰重置 ASR bit 0 = `1`），导致 `AppleIntelFramebufferController::LinkTraining()` 盲目将 `ASREnabled` 置为 `1` 并写入 `DPCD[0x10A] = 0x01`，让 RTD2166 切换到了 eDP 专属 `0xFFFE` 加扰种子；然而 Intel Gen9.5 外部 `DP_TP_CTL_B (0x64140)` 硬件并不支持 ASR，仍在发送标准 `0xFFFF` 加扰流，结果链路训练成功、系统识别到显示器，但视频帧全是乱码、显示器持续休眠。
- **修复（Patch 5）**：
  - 修补 `LinkTraining()`，令 `ASREnabled = fPortType & 1`（`3` = 内屏 eDP → `1`；`2` = 外部 DP → `0`），既保留内屏 eDP 的 ASR，又彻底关闭外部 DP/VGA 桥接芯片的错误 ASR。

### 从源码编译 `CflCdClkFix.kext`
仅需安装 macOS 命令行开发工具（`xcode-select --install`）：
```bash
cd CflCdClkFix
make
# 产物路径：CflCdClkFix/build/CflCdClkFix.kext
```

> [!WARNING]
> **系统版本适配与应急开关**
> - `CflCdClkFix.cpp` 中的 5 组字节特征码针对 **macOS Ventura 13.7.8 (22H730)** 的 `AppleIntelCFLGraphicsFramebuffer.kext` 制作；升级其他大/小版本系统时若特征码变化，插件会自动跳过并输出日志（不会强制破坏内存），可能需要重新适配偏移。
> - 若需临时关闭插件，只需在启动参数中加入 **`-nocdclkfix`** 即可安全禁用全部 5 项补丁。
> - 开机后验证生效日志：
>   ```bash
>   /usr/bin/log show --last 5m --predicate 'eventMessage CONTAINS "CflCdClkFix"'
>   ```

---

## 包含的 ACPI SSDT 与 Kext 列表

<details>
<summary><strong>ACPI SSDT（10 个）</strong></summary>

| 文件名 | 作用 |
| :--- | :--- |
| `SSDT-SV9-INIT.aml` | 在根 `_INI` 为 CF-SV9 设置 `STAS=1`（RTC）与 `GPHD=0`（`GPI0 INT34BB`） |
| `SSDT-EC-USBX-LAPTOP.aml` | 仿冒嵌入式控制器（`EC`）与 USBX 供电属性 |
| `SSDT-PMC.aml` | 400 系芯片组原生 NVRAM（PMC）支持 |
| `SSDT-PLUG.aml` | 开启 `PR00` 原生 XCPM 电源管理（`plugin-type=1`） |
| `SSDT-XOSI.aml` | 仿冒 Windows `_OSI`（`OSYS >= 0x07DC`）以启用 I2C 触控板 `TPD0` |
| `SSDT-PNLF.aml` | 在 `_SB.PCI0.GFX0` 下注入背光设备 `PNLF` |
| `SSDT-O2SD.aml` | O2 Micro FuJin2（`1217:8520`）SDXC 读卡器冷启动初始化 |
| `SSDT-DEEPIDLE.aml` | 暴露 `_SB.LPS0` 与 `_GPE.LXEN` 以支持 `S0ixStandby.kext` |
| `SSDT-ALSD.aml` | 在 Darwin 下启用 DSDT 环境光传感器 `ALSD`（`ACPI0008`） |
| `SSDT-GPRW.aml` | 在 Darwin 下屏蔽 `GPE 0x6D`/`0x0D` 睡眠唤醒（根治 `XDCI`/`XHC` 瞬间弹醒，保留开盖与电源键唤醒） |

</details>

<details>
<summary><strong>Kext（22 个顶层驱动）</strong></summary>

- **核心驱动**：`Lilu` 1.7.2、`VirtualSMC` 1.3.8（含 `SMCProcessor`、`SMCSuperIO`、`SMCBatteryManager`、`SMCLightSensor`）、`WhateverGreen` 1.7.1、`CflCdClkFix` 1.1.0
- **音频与存储**：`AppleALC` 1.9.8、`NVMeFix` 1.1.3、`CtlnaSDXC` 1.9.0
- **网络与蓝牙**：`AirportItlwm` 2.3.0、`IntelBluetoothFirmware` 2.4.0、`IntelBTPatcher` 2.4.0、`BlueToolFixup` 2.7.2、`IntelMausi` 1.0.8
- **输入与电源**：`ECEnabler` 1.0.6、`VoodooPS2Controller` 2.3.7、`VoodooI2C` 2.9.1、`VoodooRMI` 1.4.2、`BrightnessKeys` 1.0.3、`S0ixStandby` 0.6.11

</details>

---

## 使用指南

1. **重新生成个人三码（必须！）**
   仓库内 [`EFI/OC/config.plist`](EFI/OC/config.plist) 已清除所有个人隐私信息。使用前请通过 [GenSMBIOS](https://github.com/corpnewt/GenSMBIOS) 生成一套新的 **`MacBookPro16,1`** 三码，并填入 `PlatformInfo -> Generic`：
   - `SystemSerialNumber`（替换 `CHANGE_ME_SERIAL`）
   - `MLB`（替换 `CHANGE_ME_MLB_17_CHARS`）
   - `SystemUUID`（替换 `00000000-0000-0000-0000-000000000000`）
   - `ROM`（将 `112233445566` 替换为本机网卡 MAC 地址或随机 6 字节十六进制值）

2. **BIOS 设置建议**
   - 关闭 **Secure Boot（安全启动）**
   - 关闭 **Fast Boot（快速启动）**（如有）
   - 保持 **UEFI 启动**

3. **重要注意事项**
   - **切勿删除** `DeviceProperties -> PciRoot(0x0)/Pci(0x2,0x0)` 中的 `framebuffer-stolenmem`（`00003001`，19 MB）与 `framebuffer-fbmem`（`00009000`，9 MB）——CF-SV9 BIOS 锁死了 32 MB DVMT，删除后会直接开机五国（Kernel Panic）。
   - **切勿随意取消** `Kernel -> Block` 中对 `com.apple.driver.AppleThunderboltNHI` 的屏蔽，否则会导致安装/休眠卡死或破坏 S0ix 深度睡眠。
   - 升级 OpenCore、驱动或 macOS 小版本前，请务必保留一枚可正常引导的备用 U 盘。

---

## 致谢

- 感谢 [Acidanthera](https://github.com/acidanthera) 团队开发的 OpenCore、Lilu、VirtualSMC、WhateverGreen、AppleALC、NVMeFix、ECEnabler、IntelMausi、BrightnessKeys、VoodooPS2
- 感谢 [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C)、[VoodooRMI](https://github.com/VoodooSMBus/VoodooRMI)、[OpenIntelWireless](https://github.com/OpenIntelWireless) 及黑苹果开源社区开发者

## 开源协议

本项目采用 [MIT License](LICENSE) 开源；`EFI/` 目录下的第三方二进制驱动遵循各自上游项目的开源协议。
