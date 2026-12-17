# espidf_Controller_library

コントローラー用の**ボタン**と**ジョイスティック**の初期設定・読み取りを簡略化するための ESP-IDF コンポーネントライブラリです。

## 構成

```text
.
├── CMakeLists.txt
├── idf_component.yml
├── Button.c           # ボタン入力 (espressif/button ラッパー)
├── Joystick.c         # ジョイスティック入力 (ADC1 oneshot)
├── include/
│   ├── Button.h
│   └── Joystick.h
└── examples/
    └── basic/         # 動作確認用サンプルプロジェクト
```

## 導入方法（`idf_component.yml`）

ルート直下にコンポーネントを配置しているため、`path:` 指定なしで導入できます。`version` にリリース済みの Git タグを指定してバージョンを固定してください（利用可能なバージョンは [Releases](https://github.com/sp-robocon-prj/espidf_Controller_library/releases) を参照）。

```yaml
dependencies:
  espidf_Controller_library:
    git: https://github.com/sp-robocon-prj/espidf_Controller_library.git
    version: "v1.1.0"
```

> `version` を省略した場合はデフォルトブランチ（`main`）の最新が取得されます。バージョンを切り替える際は `version` のタグを変更してビルド（または `idf.py reconfigure`）してください。

---

## ボタンライブラリー (`Button`)

`espressif/button`（`^4.2.3`）をラップし、配列定義だけで複数ボタンの初期化とイベントコールバック登録をまとめて行えるライブラリです。
初期状態でチャタリング対策が含まれています。

### 構造体 (`custom_button_t`)

| メンバ | 型 | 説明 |
| --- | --- | --- |
| `gpio_num` | `gpio_num_t` | 使用する GPIO ピン番号 |
| `button_type` | `button_event_t` | 監視するイベント（例: `BUTTON_PRESS_DOWN`, `BUTTON_PRESS_UP`） |
| `active_level` | `uint8_t` | ボタン押下時の論理レベル（`0`: プルアップ / Low で押下、`1`: High で押下） |
| `cb` | `button_cb_t` | イベント発生時に呼ばれるコールバック関数 |

### API

- `esp_err_t button_init(custom_button_t *btn)`
  単一のボタンを初期化し、コールバックを登録します。
- `esp_err_t buttons_init(custom_button_t *btn, size_t num_buttons)`
  配列で定義した複数ボタンを一括で初期化します。

### 使用例

```c
#include "Button.h"

#define BUTTON_NUM 2

void on_button_event(void *arg, void *btn)
{
    custom_button_t *button = (custom_button_t *)btn;
    if (button->button_type == BUTTON_PRESS_DOWN) {
        // 押下時の処理
    }
}

custom_button_t Buttons[BUTTON_NUM] = {
    { GPIO_NUM_43, BUTTON_PRESS_DOWN, 0, on_button_event },
    { GPIO_NUM_43, BUTTON_PRESS_UP,   0, on_button_event },
};

buttons_init(Buttons, BUTTON_NUM);
```

---

## ジョイスティックライブラリー (`Joystick`)

ESP-IDF の `esp_adc`（oneshot モード / **ADC1 専用**）をラップし、複数軸のジョイスティックを簡単に初期化・読み取りできるライブラリです。

### 主な特徴

- **ADC1 ハンドルの自動共有**：内部の `static` ハンドルを初回のみ生成し、複数チャンネル（4ch 以上でも）でそのまま使い回します。
- **自動ニュートラル計測とデッドゾーン設定**：初期化時に各軸を 10 回読み取った平均値から `center_val` とデッドゾーン（`center_val ± deadzone`、未指定時は `100`）を自動設定します。
- **生値と正規化値（`-100〜100`）の両対応**：純粋な ADC 生値（`val`）に加え、デッドゾーン境界から設定した両端（`adc_min` / `adc_max`、未指定時は `0` / `4095`）までを段差なく滑らかに `-100〜100` へリマップした正規化値（`norm_val`）を取得できます。可動範囲が `0〜4095` に満たないスティックでも軸ごとに範囲を指定可能です。
- **ゲイン適用値の同時算出**：`joystick_read()` / `joysticks_read()` で `norm_val`（1.0倍: `-100〜100`）と同時に、設定した倍率 `gain`（未指定時はデフォルト `0.2`）を掛けた `gain_val`（`-100〜100` にクランプ）も更新されます。軸ごとに倍率を指定でき、使う側で通常・ゲイン適用値をそのまま選択できます。
- **一括初期化・一括読み取り**：ボタンと同様に構造体配列で複数軸をまとめて扱えます。

### 構造体 (`joystick_config_t`)

| メンバ | 型 | 説明 |
| --- | --- | --- |
| `channel` | `adc_channel_t` | 使用する ADC1 チャンネル（例: `ADC1_GPIO3_CHANNEL`）※必須 |
| `deadzone` | `int` | デッドゾーン幅（任意。`0` または未指定時はデフォルト `100`） |
| `adc_min` | `int` | 正規化に使用する ADC 生値の最小値（任意。`0` または未指定時はデフォルト `0`、`0〜4095` の範囲で `adc_min < adc_max`） |
| `adc_max` | `int` | 正規化に使用する ADC 生値の最大値（任意。`0` または未指定時はデフォルト `4095`、`0〜4095` の範囲で `adc_min < adc_max`） |
| `gain` | `float` | `gain_val` 算出時の倍率（任意。`0` または未指定時はデフォルト `0.2`、正の有限値で指定） |
| `center_val` | `int` | 初期化時に 10 回計測した平均のニュートラル中央値（自動設定） |
| `deadzone_min` | `int` | デッドゾーン下限（`center_val - deadzone`、`adc_min` 以上にクランプ、自動設定） |
| `deadzone_max` | `int` | デッドゾーン上限（`center_val + deadzone`、`adc_max` 以下にクランプ、自動設定） |
| `val` | `int` | 最新の ADC 生値（12bit: `0〜4095`、デッドゾーン未適用） |
| `norm_val` | `int` | デッドゾーン適用済みの正規化値（`-100〜100`） |
| `gain_val` | `int` | ゲイン倍率（`gain`）適用済みの正規化値（`-100〜100` にクランプ、デフォルト `0.2` 倍時は `-20〜20`） |
| `adc_handle` | `adc_oneshot_unit_handle_t` | ADC1 ハンドル（自動設定） |

### API

- `esp_err_t joystick_init(joystick_config_t *cfg)`
  単一軸の ADC1 チャンネル設定とニュートラル値・デッドゾーンの初期計測を行います。
- `esp_err_t joysticks_init(joystick_config_t *cfgs, size_t num_channels)`
  複数軸を一括で初期化します。
- `esp_err_t joystick_read_raw(joystick_config_t *cfg)`
  単一軸の純粋な ADC 生値（デッドゾーンなし）を読み取り、`cfg->val` に格納します。
- `esp_err_t joysticks_read_raw(joystick_config_t *cfgs, size_t num_channels)`
  複数軸の純粋な ADC 生値（デッドゾーンなし）を一括で読み取り、各要素の `val` を更新します。
- `esp_err_t joystick_read(joystick_config_t *cfg)`
  単一軸を読み取り、ADC 生値（`cfg->val`）、正規化値（`cfg->norm_val`: `-100〜100`）、およびゲイン倍率適用値（`cfg->gain_val`: `-100〜100` にクランプ）を更新します。
- `esp_err_t joysticks_read(joystick_config_t *cfgs, size_t num_channels)`
  複数軸を一括で読み取り、各要素の `val`、`norm_val`、`gain_val` を更新します。

### 使用例

`enum` で軸に名前を付けておくと、添字の可読性を保ちつつ一括読み取りが使えます。

```c
#include "Joystick.h"

typedef enum {
    JOY_LX,
    JOY_LY,
    JOY_RX,
    JOY_RY,
    JOY_NUM
} joystick_id_t;

joystick_config_t Joysticks[JOY_NUM] = {
    [JOY_LX] = { .channel = ADC1_GPIO3_CHANNEL },                                     // deadzone=100, adc_min=0, adc_max=4095, gain=0.2
    [JOY_LY] = { .channel = ADC1_GPIO4_CHANNEL, .deadzone = 150 },                    // デッドゾーン幅を個別指定
    [JOY_RX] = { .channel = ADC1_GPIO5_CHANNEL, .adc_min = 300, .adc_max = 3800 },    // 実測レンジに合わせて最小・最大を指定
    [JOY_RY] = { .channel = ADC1_GPIO6_CHANNEL, .gain = 0.5f },                       // ゲイン倍率を個別指定 (未指定時は 0.2)
};

// 初期化（起動時はスティックに触れずニュートラル状態にしておくこと）
joysticks_init(Joysticks, JOY_NUM);

// 生値・正規化値(-100〜100)・ゲイン適用値を一括読み取り
joysticks_read(Joysticks, JOY_NUM);
int lx_raw  = Joysticks[JOY_LX].val;
int lx_norm = Joysticks[JOY_LX].norm_val; // 通常 (1.0倍: -100〜100)
int lx_gain = Joysticks[JOY_LX].gain_val; // ゲイン適用 (デフォルト 0.2倍: -20〜20)

// デッドゾーンなしの生値だけ欲しい場合
joysticks_read_raw(Joysticks, JOY_NUM);
int ly_raw  = Joysticks[JOY_LY].val;
```

### 注意事項

- **ADC1 専用**です（Wi-Fi 等との競合を避けるため `ADC_UNIT_1` 固定となっています）。
- `joystick_init` / `joysticks_init` 実行時の入力値がニュートラル基準になるため、初期化時はスティックを倒さないようにしてください。計測されたニュートラル値が `adc_min〜adc_max` の範囲外だった場合、初期化は `ESP_ERR_INVALID_STATE` で失敗します。
- ADC の設定は `ADC_ATTEN_DB_12` / `ADC_BITWIDTH_12`（0〜4095）固定です。`adc_min` / `adc_max` も `0〜4095` の範囲内で指定してください。
