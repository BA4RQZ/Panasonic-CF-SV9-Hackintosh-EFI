# Panasonic Let's note CF-SV9 Hackintosh EFI & `CflCdClkFix`

[English](README.md) | [简体中文](README_ZH.md) | **日本語**

**Panasonic Let's note CF-SV9**（Comet Lake-U62）向けの実用 **OpenCore 1.0.8** EFI 構成および独自 Lilu プラグイン **`CflCdClkFix.kext`** です。**macOS Ventura 13.7.8 (22H730)** 上で実機検証済みです。

> **主な特徴**
> - **コールドブートからの HDMI 60Hz 映像・音声出力（Pipe Underrun ゼロ）**：Panasonic UEFI GOP が `CDCLK` を 337.5 MHz に固定してしまう問題による画面チラつきを、`CflCdClkFix.kext` によりコールドブート時に 675 MHz へ安全に引き上げることで根本解決しました。
> - **本体標準 VGA（アナログ RGB / D-Sub 15 ピン）・CRT モニター出力に対応**：オンボードの Realtek RTD2166（DP→VGA ブリッジ）に対して `AppleIntelCFLGraphicsFramebuffer` が誤って eDP 用 Alternate Scrambler Reset（`0xFFFE`）を有効にしてしまい無画面になる不具合を修正しました。
> - **S0ix モダンスタンバイ / ディープアイドル対応**：`S0ixStandby.kext` + `SSDT-DEEPIDLE.aml` により安定したスリープ・復帰を実現。
> - **Let's note 固有ハードウェアを網羅**：Synaptics I2C ホイールパッド（マルチタッチ対応）、O2 Micro SDXC カードリーダー、環境光センサー（自動輝度調整）、有線 LAN、Wi-Fi 6 / Bluetooth、輝度調整キー、および BIOS 固定 32 MB DVMT 向けフレームバッファ最適化を収録。

---

## 検証済みハードウェア構成

| 項目 | 仕様 |
| :--- | :--- |
| **機種** | Panasonic Let's note CF-SV9 |
| **CPU** | Intel Core i7-10710U（Comet Lake-U62、6 コア 12 スレッド） |
| **iGPU** | Intel UHD Graphics（`0x9BCA` → `0x9BC5` スプーフ、`AAPL,ig-platform-id = 00009b3e`） |
| **BIOS DVMT** | **32 MB 固定**（Intel GFX GOP `9.0.1107`） |
| **メモリ** | 16 GB LPDDR3-2133（オンボード） |
| **内蔵液晶** | 12.1 インチ 1920×1200 WUXGA 16:10（eDP `FB0`） |
| **外部映像出力** | HDMI（`FB2`, DDI-C）+ 本体 VGA（Realtek RTD2166 DP 1.2→VGA、`FB1`, DDI-B） |
| **オーディオ** | Realtek ALC295（`0x10EC0295`、`AppleALC` `alcid=13`）+ Intel SST/cAVS DMIC |
| **Wi-Fi / BT** | Intel Wi-Fi 6 AX201 + Bluetooth |
| **有線 LAN** | Intel I219-LM ギガビットイーサネット |
| **SD カードリーダー** | O2 Micro FuJin2 SDXC（`1217:8520`、`pci14e4,16bc` として認識） |
| **タッチパッド** | Synaptics I2C 円形ホイールパッド（`TPD0`） |
| **USB-C / TB3** | Intel JHL7340 Titan Ridge 2C（`8086:15e7/15e8/15e9`） |
| **SMBIOS / OS** | `MacBookPro16,1` · macOS Ventura 13.7.8 (22H730) · OpenCore 1.0.8 |

---

## 動作状況一覧

