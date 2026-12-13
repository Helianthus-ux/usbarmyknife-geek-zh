#pragma once

#include "string"

#include "../../USBArmyKnifeCapability.h"
#include "../Storage/HardwareStorage.h"

class HardwareTFT : USBArmyKnifeCapability {
public:
  HardwareTFT();

  virtual void loop(Preferences& prefs);
  virtual void begin(Preferences& prefs);
  void displayPng(HardwareStorage& storage, const std::string& filename);
  void display(const int &x, const int &y, const std::string &str);
  void displayRectangle(const int& x, const int& y, const int& width, const int& height);
  void setForegroundColor(int color);
  void setBackgroundColor(int color);
  void setTextSize(int size);
  int getTextSize();
  // Pixel height of one rendered text line at the current text size. Callers
  // must use this instead of assuming the 8px height of the built-in Font0,
  // because the CJK build swaps in a 16px unicode font.
  int getLineHeight();
  // Rendered width in pixels of the given UTF-8 string with the current font.
  int measureText(const std::string& str);
  int convertStringToColor(const std::string& color);
  void clearScreen();
  void powerOff();
  void powerOn();
};

namespace Devices
{
    extern HardwareTFT TFT;
};