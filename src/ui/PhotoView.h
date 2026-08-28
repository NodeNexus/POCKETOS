#pragma once
// PhotoView.h: shows a JPG file from the SD card, as large as it fits.

#include <Arduino.h>

// Draws the photo in the middle of an empty screen. Returns false when it cannot be read; photos
// saved as "progressive" JPG are one such case.
bool drawPhoto(const char* path);

bool isPhoto(const char* name);         // by the end of the name: .jpg or .jpeg