| 機能 | 状態 | 備考 |
| :--- | :---: | :--- |
| **iGPU ハードウェアアクセラレーション** | ✅ | Metal フル対応；32 MB 固定 DVMT 向けに `stolenmem=19MB` / `fbmem=9MB` を設定済み |
| **内蔵ディスプレイ & 輝度調整** | ✅ | 1920×1200 ネイティブ、`Fn` 輝度キー、環境光センサー自動輝度（`ALSD`）動作 |
| **HDMI 映像・音声（コールドブート）** | ✅ | `CflCdClkFix.kext` により `CDCLK` を 337.5 → 675 MHz に昇圧、60Hz・Underrun ゼロ |
| **本体標準 VGA（CRT 含む）** | ✅ | Samsung SyncMaster CRT で点灯確認済み（`CflCdClkFix.kext` 外部 DP ASR 修正） |
| **音声（スピーカー / 3.5mm / HDMI）** | ✅ | `AppleALC`（`alcid=13`）；3.5mm コンボジャックのヘッドホン・マイクともに動作 |
| **内蔵マイク（Intel SST DMIC）** | ❌ | Intel cAVS/SST（`8086:02C8` / `IntcDMic`）直結のため macOS 非対応。3.5mm / USB / Bluetooth マイクをご利用ください |
| **Wi-Fi 6 & Bluetooth** | ✅ | `AirportItlwm` 2.3.0（Ventura）+ `IntelBluetoothFirmware` / `IntelBTPatcher` / `BlueToolFixup`（Intel 無線のため AirDrop 非対応） |
| **ギガビット有線 LAN（I219-LM）** | ✅ | `IntelMausi` 1.0.8 |
| **S0ix ディープアイドル / スリープ復帰** | ✅ | `S0ixStandby` 0.6.11 + `SSDT-DEEPIDLE.aml` + `SSDT-GPRW.aml`（`GPE 0x6D` / `XHC`/`XDCI` 即時復帰防止）+ `-s0ixd3 -s0ixlans0ix -s0ixhdapm -s0ixwifipm` |
| **バッテリー残量 & 電源管理** | ✅ | `ECEnabler` + `SMCBatteryManager` + `SSDT-PLUG`（XCPM） |
| **キーボード & ホイールパッド** | ✅ | `VoodooPS2Controller` + `VoodooI2C` + `VoodooRMI`（マルチタッチジェスチャー対応） |
| **O2 Micro SDXC カードリーダー** | ✅ | `SSDT-O2SD.aml` 初期化 + `CtlnaSDXC` 1.9.0 |
| **USB-C データ通信 & USB-PD 充電** | ✅ | `AppleUSBXHCITR` 経由で正常動作 |
| **Thunderbolt 3（PCIe トンネリング）** | ⚠️ | D3 ハング防止と S0ix スリープ維持のため、`Kernel -> Block` で `AppleThunderboltNHI` を意図的にブロックしています |
| **光学ドライブ / 4G LTE（搭載モデル）** | ✅ | 内蔵 Blu-ray / DVD ドライブおよび Sierra Wireless EM7430 搭載モデルで動作 |

---

## 技術解説：`CflCdClkFix.kext`

ソースコードとビルド用 `Makefile` は [`CflCdClkFix/`](CflCdClkFix/) に収録しています。macOS Ventura では `AppleIntelCFLGraphicsFramebuffer.kext` が `SystemKernelExtensions.kc` に含まれるため OpenCore の `Kernel -> Patch` ではパッチ適用できません。そこで軽量な Lilu プラグイン `CflCdClkFix.kext` を作成し、起動時に以下 **5 箇所のパッチ** を適用します。

### 1. コールドブート HDMI チラつき / 60Hz Pipe B Underrun の解消（`CDCLK` 337.5 → 675 MHz）
- **原因**：Panasonic UEFI GOP（`9.0.1107`）が `CDCLK_CTL (0x46000) = 0x080002a1`（**337.5 MHz**）のまま OS を起動します。`AppleIntelFramebufferController::start()` はコールドブート時に GOP の設定をそのまま引き継ぎ、`0x3E9B0000` では `SupportDynamicCDClk == 0` かつ非 Apple パネルのため `fPSR == NULL` となり、一度スリープ復帰するまで 675 MHz（`0x0c000544`）へ昇圧されません。
- **対策（Patch 1–4）**：
  1. `start()`：目標値 `fCDClk` を GOP の `0x080002a1` ではなく `0x0c000544`（675 MHz）に設定。
  2. `paramsFbCompare()`：`SupportDynamicCDClk == 0` による早期リターンをバイパスし、`FB0` で安全な Complete Modeset（Intel Gen9.5 BSpec に準拠し Pipe A 停止後にクロック変更）を 1 回だけ実行。
  3. `EnableClocks()`：`SupportDynamicCDClk == 0` ガードをバイパス。
  4. `EnableClocks()`：`fNeedCDClkUpdate` / `fPSR` チェックをスキップして Apple 純正の `(fCDClk & 0x7FF) > (HW_CDCLK & 0x7FF)` 判定へ進み、純正の PCode `cmd=7` + `0x46000` 昇圧をコールドブート時に一度だけ実行。

