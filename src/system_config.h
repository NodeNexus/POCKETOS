#pragma once
// system_config.h: timings, folders and addresses, all in one place.

#define POCKETOS_VERSION "0.2.0"

// Buttons (milliseconds)
#define BTN_DEBOUNCE_MS           30
#define BTN_LONG_PRESS_MS         800
#define BTN_VERY_LONG_PRESS_MS    2000
#define BTN_REPEAT_INTERVAL_MS    150    // while UP or DOWN stays pressed

// Power
#define POWER_DIM_TIMEOUT_MS      20000  // dim after 20 s without a press
#define POWER_SLEEP_TIMEOUT_MS    60000  // screen off after 60 s; can be changed in Settings
#define POWER_DIM_BRIGHTNESS      40

// Drawing
#define DISPLAY_FRAME_MS          33     // about 30 pictures a second

// Folders on the SD card
#define SD_POCKETOS_DIR           "/PocketOS"
#define SD_PHOTOS_DIR             "/PocketOS/photos"
#define SD_SAVES_DIR              "/PocketOS/saves"

// Settings in flash
#define NVS_NAMESPACE             "pocketos"

// Network
#define SETUP_AP_NAME             "PocketOS-Setup"
#define WIFI_CONNECT_TIMEOUT_MS   15000
#define WIFI_RETRY_MS             30000
#define NTP_SERVER_1              "pool.ntp.org"
#define NTP_SERVER_2              "time.google.com"
#define HTTP_TIMEOUT_MS           4000

// Messages
#define NOTIFICATION_TOAST_MS     3000
#define NOTIFICATION_MAX_QUEUE    4

// Start
#define BOOT_STEP_DELAY_MS        150
#define BOOT_FINISH_PAUSE_MS      400

#define APP_STACK_MAX_DEPTH       4
