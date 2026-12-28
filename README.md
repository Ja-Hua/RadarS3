# RadarS3：ESP32-S3 雷射掃描追蹤雷達

用 VL53L0X 雷射測距感測器加上 SG90 伺服馬達左右掃描，在 2.8 吋觸控螢幕上畫出雷達畫面，找到目標後自動縮小掃描範圍並持續追蹤，目標太近時以燈號與蜂鳴器警示。

這是學校期末專題。我們用同一份需求規格做出兩個版本，比較兩種和 LLM 協作的開發方式：

- **A 版（`A_LLM`）**：直接把需求交給 LLM 設計並寫程式
- **B 版（`B_MIAT`）**：先用 MIAT 方法論建立 IDEF0 與 GRAFCET 模型，再由 LLM 依模型寫程式

| A 版畫面 | B 版畫面 |
|---|---|
| ![A 版模擬畫面](docs/figures/shot_A_LLM.png) | ![B 版模擬畫面](docs/figures/shot_B_MIAT.png) |

（以上為桌機模擬器輸出）

## 功能

- 固定掃描：−60° 到 +60°，每 10° 一點
- 自適應追蹤：依 SEARCH → LOCK → TRACK → LOST 四個階段調整掃描範圍
- 觸控按鈕 RUN／STOP／GATE，支援三點校正
- 綠、黃、紅燈與蜂鳴器警示（選配）
- 序列埠輸出 CSV，可用 MATLAB 記錄與繪圖

![追蹤階段轉移](docs/figures/A_state.png)

## 硬體與接線

![硬體架構](docs/figures/B_phys.png)

| 元件 | ESP32-S3 腳位 |
|---|---|
| VL53L0X（I2C） | SDA 5、SCL 6 |
| SG90 伺服馬達 | 18 |
| ILI9341 螢幕 | CS 10、DC 9、RST 8、SCK 12、MOSI 11 |
| XPT2046 觸控 | CS 16、MISO 13（SCK、MOSI 與螢幕共用） |
| LED 綠／黃／紅 | 4／7／15 |
| 蜂鳴器 | 17（低電位觸發） |

SG90 要用獨立的穩壓 5V 電源，並與 ESP32 共地。完整接線、校正與排錯步驟見 [`original/RadarS3_Guide.html`](original/RadarS3_Guide.html)（下載後用瀏覽器開啟）。

## 燒錄

1. Arduino IDE 安裝 esp32 開發板套件（手冊使用 2.0.8），開發板選 **ESP32S3 Dev Module**。
2. 安裝函式庫：VL53L0X（Pololu）、Adafruit ILI9341、Adafruit GFX、Adafruit BusIO、XPT2046_Touchscreen。
3. 開啟 `A_LLM/RadarS3/RadarS3.ino` 或 `B_MIAT/RadarS3/RadarS3.ino` 後上傳。
4. 序列埠監控視窗設 115200 baud，看到 `READY` 後即可送指令。

馬達校正參數在各版的 `Config.h`。燈號與蜂鳴器預設關閉，要使用請把 `LEDS`、`BUZZ` 改成 `true`。第一次上機請先拆下舵盤，確認轉動方向與行程。

### 常用指令

| 指令 | 動作 | 指令 | 動作 |
|---|---|---|---|
| `r` | 自適應追蹤 | `0` | 停止 |
| `s` | 固定掃描 | `g` | 切換偵測距離 80／60／40 cm |
| `d` | 模擬展示（馬達不動） | `i` | 連續測距 |
| `c` `l` `h` `[` `]` | 轉到 0／−30／+30／−60／+60 度 | `t` | 測試畫面 |
| `k` | 觸控校正 | `b` | 測試燈號與蜂鳴器 |

## 結果比較

以下都是桌機模擬器的結果，不是實機量測；指標定義見 [`spec/metrics.md`](spec/metrics.md)，原始輸出在 [`results`](results)。

| 指標 | 原始程式 | A 版 | B 版 |
|---|---|---|---|
| 驗收測試（27 項），第一次生成 | — | 26 | 23 |
| 驗收測試（27 項），最終版 | 26 | 27 | 27 |
| 停止延遲最大值，感測器正常 | 54.7 ms | 53.2 ms | 19.2 ms |
| 停止延遲最大值，感測器卡住 | 168.6 ms | 167.6 ms | 0.5 ms |
| 單次 `loop()` 最長時間 | 55.0 ms | 54.7 ms | 8.4 ms |
| 追蹤一趟時間 | 924 ms | 919 ms | 930 ms |
| 共享可變全域變數 | 23 | 15 | 1 |
| 不碰硬體的函式比例 | 39% | 46% | 69% |
| 有效程式行數 | 263 | 540 | 664 |

B 版停止反應較快、模組也較獨立，代價是程式碼較多，第一次生成時未通過的測試也較多。

![停止延遲比較](docs/figures/latency.png)

## B 版設計模型

IDEF0 功能分解：

![IDEF0](docs/figures/IDEF0_1.png)

主控制器 GRAFCET：

![GRAFCET G0](docs/figures/G0.png)

其餘模型定義在 [`B_MIAT/model/model.py`](B_MIAT/model/model.py)。

## 資料夾

| 路徑 | 內容 |
|---|---|
| `A_LLM/` | A 版程式與提示詞 |
| `B_MIAT/` | B 版程式與 IDEF0／GRAFCET 模型 |
| `original/` | 原始程式（比較基準）、實驗手冊、MATLAB 記錄程式 |
| `spec/` | 需求規格、評估指標與修改紀錄 |
| `sim/`、`tests/`、`build.sh` | 桌機模擬器、測試程式與編譯腳本 |
| `results/` | 測試與指標的原始輸出 |

## 執行模擬測試（Linux 或 WSL）

需要 `g++`、`git` 與 Python 3。

```bash
mkdir -p ext out
git clone https://github.com/pololu/vl53l0x-arduino ext/vl53l0x-arduino
git clone https://github.com/adafruit/Adafruit-GFX-Library ext/Adafruit-GFX-Library

bash build.sh B_MIAT tests/acceptance.cpp out/acc && ./out/acc
bash build.sh B_MIAT tests/eval.cpp out/ev && ./out/ev lat && ./out/ev hang && ./out/ev pass
bash build.sh B_MIAT tests/field.cpp out/fld && ./out/fld
python3 B_MIAT/model/model.py
```

把 `B_MIAT` 換成 `A_LLM` 或 `original` 可測其他版本。