### 2. 本体 VGA 無画面 / CRT 電源 LED 点滅の解消（Realtek RTD2166 外部 DP ASR 不具合）
- **原因**：CF-SV9 の VGA 端子はオンボード **Realtek RTD2166**（DP 1.2→VGA、`OUI: sivar`、`FB1` / DDI-B / `busid=04`）で駆動されています。RTD2166 が `DPCD[0x0D] = 0x0B`（eDP ASR ビット = `1`）を返すため、`AppleIntelFramebufferController::LinkTraining()` が無条件に `ASREnabled = 1` として `DPCD[0x10A] = 0x01` を書き込み、RTD2166 を eDP 専用の `0xFFFE` スクランブラシードへ切り替えてしまいます。一方 Intel Gen9.5 外部ポートの `DP_TP_CTL_B (0x64140)` にはハードウェア ASR 機能がなく標準の `0xFFFF` を送信し続けるため、リンク訓練は成功して認識されるのに映像が出ない状態になります。
- **対策（Patch 5）**：
  - `LinkTraining()` をパッチし、`ASREnabled = fPortType & 1`（`3` = 内蔵 eDP → `1`、`2` = 外部 DP → `0`）とすることで、内蔵 eDP の ASR を維持しつつ外部 DP / VGA ブリッジでの誤動作を完全に防止します。

### ソースからのビルド手順
macOS Xcode Command Line Tools（`xcode-select --install`）のみでビルドできます：
```bash
cd CflCdClkFix
make
# 出力先: CflCdClkFix/build/CflCdClkFix.kext
```

> [!WARNING]
> **対応バージョンと緊急無効化オプション**
> - `CflCdClkFix.cpp` 内の 5 つのバイトパターンは **macOS Ventura 13.7.8 (22H730)** の `AppleIntelCFLGraphicsFramebuffer.kext` を対象としています。別バージョンではパターンが一致せず適用がスキップされる（または調整が必要になる）場合があります。
> - 起動引数に **`-nocdclkfix`** を追加することで、全 5 パッチを安全に無効化できます。
> - 適用確認コマンド：
>   ```bash
>   /usr/bin/log show --last 5m --predicate 'eventMessage CONTAINS "CflCdClkFix"'
>   ```

---

## 収録 ACPI SSDT & Kext 一覧

<details>
<summary><strong>ACPI SSDT（10 ファイル）</strong></summary>

| ファイル名 | 用途 |
| :--- | :--- |
| `SSDT-SV9-INIT.aml` | ルート `_INI` で CF-SV9 向けに `STAS=1`（RTC）および `GPHD=0`（`GPI0 INT34BB`）を設定 |
| `SSDT-EC-USBX-LAPTOP.aml` | 仮想 EC および USBX 電源プロパティ |
| `SSDT-PMC.aml` | 400 シリーズチップセット向け PMC NVRAM デバイス |
| `SSDT-PLUG.aml` | `PR00` のネイティブ XCPM（`plugin-type=1`）有効化 |
| `SSDT-XOSI.aml` | I2C タッチパッド（`TPD0`）有効化用の Windows `_OSI` スプーフ |
| `SSDT-PNLF.aml` | `_SB.PCI0.GFX0` 配下のバックライトデバイス（`PNLF`） |
| `SSDT-O2SD.aml` | O2 Micro FuJin2（`1217:8520`）SDXC リーダーのコールドブート初期化 |
| `SSDT-DEEPIDLE.aml` | `S0ixStandby.kext` 用に `_SB.LPS0` と `_GPE.LXEN` を公開 |
| `SSDT-ALSD.aml` | Darwin 環境で環境光センサー `ALSD`（`ACPI0008`）を有効化 |
| `SSDT-GPRW.aml` | Darwin 環境で `GPE 0x6D`/`0x0D` からの即時復帰を無効化（`XDCI`/`XHC` 復帰ループ対策；蓋開閉・電源ボタン復帰は維持） |

