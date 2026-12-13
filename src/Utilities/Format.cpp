#ifndef NO_SD
#include "../Devices/Button/HardwareButton.h"
#include "../Devices/LED/HardwareLED.h"
#include "../Devices/TFT/HardwareTFT.h"
#include "../Devices/Storage/HardwareStorage.h"
#include "../Devices/WiFi/HardwareWiFi.h"
#include "../Debug/Logging.h"

static bool running = false;
static float scale = 1.0 ;

#if defined(ARDUINO_ARCH_ESP32) && defined(DISPLAY_WIDTH)
void FormatStatusUpdateTask(void *arg)
{
    const std::string line1 = "正在格式化";
    const std::string line2 = "这需要一些时间...";
    const int lineHeight = Devices::TFT.getLineHeight();

    int count = 0;
    Devices::TFT.clearScreen();
    Devices::TFT.display(0, 0, line1);
    Devices::TFT.display(0, 2 * lineHeight, line2);

    while (running)
    {
        vTaskDelay(pdMS_TO_TICKS(1500));
        Devices::LED.changeLEDState(count % 2 == 0, 24, 100, 100, 255);
        Devices::TFT.display(count * 8, 3 * lineHeight, ".");
        count++;

        if (count >= DISPLAY_WIDTH / 8)
        {
            Devices::TFT.clearScreen();
            Devices::TFT.display(0, 0, line1);
            Devices::TFT.display(0, 2 * lineHeight, line2);
            count = 0;
        }
    }
    vTaskDelete(NULL);
}
#else
void FormatStatusUpdateTask(void *arg)
{
#ifdef ARDUINO_ARCH_ESP32
    vTaskDelete(NULL);
#endif
}
#endif

#ifdef DISPLAY_WIDTH
void AskFormatSD(Preferences &prefs)
{
    scale = Devices::TFT.getTextSize() / 10.0 ;
    const int lineHeight = Devices::TFT.getLineHeight();
    // Display a message when the SD card cannot be found. Some devices are very picky about the
    // make and model of SD card they support, if you are debugging and are reading this try another card
    // and format with 1 FAT32 partition <32gb
    Devices::TFT.display(0, 0, "错误: 未找到 SD 卡");

    Devices::TFT.display(0, 2 * lineHeight, "长按按键可尝试");
    Devices::TFT.display(0, 3 * lineHeight, "格式化该 SD 卡。");

    Devices::TFT.display(0, 5 * lineHeight, "注意: 格式化后在");
    Devices::TFT.display(0, 6 * lineHeight, "Windows 上将不可读");

    // we don't want people using the web interface if the SD card is bad
    Devices::WiFi.end();

    for (int x = 0; x < 60 * 1000; x++)
    {
        delay(1);
        Devices::Button.loop(prefs);
        if (Devices::Button.hasButtonBeenPressed() && Devices::Button.wasLastPressLong())
        {
            running = true;

#ifdef ARDUINO_ARCH_ESP32
            xTaskCreate(
                FormatStatusUpdateTask, // Function that should be called
                "FormatStatus",         // Name of the task (for debugging)
                4000,                   // Stack size (bytes)
                NULL,                   // Parameter to pass
                1,                      // Task priority
                NULL            // Task handle
            );
#else
            Devices::TFT.clearScreen();
            Devices::TFT.display(0, 0, "正在格式化...");
#endif
            Devices::Storage.begin(prefs, true);
            running = false;
            delay(1500); // rubbish way to wait for the task

            Devices::TFT.clearScreen();
            Devices::TFT.display(0, 0, "格式化完成");

            delay(5000);
            break;
        }
    }

#ifdef ARDUINO_ARCH_ESP32
    ESP.restart();
#elif defined(ARDUINO_ARCH_RP2040)
    watchdog_reboot(0, SRAM_END, 0);
#endif
}
#else
void AskFormatSD(Preferences &prefs)
{ 
    for (int x = 0; x < 5; x++)
    {
        Debug::Log.error("Main", "SD card error, cannot ask to format as no display. Will reboot");
        delay(1000);
    }
    
#ifdef ARDUINO_ARCH_ESP32
    ESP.restart();
#elif defined(ARDUINO_ARCH_RP2040)
    watchdog_reboot(0, SRAM_END, 0);
#endif       
}
#endif //DISPLAY_WIDTH
#endif // NO_SD