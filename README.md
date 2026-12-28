# RadarS3

以 ESP32-S3 打造的桌上型雷射掃描雷達。伺服馬達帶動 VL53L0X 雷射測距感測器左右掃描，在 2.8 吋觸控螢幕上即時畫出雷達畫面；發現目標後會自動縮小掃描範圍持續追蹤，目標太近時以燈號與蜂鳴器警示。

| 固定掃描 | 目標追蹤 | 近距離警示 |
|:---:|:---:|:---:|
| ![固定掃描畫面](docs/images/scan.png) | ![追蹤畫面](docs/images/track.png) | ![近距離警示畫面](docs/images/near.png) |

<sub>韌體畫面，由桌機模擬器擷取。</sub>

## 功能特色

- **雷達畫面**：320×240 即時顯示掃描線、目標位置、角度與距離，距離圈為 25／50／75／100 cm
- **自適應追蹤**：先全域搜尋，鎖定後縮小到目標附近掃描，目標消失時自動擴大範圍找回
- **固定掃描**：−60° 到 +60°，每 10° 量測一點，顯示各方向的距離
- **觸控操作**：RUN／STOP／GATE 按鈕，三點校正結果會存入 Flash，重新開機仍有效
- **近距離警示**：目標在 25 cm 以內時亮紅燈並鳴叫（選配硬體）
- **資料記錄**：由序列埠輸出 CSV，附 MATLAB 記錄與繪圖工具
- **感測器保護**：連續三次量測逾時會自動停止馬達並顯示錯誤

## 系統架構

```mermaid
flowchart LR
    TOF["VL53L0X<br/>雷射測距"] -- "I2C" --> MCU["ESP32-S3"]
    TP["XPT2046<br/>觸控"] -- "SPI" --> MCU
    PC["電腦<br/>指令與 CSV 記錄"] <-- "UART 115200" --> MCU
    MCU -- "PWM 50 Hz" --> SERVO["SG90<br/>伺服馬達"]
    MCU -- "SPI" --> LCD["ILI9341<br/>2.8 吋螢幕"]
    MCU -- "GPIO" --> ALERT["LED／蜂鳴器<br/>選配"]
```

### 追蹤流程

每完成一趟掃描，就依有沒有找到目標切換階段：

```mermaid
stateDiagram-v2
    direction LR
    [*] --> SEARCH
    SEARCH --> LOCK: 找到目標
    LOCK --> TRACK: 再次找到
    LOCK --> LOST: 找不到
    TRACK --> LOST: 找不到
    LOST --> TRACK: 找回目標
    LOST --> SEARCH: 兩趟仍找不到
```

| 階段 | 掃描範圍 | 間隔 |
|---|---|---|
| SEARCH | ±60° | 10° |
| LOCK、LOST | 目標中心 ±35° | 5° |
| TRACK | 目標中心 ±20° | 5° |

TRACK 階段只要持續找到目標就會維持不變。相鄰兩點以上的有效讀值才會視為目標，用來排除單點雜訊。目標角度取左右邊界的中點，距離取其中的最小值。

## 硬體

### 材料

| 元件 | 說明 |
|---|---|
| ESP32-S3-DevKitM-1 | 主控制板 |
| VL53L0X 模組 | 雷射測距，支援 3.3V |
| SG90 | 180° 定位型伺服馬達 |
| 2.8 吋 ILI9341 螢幕 | SPI 介面，含 XPT2046 觸控 |
| 穩壓 5V 電源 | 供伺服馬達使用，建議 2A |
| LED ×3、330 Ω 電阻 ×3、有源蜂鳴器模組 | 選配 |

### 接線

| 模組 | 腳位 | ESP32-S3 |
|---|---|---|
| VL53L0X | SDA／SCL | GPIO5／GPIO6 |
| SG90 | 訊號 | GPIO18 |
| ILI9341 | CS／DC／RST | GPIO10／GPIO9／GPIO8 |
| ILI9341、XPT2046 | SCK 與 T_CLK／MOSI 與 T_DIN | GPIO12／GPIO11（共用） |
| XPT2046 | T_CS／T_DO | GPIO16／GPIO13 |
| LED | 綠／黃／紅 | GPIO4／GPIO7／GPIO15 |
| 蜂鳴器 | IN | GPIO17（低電位觸發） |

> [!WARNING]
> SG90 請使用獨立的穩壓 5V 電源，並與 ESP32 共地，不要把外接 5V 接到開發板的 5V、3V3 或 GPIO。第一次上電前請先拆下舵盤。