</details>

<details>
<summary><strong>Kext（22 バンドル）</strong></summary>

- **コア**：`Lilu` 1.7.2、`VirtualSMC` 1.3.8（`SMCProcessor` / `SMCSuperIO` / `SMCBatteryManager` / `SMCLightSensor`）、`WhateverGreen` 1.7.1、`CflCdClkFix` 1.1.0
- **音声・ストレージ**：`AppleALC` 1.9.8、`NVMeFix` 1.1.3、`CtlnaSDXC` 1.9.0
- **ネットワーク**：`AirportItlwm` 2.3.0、`IntelBluetoothFirmware` 2.4.0、`IntelBTPatcher` 2.4.0、`BlueToolFixup` 2.7.2、`IntelMausi` 1.0.8
- **入力・電源管理**：`ECEnabler` 1.0.6、`VoodooPS2Controller` 2.3.7、`VoodooI2C` 2.9.1、`VoodooRMI` 1.4.2、`BrightnessKeys` 1.0.3、`S0ixStandby` 0.6.11

</details>

---

## 導入手順

1. **固有の SMBIOS を生成（必須）**
   [`EFI/OC/config.plist`](EFI/OC/config.plist) 内の個人識別情報はすべてダミー値に置き換えてあります。使用前に [GenSMBIOS](https://github.com/corpnewt/GenSMBIOS) で **`MacBookPro16,1`** のシリアル等を新規生成し、`PlatformInfo -> Generic` を書き換えてください：
   - `SystemSerialNumber`（`CHANGE_ME_SERIAL` を変更）
   - `MLB`（`CHANGE_ME_MLB_17_CHARS` を変更）
   - `SystemUUID`（`00000000-0000-0000-0000-000000000000` を変更）
   - `ROM`（`112233445566` をご自身の MAC アドレスまたは任意の 6 バイト 16 進値に変更）

2. **BIOS 設定**
   - **Secure Boot** を無効化
   - **Fast Boot**（存在する場合）を無効化
   - **UEFI ブート** を有効のまま維持

3. **注意事項**
   - `DeviceProperties -> PciRoot(0x0)/Pci(0x2,0x0)` にある `framebuffer-stolenmem`（`00003001`, 19 MB）および `framebuffer-fbmem`（`00009000`, 9 MB）は **絶対に削除しないでください**。CF-SV9 は BIOS で DVMT が 32 MB に固定されているため、削除すると起動時にカーネルパニックが発生します。
   - `Kernel -> Block` の `com.apple.driver.AppleThunderboltNHI` ブロックを解除すると、起動・スリープ時のハングや S0ix の不具合が発生する恐れがあります。
   - OpenCore や Kext、macOS アップデートを行う際は、必ず動作確認済みの起動用 USB メモリを手元に用意してください。

---

## 謝辞

- [Acidanthera](https://github.com/acidanthera)（OpenCore, Lilu, VirtualSMC, WhateverGreen, AppleALC, NVMeFix, ECEnabler, IntelMausi, BrightnessKeys, VoodooPS2）
- [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C) / [VoodooRMI](https://github.com/VoodooSMBus/VoodooRMI) / [OpenIntelWireless](https://github.com/OpenIntelWireless) および Hackintosh コミュニティの皆様

## ライセンス

本リポジトリは [MIT License](LICENSE) の下で公開されています。`EFI/` 内のサードパーティ製バイナリは各プロジェクトのライセンスに従います。
