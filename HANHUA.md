# USBArmyKnife 中文版（Waveshare ESP32-S3-GEEK）

基于 [i-am-shodan/USBArmyKnife](https://github.com/i-am-shodan/USBArmyKnife) 的汉化改动，只针对
`Waveshare-ESP32-S3-GEEK`（240×135 ST7789）这一个环境。

## 改了什么

### 1. 屏幕可以显示中文了

USBArmyKnife 原本用 LovyanGFX 内置的 `Font0`（6×8 点阵），**不含任何中文字形**，所以你在
DuckyScript 里写 `DISPLAYSTRING 你好` 只会显示乱码/空白。

现在编译时加上 `-D TFT_CJK_FONT`（已写进 GEEK 环境）后，`HardwareTFT::begin()` 会把字体换成
LovyanGFX 自带的 `fonts::efontCN_16`：

- 16px 点阵，覆盖 GB2312 汉字 + ASCII，约 **318 KB** flash
- 走 LovyanGFX 的 U8g2 字体解析，`drawString` / `print` 原生支持 UTF-8
- 不启用该宏的板子完全不受影响（字体数据会被链接器的 `--gc-sections` 丢掉）

### 2. 修掉硬编码的行高

原代码按 `Font0` 的 8px 字高写死了行距：

| 位置 | 原写法 | 现在 |
|---|---|---|
| `src/main.cpp` 启动信息 | `currentLine * 8 * scale` | `currentLine * TFT.getLineHeight()` |
| `src/main.cpp` 值列偏移 | `(strlen(heading)+1) * 6 * scale` | `TFT.measureText(heading) + lineHeight/2` |
| `src/Utilities/Format.cpp` | `10/20/30/50/60 * scale` | 按 `getLineHeight()` 的倍数 |
| `ESP32BoardSupport.cpp` 崩溃页 | `lineNumber * 10`、第二列 `x=60` | 动态行高、`DISPLAY_WIDTH/2` |

不修这些的话，换成 16px 字体会导致各行相互重叠、中文标题把右边的值挤出屏幕（`strlen()` 对中文
返回的是字节数，不是显示宽度）。

`HardwareTFT` 新增两个方法：

```cpp
int getLineHeight();                    // 当前字体字高 × 缩放
int measureText(const std::string&);    // 按像素量 UTF-8 串宽
```

`NoHardwareTFT.cpp`（无屏板子）有对应的空实现，保持接口一致。

### 3. 汉化的界面文案

| 位置 | 原文 | 现在 |
|---|---|---|
| 启动 | `Device now running` | `设备已启动` |
| 启动 | `USB MODE: Serial` | `USB 模式: 串口` |
| 启动 | `USB MODE: NCM` / `Disabled` | `USB 模式: 网卡 (NCM)` / `已禁用` |
| 启动 | `USB CLASS: HID` / `Storage` / `None` | `USB 类别: 键盘 (HID)` / `U 盘 (MSC)` / `无` |
| 启动 | `Version:` | `固件版本:` |
| 错误 | `Error FlashFS invalid` | `Flash 文件系统损坏` |
| SD 卡 | `Error: Valid SD not found` 等 5 行 | `错误: 未找到 SD 卡` / `长按按键可尝试` … |
| 格式化 | `Formatting` / `This will take some time.` | `正在格式化` / `这需要一些时间...` |
| 崩溃页 | `Crash dump, raise a bug!` | `崩溃转储, 请上报问题!` |

### 4. 没动的部分

- **Web 管理界面**（`ui/` 下的 HTML/JS）— 仍是英文，属于浏览器端，不影响设备
- **串口 / 日志输出** — 保持英文，方便贴到上游 issue
- **DuckyScript 里的 `DISPLAYSTRING` 内容** — 由你的脚本决定，现在可以写中文了

## 编译

推送到 GitHub 后由 `.github/workflows/build-geek-zh.yml` 云端编译（本地不需要装工具链）：

```
pio run --environment Waveshare-ESP32-S3-GEEK
pio run --environment Waveshare-ESP32-S3-GEEK --target buildfs
```

注意 LovyanGFX 的 `src/lgfx/Fonts/efont/*.c` 合计 91 MB 源码，**冷编译要二十分钟以上**，
之后有 `~/.platformio` 缓存会快一些。

## 烧录

分区表是 `default_8MB.csv`：

| 区域 | 偏移 | 大小 |
|---|---|---|
| bootloader / partitions / boot_app0 | 0x0 / 0x8000 / 0xE000 | — |
| app0 | 0x10000 | 0x330000（3.19 MB） |
| app1 | 0x340000 | 0x330000 |
| spiffs (LittleFS) | 0x670000 | 0x180000（1.5 MB） |
| coredump | 0x7F0000 | 0x10000 |

**首次安装**用合并好的单文件：

```
esptool --chip esp32s3 -p COMx -b 921600 write_flash 0x0 usbarmyknife-geek-zh-merged.bin
esptool --chip esp32s3 -p COMx -b 921600 write_flash 0x670000 spiffs.bin
```

只刷 app 升级时烧 `0x10000`，不动 0x670000 的 LittleFS。

进下载模式：**按住 BOOT 插 USB**（这块板没有独立的 RESET 键）。

## 体积提醒

app 分区只有 3.19 MB。加上 318 KB 中文字库后如果超了，编译会在 `pio run` 末尾报
`region 'iram0_0_seg' overflowed` 或 `text section exceeds available space`。解决办法是在
`platformio.ini` 里换成 app 段更大的分区表（自定义 csv，把 spiffs 从 1.5 MB 缩到 1 MB）。
