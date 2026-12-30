#include "default_config.h"

const char DEFAULT_CONFIG[] = R"({
  "language": "automatic",
  "theme": "",
  "textSize": "normal",
  "picture": {"flickerFilter": 5, "soft": false},
  "animations": true,
  "previewVideos": "sound",
  "screenSaverSeconds": 300,
  "screenSaver": {"shows": "clock", "text": "", "video": "", "pictures": "", "music": true},
  "shutdownMinutes": 0,
  "fahrenheit": false,
  "led": "automatic",
  "activityLed": {
    "copying": "normal",
    "busy": "normal",
    "ftpReceiving": "normal",
    "ftpSending": "normal",
    "screenSaver": "normal"
  },
  "screenX": 0,
  "screenY": 0,
  "screenWidth": 100,
  "screenHeight": 100,
  "driveF": true,
  "driveG": true,
  "discs": {
    "games": {"autoStart": false},
    "videos": {"autoStart": false, "program": ""},
    "audio": {"autoStart": false, "program": ""},
    "data": {"autoStart": false, "program": ""}
  },
  "menuOptions": {"delete": true, "edit": false, "recent": true, "mediaServer": ""},
  "shortcuts": {
    "A": "",
    "B": "",
    "X": "",
    "Y": "",
    "Black": "",
    "White": "",
    "Start": "",
    "Remote 1": "",
    "Remote 2": "",
    "Remote 3": "",
    "Remote 4": "",
    "Remote 5": "",
    "Remote 6": "",
    "Remote 7": "",
    "Remote 8": "",
    "Remote 9": "",
    "Remote 0": ""
  },
  "clock": {"sync": true, "server": "pool.ntp.org", "port": 123},
  "music": {"folder": "E:/Music", "shuffle": false, "repeat": "all", "atStart": "off"},
  "volume": {"music": 100, "menu": 50},
  "ftp": {
    "enabled": true,
    "user": "xbox",
    "password": "xbox",
    "port": 21,
    "autoRename": true,
    "boost": true,
    "discoverable": false,
    "maxUsers": 4,
    "greeting": "Welcome to Zee's Dash"
  },
  "menu": [
    {
      "text": "Games",
      "paths": ["E:/Games", "F:/Games", "G:/Games", "hdd1-E:/Games", "hdd1-F:/Games", "hdd1-G:/Games"]
    },
    {
      "text": "Applications",
      "paths": ["E:/Apps", "F:/Apps", "G:/Apps", "hdd1-E:/Apps", "hdd1-F:/Apps", "hdd1-G:/Apps"]
    },
    {"text": "File manager", "action": "FileManager"},
    {"text": "Launch DVD", "action": "LaunchDVD"},
    {"text": "Saved games", "action": "SavesManager"},
    {
      "text": "Media",
      "sort": false,
      "items": [
        {"text": "Music player", "action": "MusicPlayer"},
        {"text": "Video player", "action": "VideoPlayer"},
        {"text": "Soundtracks", "action": "Soundtracks"}
      ]
    },
    {
      "text": "System",
      "sort": false,
      "items": [
        {"text": "Settings", "action": "Settings"},
        {"text": "System information", "action": "SystemInfo"},
        {"text": "Hard disk partitions", "action": "Partitions"},
        {"text": "Xbox Live accounts", "action": "LiveAccounts"}
      ]
    },
    {
      "text": "Power",
      "sort": false,
      "items": [
        {"text": "MS Dashboard", "action": "C:/xboxdash.xbe"},
        {"text": "Reboot", "action": "Restart"},
        {"text": "Power cycle", "action": "PowerCycle"},
        {"text": "Shut down", "action": "Shutdown"}
      ]
    }
  ]
}
)";