完整的接線、單件測試與排錯步驟請見[實驗手冊](docs/RadarS3_Guide.html)（下載後用瀏覽器開啟）。

## 快速開始

1. 在 Arduino IDE 安裝 **esp32 by Espressif Systems** 開發板套件（手冊使用 2.0.8），開發板選 **ESP32S3 Dev Module**。
2. 從程式庫管理員安裝：
   - VL53L0X（Pololu）
   - Adafruit ILI9341、Adafruit GFX Library、Adafruit BusIO
   - XPT2046_Touchscreen（Paul Stoffregen）
3. 開啟 `RadarS3/RadarS3.ino` 並上傳。
4. 開啟序列埠監控視窗，設為 115200 baud，看到 `RadarS3 READY 115200` 即可操作。
5. 依序送出 `i`（測距）、`t`（畫面）、`c`（馬達回中），確認各模組正常後，再送 `r` 開始追蹤。

## 操作方式

第一次使用觸控前，先送出 `k` 並依畫面點三個十字完成校正。

| 指令 | 功能 | 指令 | 功能 |
|:---:|---|:---:|---|
| `r` | 自適應追蹤（同 RUN） | `s` | 固定掃描 |
| `0` | 停止（同 STOP） | `d` | 模擬展示，馬達不動作 |
| `g` | 切換偵測距離 80／60／40 cm（同 GATE） | `i` | 連續測距 |
| `c` | 馬達回到 0° | `t` | 螢幕測試 |
| `l`／`h` | 轉到 −30°／+30° | `k` | 觸控校正 |
| `[`／`]` | 轉到 −60°／+60° | `b` | 燈號與蜂鳴器測試 |

## 參數設定

常用參數集中在 `RadarS3/Lab.h` 開頭：

| 參數 | 預設值 | 用途 |
|---|---|---|
| `LEDS`、`BUZZ` | `false` | 有接燈號、蜂鳴器時改為 `true` |
| `BEEP_ON` | `LOW` | 蜂鳴器觸發電位 |
| `PULSE_CENTER` | `1500` | 正前方的脈寬（µs） |
| `US_PER_DEG` | `10` | 每度對應的脈寬（µs） |
| `SIGN` | `1` | 馬達左右相反時改為 `-1` |
| `BASE_MS`、`MS_PER_DEG` | `35`、`3` | 馬達轉動後的穩定等待時間 |
| `AUTO_BOOT` | `'0'` | 改為 `'r'` 可在開機後自動追蹤 |

## 資料記錄

`s`、`r`、`d` 模式每量測一點就輸出一列 CSV：

```text
ms,mode,angle_cmd_deg,raw_mm,pass_end,phase,center_deg,range_mm,gate_mm
```

也可以用 MATLAB 直接記錄並畫圖（先關閉序列埠監控視窗，並把 `COM5` 換成實際的連接埠）：

```matlab
addpath("tools")
RadarLog("COM5", 30, "r")   % 記錄追蹤模式 30 秒
```

## 測試

追蹤演算法不依賴硬體，可以直接在電腦上測試：

```bash
mkdir -p build
g++ -std=c++11 -I. tests/TrackerTest.cpp -o build/tracker_test
./build/tracker_test
```

最後一行顯示 `PASS` 代表通過。

## 專案結構

```text
RadarS3/
├── RadarS3/              Arduino 韌體
│   ├── RadarS3.ino       程式進入點
│   ├── Lab.h             硬體控制、畫面、觸控與指令
│   └── Tracker.h         目標分群與追蹤演算法
├── docs/                 實驗手冊與圖片
├── tests/                追蹤演算法測試
└── tools/                MATLAB 記錄工具
```

## 已知限制

- 一次只追蹤一個目標，靠得太近的物體可能被視為同一個。
- SG90 沒有角度回授，畫面與 CSV 中的角度是命令角度。
- 停止指令要等當次量測結束才會生效，不能當作緊急停止。
- 馬達轉動途中切換指令時，等待時間可能不足，剛切換後的量測角度可能不準。

## 使用的函式庫

[VL53L0X](https://github.com/pololu/vl53l0x-arduino) ·
[Adafruit ILI9341](https://github.com/adafruit/Adafruit_ILI9341) ·
[Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) ·
[XPT2046_Touchscreen](https://github.com/PaulStoffregen/XPT2046_Touchscreen)
