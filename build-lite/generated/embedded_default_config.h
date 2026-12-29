// Auto-generated from embedded_config.h.in — do not edit.
#pragma once

// Raw string delimiter is BFCFG (5 chars, well within the 16-char limit).
// @ONLY substitution means only  is replaced; the JSONC bytes pass
// through untouched, including any ${...} or $N sequences it contains.
static const char EMBEDDED_DEFAULT_CONFIG[] =
R"BFCFG({
  // from here, you can be able to adjust the order of
  // each core modules (compact + detailed)
  // Everything is under your control!!
  // BinaryFetch supports utf8 format
  // means, you can use emoji everywhere 
  // (unless you terminal doesn't support it)
  // we can also toggle whole section by just commenting them form the order. (make sure to put the comma properly)
  "section_order": [
    "header_settings",
    "compact_date_and_time",
    "compact_operating_system",
    "compact_processor",
    "compact_graphics_card",
    "compact_display_monitor",
    "compact_system_memory",
    "compact_audio_devices",
    "compact_resource_usage",
    "compact_user_account",
    "compact_network_connection",
    "compact_disk_storage",
    "detailed_resource_usage"
    //"detailed_system_memory",
    //"detailed_disk_storage"
    //"detailed_operating_system",
    //"detailed_processor",
    //"detailed_graphics_card",
    //"detailed_display_monitor",
    //"detailed_bios_and_motherboard",
    //"detailed_user_account",
    //"detailed_network_connection",
    //"detailed_audio_and_power"
  ],
  // Define any color name you want here — no limit.
  // Supported formats(3): "#RRGGBB","R,G,B","\u001b[...m"
  // "RESET"  -> special value, always resets terminal color
  "colors": {
    // Bitsmooth Lite: softened/pastel versions of the base palette 
    "red": "#F2726B",
    "green": "#3ECF8E",
    "yellow": "#F2C063",
    "blue": "#60A5FA",
    "magenta": "#C084FC",
    "cyan": "#5EEAD4",
    "white": "#E5E7EB",
    // Bright variants: same hues, lifted for emphasis/highlights 
    "bright_red": "#F8A39D",
    "bright_green": "#7EE2B8",
    "bright_yellow": "#F6D68E",
    "bright_blue": "#93C5FD",
    "bright_magenta": "#D8B4FE",
    "bright_cyan": "#99F6E4",
    "bright_white": "#F9FAFB",
    "reset": "RESET",
    // New terminal-panel colors 
    "purple": "#A78BFA",
    "amber": "#F2C063",
    "orange": "#F2924B",
    "muted": "#7D8491",
    "muted_2": "107, 119, 122",
    "fg_dim": "#C9CDD3"
  },
  "ascii_color_prefixes": {
    // Colors used by $N placeholders inside BinaryArt.txt.
    // Not limited to $1-$15 — add as many as you want.
    // Each value supports the same 3 formats as "colors" above,
    // PLUS you can reference a name already defined in "colors".
    "show_colors": true,
    "$1": "#F2726B",
    "$2": "46,207,142",
    "$3": "cyan",
    "$4": "\u001b[35m",
    "$5": "magenta",
    "$6": "cyan",
    "$7": "white",
    "$8": "#F2726B",
    "$9": "#3ECF8E",
    "$10": "#F2C063",
    "$11": "#60A5FA",
    "$12": "#C084FC",
    "$13": "#5EEAD4",
    "$14": "#E5E7EB",
    "$15": "RESET"
  },
  // Global emoji control. style: "auto"/"color"/"text", enabled:false hides them
  "emoji": {
    // NOTE: "text"/"color" are requests only — some glyphs (e.g. 🧿) have no
    // font fallback and will still render in color. Use "mono" for a guaranteed flat look.
    "enabled": false,
    "style": "color"
  },
  "art": {

    //Note: if you enable all three of them (gif,image,ascii) together
    //      it won't work, BinaryFetch will render them based on priority
    //      priority:  (Video > Gif > Image > Ascii Art)
    "Ascii_Art": {
      "enabled": true,
      "padding_up": 0,
      "padding_left": 0,
      "padding_right": 0
    },
    // Windows paths need DOUBLE backslashes ("\\") because a single
    // backslash is a JSON escape character. Forward slashes ("/")
    // This rule applies for both Image & Gif


    

      // "protocol": "sixel" | "halfblock" | "kitty" | "iterm2"   (default: sixel)
      //     sixel     = needs a Sixel terminal (Windows Terminal 1.22+, WezTerm)
      //     kitty     = needs Kitty graphics support (linux, Warp; not Windows Terminal)
      //     iterm2    = needs iTerm2 inline images (linux, Warp; not Windows Terminal)
      //     halfblock = coloured text, works in any truecolor terminal
      //     "sixel_mode" and "dither_percent" apply to sixel only.
      
      
    "Image": {
      "enabled": false,
       // "G:/screenshot/sky.jpg"     -> valid
       // "G:\\screenshot\\sky.jpg"   -> valid
       // "G:\screenshot\sky.jpg"     -> invalid
      "image_path": "G:\\screenshot\\hisky.jpg",
      "image_size_percentage": 47,
      "padding_up": 1,
      "padding_left": 0,
      "padding_right": 1,

      "protocol": "sixel", // Change it if you're on linux


      // NEW: Sixel only. How the image is squeezed into 256 colours.
      // "dithered" = smooth gradients (photos)           (default for Image)
      // "legacy"   = nearest colour, flat and exact (logos, pixel art)
      "sixel_mode": "dithered",


      // NEW: Sixel + "dithered" only. Mixing strength, 0-100.
      // 100 = smoothest (faint grain), 0 = off (banding returns).
      // Lower it (e.g. 60) if the picture looks too grainy.
      "dither_percent": 100
    },
    "Video": {
      "enabled": false,

      // "G:/screenshot/sky.mp4"     -> valid
      // "G:\\screenshot\\sky.mp4"   -> valid
      // "G:\screenshot\sky.mp4"     -> invalid

      "video_path": "H:\\H_downloads\\test.mkv",
      "flip_vertical": false,
      "fps": 60,
      "image_size_percentage": 100,
      "padding_up": 1,
      "padding_left": 0,
      "padding_right": 1,
      "loop": true,
      "cell_width_px": 0,
      "cell_height_px": 0,
      // "protocol": "sixel" | "halfblock" | "kitty" | "iterm2"   (default: sixel)
      //     sixel     = needs a Sixel terminal (Windows Terminal 1.22+, WezTerm)
      //     kitty     = needs Kitty graphics support (linux, Warp; not Windows Terminal)
      //     iterm2    = needs iTerm2 inline images (linux, Warp; not Windows Terminal)
      //     halfblock = coloured text, works in any truecolor terminal
      //     "sixel_mode" and "dither_percent" apply to sixel only.
      "protocol": "sixel",
      // NEW: Sixel only. "dithered" | "legacy"          (default for Video: dithered)
      "sixel_mode": "dithered",
      // NEW: Sixel + "dithered" only. 0-100.            (default: 100)
      // The dither pattern is fixed to screen position, so it
      // does not shimmer between video frames.
      "dither_percent": 100
    },
    "Gif": {
      // Gif uses Live render, use Ctrl + c to escape
      "enabled": false,


      // "G:/screenshot/sky.mp4"     -> valid
      // "G:\\screenshot\\sky.mp4"   -> valid
      // "G:\screenshot\sky.mp4"     -> invalid      
      "gif_path": "G:\\gif\\test.gif", 

      "image_size_percentage": 200,
      "padding_up": 1,
      "padding_left": 0,
      "padding_right": 1,
      "loop": true,
      "viewer_mode": true,
      "speed_multiplier": 1.0,
      "max_frames": 0,
      // "protocol": "sixel" | "halfblock" | "kitty" | "iterm2"   (default: sixel)
      //     sixel     = needs a Sixel terminal (Windows Terminal 1.22+, WezTerm)
      //     kitty     = needs Kitty graphics support (linux, Warp; not Windows Terminal)
      //     iterm2    = needs iTerm2 inline images (linux, Warp; not Windows Terminal)
      //     halfblock = coloured text, works in any truecolor terminal
      //     "sixel_mode" and "dither_percent" apply to sixel only.
      "protocol": "sixel",
      // NEW: Sixel only. "legacy" | "dithered"        (default for Gif: legacy)
      // "legacy" keeps the original GIF look (flat colours).
      "sixel_mode": "legacy",
      // NEW: Sixel + "dithered" only. 0-100.          (default: 100)
      // Ignored while sixel_mode is "legacy".
      "dither_percent": 100
    }
  },
  // Config schema — read this once, it applies everywhere below.
  //
  // It might look big and messy at first glance, but it's actually
  // fully predictable. Every sub-module (a field, or a sub-value
  // inside a group) is built from exactly two parts:
  //
  //   1. label
  //   2. value
  //
  // And each of those always follows the same shape:
  //
  //   label: { prefix, prefix_color, text, color, suffix, suffix_color }
  //   value: { prefix, prefix_color, color, suffix, suffix_color }
  //
  // Some of these keys are left out where they have no use case —
  // an omitted key just means empty/no effect, nothing breaks.
  "header_settings": {
    "enabled": true,
    "prefix": "~>>",
    "prefix_color": "green",
    "label": {
      "text": " BinaryFetch",
      "color": "red"
    },
    "suffix": "",
    "suffix_color": "muted"
  },
  "compact_date_and_time": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "time",
      " ",
      "date",
      " ",
      "week",
      " ",
      "leap_year"
    ],
    "prefix": "╭📅 ",
    "prefix_color": "red",
    "time": {
      "enabled": true,
      "label": {
        "text": "Time",
        "color": "blue",
        "suffix": ": ",
        "suffix_color": "blue"
      },
      "hour": {
        "enabled": true,
        "value": {
          "prefix": "(",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": ":",
          "suffix_color": "muted_2"
        }
      },
      "minute": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": ":",
          "suffix_color": "muted_2"
        }
      },
      "second": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": ")",
          "suffix_color": "muted_2"
        }
      }
    },
    "date": {
      "enabled": true,
      "label": {
        "text": "Date",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "day": {
        "enabled": true,
        "value": {
          "prefix": "(",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": " : ",
          "suffix_color": "muted_2"
        }
      },
      "month_name": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": " : ",
          "suffix_color": "muted_2"
        }
      },
      "month_num": {
        "enabled": false,
        "value": {
          "color": "muted_2",
          "suffix": " : ",
          "suffix_color": "muted_2"
        }
      },
      "year": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": ")",
          "suffix_color": "muted_2"
        }
      }
    },
    "week": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "Week",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "num": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": "th)",
          "suffix_color": "muted_2"
        }
      },
      "day_name": {
        "enabled": false,
        "value": {
          "color": "muted_2",
          "suffix": ") ",
          "suffix_color": "muted_2"
        }
      }
    },
    "leap_year": {
      "enabled": false,
      "label": {
        "text": "Leap Year",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "val": {
        "enabled": true,
        "value": {
          "prefix": "(",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": ")",
          "suffix_color": "muted_2"
        }
      }
    }
  },
  "compact_operating_system": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "name",
      " ",
      "build",
      " ",
      "arch",
      " ",
      "uptime"
    ],
    "prefix": "│🎯 ",
    "prefix_color": "red",
    "label": {
      "text": "OS",
      "color": "red",
      "suffix": ": ",
      "suffix_color": "red"
    },
    "name": {
      "enabled": true,
      "value": {
        "color": "muted_2"
      }
    },
    "build": {
      "enabled": true,
      "value": {
        "color": "muted_2"
      }
    },
    "arch": {
      "enabled": true,
      "value": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    },
    "uptime": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "uptime",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_processor": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "name",
      " ",
      "cores",
      "threads",
      " ",
      "clock"
    ],
    "prefix": "│⚙️ ",
    "prefix_color": "red",
    "label": {
      "text": "CPU",
      "color": "orange",
      "suffix": ": ",
      "suffix_color": "orange"
    },
    "cores": {
      "enabled": true,
      "value": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": "C",
        "suffix_color": "muted_2"
      }
    },
    "threads": {
      "enabled": true,
      "value": {
        "prefix": "/",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": "t)",
        "suffix_color": "muted_2"
      }
    },
    "name": {
      "enabled": true,
      "value": {
        "color": "muted_2"
      }
    },
    "clock": {
      "enabled": true,
      "value": {
        "prefix": "@ ",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": " GHz",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_graphics_card": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "name",
      " ",
      "usage",
      " ",
      "vram",
      " ",
      "freq"
    ],
    "prefix": "│💎 ",
    "prefix_color": "red",
    "label": {
      "text": "GPU",
      "color": "orange",
      "suffix": ": ",
      "suffix_color": "orange"
    },
    "name": {
      "enabled": true,
      "value": {
        "color": "muted_2"
      }
    },
    "usage": {
      "enabled": true,
      "value": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": "%)",
        "suffix_color": "muted_2"
      }
    },
    "vram": {
      "enabled": true,
      "value": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": " GB)",
        "suffix_color": "muted_2"
      }
    },
    "freq": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "@",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_display_monitor": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "name",
      " ",
      "resolution_w",
      "resolution_h",
      " ",
      "scale",
      " ",
      "upscale",
      " ",
      "refresh"
    ],
    "prefix": "│🖥️ ",
    "prefix_color": "red",
    "label": {
      "text": "Display ",
      "color": "blue",
      "suffix": ": ",
      "suffix_color": "blue"
    },
    "no_displays": {
      "text": "No displays detected",
      "color": "muted_2"
    },
    "name": {
      "enabled": true,
      "value": {
        "color": "muted_2"
      }
    },
    "resolution_w": {
      "enabled": true,
      "value": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": " x ",
        "suffix_color": "muted_2"
      }
    },
    "resolution_h": {
      "enabled": true,
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    },
    "scale": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "Scale: ",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": "%)",
        "suffix_color": "muted_2"
      }
    },
    "upscale": {
      "enabled": false,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "upscale: ",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    },
    "refresh": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "@",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": "Hz)",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_system_memory": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "total",
      " ",
      "free",
      " ",
      "percent"
    ],
    "prefix": "│📟 ",
    "prefix_color": "red",
    "label": {
      "text": "Memory",
      "color": "green",
      "suffix": ": ",
      "suffix_color": "green"
    },
    "total": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "total: ",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": " GB)",
        "suffix_color": "muted_2"
      }
    },
    "free": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "free: ",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": " GB)",
        "suffix_color": "muted_2"
      }
    },
    "percent": {
      "enabled": true,
      "value": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "color": "muted_2",
        "suffix": "%)",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_audio_devices": {
    "enabled": true,
    "order": [
      "input",
      "output"
    ],
    "input": {
      "enabled": true,
      "top_line_spacing": 0,
      "label": {
        "prefix": "│🎙️ ",
        "prefix_color": "red",
        "text": "Audio Input",
        "color": "magenta",
        "suffix": ": ",
        "suffix_color": "magenta"
      },
      "device": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": " ",
          "suffix_color": ""
        }
      },
      "status": {
        "enabled": true,
        "value": {
          "prefix": "[",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": "]",
          "suffix_color": "muted_2"
        }
      }
    },
    "output": {
      "enabled": true,
      "top_line_spacing": 0,
      "label": {
        "prefix": "│🔉 ",
        "prefix_color": "red",
        "text": "Audio Output",
        "color": "magenta",
        "suffix": ": ",
        "suffix_color": "magenta"
      },
      "device": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": " ",
          "suffix_color": ""
        }
      },
      "status": {
        "enabled": true,
        "value": {
          "prefix": "[",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": "]",
          "suffix_color": "muted_2"
        }
      }
    }
  },
  "compact_resource_usage": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "cpu",
      " ",
      "gpu",
      " ",
      "ram",
      " ",
      "disk"
    ],
    "prefix": "│📊 ",
    "prefix_color": "red",
    "label": {
      "text": "Performance",
      "color": "orange",
      "suffix": ": ",
      "suffix_color": "orange"
    },
    "cpu": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "CPU",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": "%)",
        "suffix_color": "muted_2"
      }
    },
    "gpu": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "GPU",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": "%)",
        "suffix_color": "muted_2"
      }
    },
    "ram": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "RAM",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": "%)",
        "suffix_color": "muted_2"
      }
    },
    "disk": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "Disk",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": "%)",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_user_account": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "username",
      " ",
      "domain",
      " ",
      "type"
    ],
    "prefix": "│👾 ",
    "prefix_color": "red",
    "label": {
      "text": "User",
      "color": "blue",
      "suffix": ": ",
      "suffix_color": "blue"
    },
    "username": {
      "enabled": true,
      "value": {
        "prefix": "@",
        "prefix_color": "muted_2",
        "color": "muted_2"
      }
    },
    "domain": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "Domain: ",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    },
    "type": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "Type: ",
        "color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_network_connection": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "name",
      " ",
      "type",
      " ",
      "ip"
    ],
    "prefix": "│🛜 ",
    "prefix_color": "red",
    "label": {
      "text": "Network",
      "color": "green",
      "suffix": ": ",
      "suffix_color": "green"
    },
    "name": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "Name",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    },
    "type": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "Type",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    },
    "ip": {
      "enabled": true,
      "label": {
        "prefix": "(",
        "prefix_color": "muted_2",
        "text": "ip",
        "color": "muted_2",
        "suffix": ": ",
        "suffix_color": "muted_2"
      },
      "value": {
        "color": "muted_2",
        "suffix": ")",
        "suffix_color": "muted_2"
      }
    }
  },
  "compact_disk_storage": {
    "enabled": true,
    "usage": {
      "enabled": true,
      "top_line_spacing": 0,
      "prefix": "│📀 ",
      "prefix_color": "red",
      "label": {
        "text": "Disk Usage",
        "color": "green",
        "suffix": ": ",
        "suffix_color": "green"
      },
      "letter": {
        "enabled": true,
        "value": {
          "prefix": "(",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": ":",
          "suffix_color": "muted_2"
        }
      },
      "size": {
        "enabled": true,
        "value": {
          "prefix": " ",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": "%) ",
          "suffix_color": "muted_2"
        }
      }
    },
    "capacity": {
      "enabled": true,
      "top_line_spacing": 0,
      "prefix": "╰💾 ",
      "prefix_color": "red",
      "label": {
        "text": "Disk Cap",
        "color": "orange",
        "suffix": ": ",
        "suffix_color": "orange"
      },
      "letter": {
        "enabled": true,
        "value": {
          "prefix": "(",
          "prefix_color": "muted_2",
          "color": "muted_2",
          "suffix": "-",
          "suffix_color": "muted_2"
        }
      },
      "size": {
        "enabled": true,
        "value": {
          "color": "muted_2",
          "suffix": "GB) ",
          "suffix_color": "muted_2"
        }
      }
    }
  },
  "detailed_system_memory": {
    "enabled": true,
    "top_line_spacing": 1,
    "sections": {
      "header": true,
      "total": true,
      "free": true,
      "used_percentage": true,
      "modules": true
    },
    "header": {
      "prefix": "~>> ",
      "prefix_color": "muted_2",
      "text": "Memory Info",
      "text_color": "red",
      "suffix": " -------------------------",
      "suffix_color": "muted_2"
    },
    "order": [
      "total",
      " ",
      "free",
      " ",
      "used_percentage"
    ],
    "fields": {
      "total": {
        "prefix": "",
        "prefix_color": "muted_2",
        "bracket_open": "(",
        "bracket_close": ")",
        "bracket_color": "muted_2",
        "label": "Total: ",
        "label_color": "muted_2",
        "value_color": "muted_2",
        "unit": "GB",
        "unit_color": "muted_2"
      },
      "free": {
        "prefix": "",
        "prefix_color": "muted_2",
        "bracket_open": "(",
        "bracket_close": ")",
        "bracket_color": "muted_2",
        "label": "Free: ",
        "label_color": "muted_2",
        "value_color": "muted_2",
        "unit": " GB",
        "unit_color": "muted_2",
        "visualizer": {
          "enabled": false,
          "width": 20,
          "filled": "█",
          "filled_color": "bright_green",
          "empty": "░",
          "empty_color": "white",
          "left": "[",
          "left_color": "muted_2",
          "right": "]",
          "right_color": "muted_2"
        }
      },
      "used_percentage": {
        "prefix": "",
        "prefix_color": "muted_2",
        "bracket_open": "(",
        "bracket_close": ")",
        "bracket_color": "muted_2",
        "label": "Used: ",
        "label_color": "red",
        "value_color": "muted_2",
        "unit": "%",
        "unit_color": "muted_2",
        "visualizer": {
          "enabled": false,
          "width": 20,
          "filled": "█",
          "filled_color": "bright_green",
          "empty": "░",
          "empty_color": "white",
          "left": "[",
          "left_color": "muted_2",
          "right": "]",
          "right_color": "muted_2"
        }
      }
    },
    "modules": {
      "order": [
        "label",
        "used",
        " ",
        "capacity",
        " ",
        "type",
        " ",
        "speed"
      ],
      "fields": {
        "label": {
          "prefix": "",
          "prefix_color": "muted_2",
          "text": "Memory ",
          "text_color": "muted_2",
          "separator": " : ",
          "separator_color": "muted_2"
        },
        "used": {
          "bracket_open": "(",
          "bracket_close": ")",
          "bracket_color": "muted_2",
          "label": "Used: ",
          "label_color": "red",
          "value_color": "muted_2",
          "unit": "%",
          "unit_color": "muted_2"
        },
        "capacity": {
          "value_color": "muted_2",
          "unit": "GB",
          "unit_color": "muted_2"
        },
        "type": {
          "value_color": "red"
        },
        "speed": {
          "value_color": "muted_2"
        }
      }
    }
  },
  "detailed_disk_storage": {
    "enabled": true,
    "sections": {
      "storage_summary": true,
      "disk_performance": true
    },
    "no_drives": "No drives detected.",
    "storage_summary": {
      "enabled": true,
      "top_line_spacing": 1,
      "order": [
        "storage_type",
        " ",
        "drive_letter",
        " ",
        "usage_block",
        "used_visualizer",
        "free_visualizer"
      ],
      "header": {
        "show": true,
        "prefix": "------------------------- ",
        "prefix_color": "muted_2",
        "text": "STORAGE SUMMARY",
        "text_color": "green",
        "suffix": " --------------------------",
        "suffix_color": "muted_2"
      },
      "fields": {
        "storage_type": {
          "show": true,
          "value_color": "red"
        },
        "drive_letter": {
          "show": true,
          "label": "Disk",
          "label_color": "blue",
          "letter_prefix": "(",
          "letter_prefix_color": "muted_2",
          "letter_suffix": ")",
          "letter_suffix_color": "muted_2",
          "letter_color": "blue"
        },
        "used_label": {
          "show": true,
          "prefix": " ",
          "prefix_color": "muted_2",
          "text": "Used",
          "value_color": "purple",
          "suffix": " ",
          "suffix_color": "muted_2"
        },
        "used_space": {
          "show": true,
          "value_color": "muted_2",
          "unit": " GiB",
          "unit_color": "muted_2"
        },
        "total_space": {
          "show": true,
          "value_color": "muted_2",
          "unit": " GiB",
          "unit_color": "muted_2"
        },
        "used_percentage": {
          "show": true,
          "spacer": " ",
          "spacer_color": "muted_2",
          "prefix": "",
          "prefix_color": "red",
          "value_color": "red",
          "suffix": "",
          "suffix_color": "red"
        },
        "file_system": {
          "show": true,
          "value_color": "red",
          "suffix": " ",
          "suffix_color": "muted_2"
        },
        "external_status": {
          "show": true,
          "external_text": "Ext",
          "external_color": "blue",
          "internal_text": "Int",
          "internal_color": "green"
        }
      },
      "brackets": {
        "square_open": " [",
        "square_close": "]",
        "square_color": "red",
        "square_close_prefix": " ",
        "square_close_prefix_color": "muted_2",
        "round_open": "(",
        "round_close": ")",
        "round_color": "muted_2"
      },
      "separator": {
        "show": true,
        "text": " /",
        "color": "muted_2"
      },
      "dash": {
        "text": " - ",
        "color": "muted_2",
        "suffix": " ",
        "suffix_color": "muted_2"
      }
    },
    "fields": {
      "used_visualizer": {
        "show": false,
        "prefix": " ",
        "prefix_color": "muted_2",
        "label": "Used: ",
        "label_color": "purple",
        "bar_gap": " ",
        "bar_gap_color": "muted_2",
        "value_color": "muted_2",
        "unit": "%",
        "unit_color": "muted_2",
        "suffix": " ",
        "suffix_color": "muted_2",
        "visualizer": {
          "enabled": true,
          "width": 20,
          "filled": "█",
          "filled_color": "bright_green",
          "empty": "░",
          "empty_color": "white",
          "left": "[",
          "left_color": "muted_2",
          "right": "]",
          "right_color": "muted_2"
        }
      },
      "free_visualizer": {
        "show": false,
        "prefix": " ",
        "prefix_color": "muted_2",
        "label": "Free: ",
        "label_color": "muted_2",
        "bar_gap": " ",
        "bar_gap_color": "muted_2",
        "value_color": "muted_2",
        "unit": "%",
        "unit_color": "muted_2",
        "suffix": "",
        "suffix_color": "muted_2",
        "visualizer": {
          "enabled": true,
          "width": 20,
          "filled": "█",
          "filled_color": "bright_green",
          "empty": "░",
          "empty_color": "white",
          "left": "[",
          "left_color": "red",
          "right": "]",
          "right_color": "red"
        }
      }
    },
    "disk_performance": {
      "enabled": true,
      "top_line_spacing": 0,
      "header": {
        "show": true,
        "prefix": "-------------------- ",
        "prefix_color": "muted_2",
        "text": "DISK PERFORMANCE & DETAILS",
        "text_color": "green",
        "suffix": " --------------------",
        "suffix_color": "muted_2"
      },
      "fields": {
        "drive_letter": {
          "show": true,
          "label": "Disk",
          "label_color": "blue",
          "letter_prefix": "(",
          "letter_prefix_color": "muted_2",
          "letter_suffix": ")",
          "letter_suffix_color": "muted_2",
          "letter_color": "blue"
        },
        "read_speed": {
          "show": true,
          "label": "Read: ",
          "label_color": "muted_2",
          "value_color": "green",
          "unit": "MB/s",
          "unit_color": "muted_2"
        },
        "write_speed": {
          "show": true,
          "label": "Write: ",
          "label_color": "muted_2",
          "value_color": "purple",
          "unit": "MB/s",
          "unit_color": "muted_2"
        },
        "serial_number": {
          "show": true,
          "prefix": "SN-",
          "value_color": "blue"
        },
        "external_status": {
          "show": true,
          "external_text": "Ext",
          "external_color": "blue",
          "internal_text": "Int",
          "internal_color": "green"
        }
      },
      "speed_unit_color": "muted_2",
      "brackets": {
        "square_open": " [",
        "square_close": "]",
        "square_color": "red"
      },
      "pipe": {
        "text": "|",
        "color": "muted_2"
      }
    }
  },
  "detailed_network_connection": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "type",
      "local_ip",
      "public_ip",
      "locale",
      "mac",
      "upload",
      "download"
    ],
    "header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "Network Info ",
      "text_color": "red",
      "suffix": "---------------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "fields": {
      "name": {
        "show": true,
        "label": "Network Name",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "name_prefix": "~ ",
        "name_prefix_color": "red"
      },
      "type": {
        "show": true,
        "label": "Network Type",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "type_prefix": "~ ",
        "type_prefix_color": "red"
      },
      "local_ip": {
        "show": true,
        "label": "Local IP",
        "label_color": "muted_2",
        "label_suffix": "                  : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "local_ip_prefix": "~ ",
        "local_ip_prefix_color": "red"
      },
      "public_ip": {
        "show": true,
        "label": "Public IP:",
        "label_color": "muted_2",
        "label_suffix": "                : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "public_ip_prefix": "~ ",
        "public_ip_prefix_color": "red"
      },
      "locale": {
        "show": true,
        "label": "Locale",
        "label_color": "muted_2",
        "label_suffix": "                    : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "locale_prefix": "~ ",
        "locale_prefix_color": "red"
      },
      "mac": {
        "show": true,
        "label": "Mac address",
        "label_color": "muted_2",
        "label_suffix": "               : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "mac_prefix": "~ ",
        "mac_prefix_color": "red"
      },
      "upload": {
        "show": true,
        "label": "avg upload speed",
        "label_color": "muted_2",
        "label_suffix": "          : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "upload_prefix": "~ ",
        "upload_prefix_color": "red"
      },
      "download": {
        "show": true,
        "label": "avg download speed",
        "label_color": "muted_2",
        "label_suffix": "        : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "download_prefix": "~ ",
        "download_prefix_color": "red"
      }
    }
  },
  "dummy_network_info": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "name",
      "type",
      "local_ip",
      "read_speed",
      "write_speed"
    ],
    "header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "Network Info ",
      "text_color": "red",
      "suffix": "---------------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "fields": {
      "name": {
        "show": true,
        "prefix": "~ ",
        "prefix_color": "red",
        "label": "Network Name",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value": "InterCentury",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "type": {
        "show": true,
        "prefix": "~ ",
        "prefix_color": "red",
        "label": "Network Type",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value": "Ethernet",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "local_ip": {
        "show": true,
        "prefix": "~ ",
        "prefix_color": "red",
        "label": "Local IP",
        "label_color": "muted_2",
        "label_suffix": "                  : ",
        "label_suffix_color": "red",
        "value": "192.168.1.42",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "read_speed": {
        "show": true,
        "prefix": "~ ",
        "prefix_color": "red",
        "label": "Read Speed",
        "label_color": "muted_2",
        "label_suffix": "                : ",
        "label_suffix_color": "red",
        "value": "812.45",
        "value_color": "muted_2",
        "value_suffix": " Mbps",
        "value_suffix_color": "muted_2"
      },
      "write_speed": {
        "show": true,
        "prefix": "~ ",
        "prefix_color": "red",
        "label": "Write Speed",
        "label_color": "muted_2",
        "label_suffix": "               : ",
        "label_suffix_color": "red",
        "value": "634.10",
        "value_color": "muted_2",
        "value_suffix": " Mbps",
        "value_suffix_color": "muted_2"
      }
    }
  },
  "detailed_operating_system": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "name",
      "build",
      "architecture",
      "kernel",
      "uptime",
      "install_date",
      "serial"
    ],
    "header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "Operating System ",
      "text_color": "red",
      "suffix": "-----------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "fields": {
      "name": {
        "show": true,
        "label": "Name",
        "label_color": "muted_2",
        "label_suffix": "                      : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "name_prefix": "~ ",
        "name_prefix_color": "red"
      },
      "build": {
        "show": true,
        "label": "Build",
        "label_color": "muted_2",
        "label_suffix": "                     : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "build_prefix": "~ ",
        "build_prefix_color": "red"
      },
      "architecture": {
        "show": true,
        "label": "Architecture",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "architecture_prefix": "~ ",
        "architecture_prefix_color": "red"
      },
      "kernel": {
        "show": true,
        "label": "Kernel",
        "label_color": "muted_2",
        "label_suffix": "                    : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "kernel_prefix": "~ ",
        "kernel_prefix_color": "red"
      },
      "uptime": {
        "show": true,
        "label": "Uptime",
        "label_color": "muted_2",
        "label_suffix": "                    : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "uptime_prefix": "~ ",
        "uptime_prefix_color": "red"
      },
      "install_date": {
        "show": true,
        "label": "Install Date",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "install_date_prefix": "~ ",
        "install_date_prefix_color": "red"
      },
      "serial": {
        "show": true,
        "label": "Serial",
        "label_color": "muted_2",
        "label_suffix": "                    : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "serial_prefix": "~ ",
        "serial_prefix_color": "red"
      }
    }
  },
  "detailed_processor": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "brand",
      "utilization",
      "speed",
      "base_speed",
      "cores",
      "logical_processors",
      "sockets",
      "virtualization",
      "l1_cache",
      "l2_cache",
      "l3_cache"
    ],
    "header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "CPU Info ",
      "text_color": "red",
      "suffix": "-------------------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "separator": {
      "text": ":",
      "color": "red"
    },
    "fields": {
      "brand": {
        "show": true,
        "label": "Brand",
        "label_color": "muted_2",
        "label_suffix": "                   : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "brand_prefix": "~ ",
        "brand_prefix_color": "red"
      },
      "utilization": {
        "show": true,
        "label": "Utilization",
        "label_color": "muted_2",
        "label_suffix": "             : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "%",
        "value_suffix_color": "muted_2",
        "utilization_prefix": "~ ",
        "utilization_prefix_color": "red"
      },
      "speed": {
        "show": true,
        "label": "Speed",
        "label_color": "muted_2",
        "label_suffix": "                   : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "speed_prefix": "~ ",
        "speed_prefix_color": "red"
      },
      "base_speed": {
        "show": true,
        "label": "Base Speed",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "base_speed_prefix": "~ ",
        "base_speed_prefix_color": "red"
      },
      "cores": {
        "show": true,
        "label": "Cores",
        "label_color": "muted_2",
        "label_suffix": "                   : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "cores_prefix": "~ ",
        "cores_prefix_color": "red"
      },
      "logical_processors": {
        "show": true,
        "label": "Logical Processors",
        "label_color": "muted_2",
        "label_suffix": "      : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "logical_processors_prefix": "~ ",
        "logical_processors_prefix_color": "red"
      },
      "sockets": {
        "show": true,
        "label": "Sockets",
        "label_color": "muted_2",
        "label_suffix": "                 : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "sockets_prefix": "~ ",
        "sockets_prefix_color": "red"
      },
      "virtualization": {
        "show": true,
        "label": "Virtualization",
        "label_color": "muted_2",
        "label_suffix": "          : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "virtualization_prefix": "~ ",
        "virtualization_prefix_color": "red"
      },
      "l1_cache": {
        "show": true,
        "label": "L1 Cache",
        "label_color": "muted_2",
        "label_suffix": "                : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "l1_cache_prefix": "~ ",
        "l1_cache_prefix_color": "red"
      },
      "l2_cache": {
        "show": true,
        "label": "L2 Cache",
        "label_color": "muted_2",
        "label_suffix": "                : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "          ",
        "value_suffix_color": "red",
        "l2_cache_prefix": "~ ",
        "l2_cache_prefix_color": "red"
      },
      "l3_cache": {
        "show": true,
        "label": "L3 Cache",
        "label_color": "muted_2",
        "label_suffix": "                : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "l3_cache_prefix": "~ ",
        "l3_cache_prefix_color": "red"
      }
    }
  },
  "detailed_graphics_card": {
    "enabled": false,
    "top_line_spacing": 0,
    "show_gpu_list": true,
    "show_primary_gpu": false,
    "order": [
      "name",
      "memory",
      "usage",
      "vendor",
      "driver",
      "temperature",
      "cores"
    ],
    "primary_order": [
      "name",
      "vram",
      "freq"
    ],
    "header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "GPU Info ",
      "text_color": "red",
      "suffix": "-------------------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "gpu_header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "GPU ",
      "index_color": "muted_2",
      "suffix": "----------------------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "primary_header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "Primary GPU Details",
      "text_color": "red",
      "suffix": "---------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "error_text": "No GPU detected.",
    "error_color": "muted_2",
    "fields": {
      "name": {
        "show": true,
        "label": "Name",
        "label_color": "muted_2",
        "label_suffix": "                 : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "name_prefix": "|-> ",
        "name_prefix_color": "muted_2"
      },
      "memory": {
        "show": true,
        "label": "Memory",
        "label_color": "muted_2",
        "label_suffix": "               : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "memory_prefix": "|-> ",
        "memory_prefix_color": "muted_2"
      },
      "usage": {
        "show": true,
        "label": "Usage",
        "label_color": "muted_2",
        "label_suffix": "                : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "%",
        "value_suffix_color": "muted_2",
        "usage_prefix": "|-> ",
        "usage_prefix_color": "muted_2"
      },
      "vendor": {
        "show": true,
        "label": "Vendor",
        "label_color": "muted_2",
        "label_suffix": "               : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "vendor_prefix": "|-> ",
        "vendor_prefix_color": "muted_2"
      },
      "driver": {
        "show": true,
        "label": "Driver Version",
        "label_color": "muted_2",
        "label_suffix": "       : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "driver_prefix": "|-> ",
        "driver_prefix_color": "muted_2"
      },
      "temperature": {
        "show": true,
        "label": "Temperature",
        "label_color": "muted_2",
        "label_suffix": "          : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "C",
        "value_suffix_color": "muted_2",
        "temperature_prefix": "|-> ",
        "temperature_prefix_color": "muted_2"
      },
      "cores": {
        "show": true,
        "label": "Core Count",
        "label_color": "muted_2",
        "label_suffix": "           : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "cores_prefix": "|-> ",
        "cores_prefix_color": "muted_2"
      }
    },
    "primary_fields": {
      "name": {
        "show": true,
        "label": "Name",
        "label_color": "muted_2",
        "label_suffix": "                 : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red",
        "name_prefix": "|-> ",
        "name_prefix_color": "muted_2"
      },
      "vram": {
        "show": true,
        "label": "VRAM",
        "label_color": "muted_2",
        "label_suffix": "                 : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": " GiB",
        "value_suffix_color": "muted_2",
        "vram_prefix": "|-> ",
        "vram_prefix_color": "muted_2"
      },
      "freq": {
        "show": true,
        "label": "Frequency",
        "label_color": "muted_2",
        "label_suffix": "            : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": " GHz ",
        "value_suffix_color": "muted_2",
        "freq_prefix": "|-> ",
        "freq_prefix_color": "muted_2"
      }
    }
  },
  "detailed_display_monitor": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "name",
      "applied_resolution",
      "native_resolution",
      "aspect_ratio",
      "scaling",
      "upscale",
      "dsr"
    ],
    "banner": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "Display ",
      "text_color": "red",
      "index_color": "muted_2",
      "suffix": "------------------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "fields": {
      "name": {
        "show": true,
        "name_prefix": "|-> ",
        "name_prefix_color": "muted_2",
        "label": "Name",
        "label_color": "muted_2",
        "label_suffix": "                    : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "applied_resolution": {
        "show": true,
        "applied_resolution_prefix": "|-> ",
        "applied_resolution_prefix_color": "muted_2",
        "label": "Applied Resolution",
        "label_color": "muted_2",
        "label_suffix": "      : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "x_symbol": "x",
        "x_color": "muted_2",
        "at_symbol": " @",
        "at_symbol_color": "muted_2",
        "hz_symbol": "Hz",
        "hz_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "native_resolution": {
        "show": true,
        "native_resolution_prefix": "|-> ",
        "native_resolution_prefix_color": "muted_2",
        "label": "Native Resolution",
        "label_color": "muted_2",
        "label_suffix": "       : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "aspect_ratio": {
        "show": true,
        "aspect_ratio_prefix": "|-> ",
        "aspect_ratio_prefix_color": "muted_2",
        "label": "Aspect Ratio",
        "label_color": "muted_2",
        "label_suffix": "            : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "scaling": {
        "show": true,
        "scaling_prefix": "|-> ",
        "scaling_prefix_color": "muted_2",
        "label": "Scaling",
        "label_color": "muted_2",
        "label_suffix": "                 : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "percent_symbol": "%",
        "percent_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "upscale": {
        "show": true,
        "upscale_prefix": "|-> ",
        "upscale_prefix_color": "muted_2",
        "label": "Upscale",
        "label_color": "muted_2",
        "label_suffix": "                 : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "dsr": {
        "show": true,
        "dsr_prefix": "|-> ",
        "dsr_prefix_color": "muted_2",
        "label": "DSR / VSR",
        "label_color": "muted_2",
        "label_suffix": "               : ",
        "label_suffix_color": "red",
        "enabled_text": "Enabled",
        "enabled_color": "muted_2",
        "disabled_text": "Disabled",
        "disabled_color": "muted_2",
        "bracket_open": " (",
        "bracket_close": ")",
        "brackets_color": "muted_2",
        "type_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      }
    }
  },
  "detailed_bios_and_motherboard": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "mb_model",
      "mb_manufacturer",
      "bios_vendor",
      "bios_version",
      "bios_date"
    ],
    "header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "BIOS & Motherboard Info ",
      "text_color": "red",
      "suffix": "----------------------------------------#",
      "suffix_color": "muted_2"
    },
    "fields": {
      "bios_vendor": {
        "show": true,
        "bios_vendor_prefix": "~ ",
        "bios_vendor_prefix_color": "red",
        "label": "Bios Vendor",
        "label_color": "muted_2",
        "label_suffix": "               : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "bios_version": {
        "show": true,
        "bios_version_prefix": "~ ",
        "bios_version_prefix_color": "red",
        "label": "Bios Version",
        "label_color": "muted_2",
        "label_suffix": "              : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "bios_date": {
        "show": true,
        "bios_date_prefix": "~ ",
        "bios_date_prefix_color": "red",
        "label": "Bios Date",
        "label_color": "muted_2",
        "label_suffix": "                 : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "mb_model": {
        "show": true,
        "mb_model_prefix": "~ ",
        "mb_model_prefix_color": "red",
        "label": "Motherboard Model",
        "label_color": "muted_2",
        "label_suffix": "         : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "mb_manufacturer": {
        "show": true,
        "mb_manufacturer_prefix": "~ ",
        "mb_manufacturer_prefix_color": "red",
        "label": "Motherboard Manufacturer",
        "label_color": "muted_2",
        "label_suffix": "  : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      }
    }
  },
  "detailed_user_account": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "username",
      "computer_name",
      "domain"
    ],
    "header": {
      "show": true,
      "prefix": "#- ",
      "prefix_color": "muted_2",
      "text": "User Info ",
      "text_color": "red",
      "suffix": "------------------------------------------------------#",
      "suffix_color": "muted_2"
    },
    "fields": {
      "username": {
        "show": true,
        "username_prefix": "~ ",
        "username_prefix_color": "red",
        "label": "Username",
        "label_color": "muted_2",
        "label_suffix": "                  : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "computer_name": {
        "show": true,
        "computer_name_prefix": "~ ",
        "computer_name_prefix_color": "red",
        "label": "Computer Name",
        "label_color": "muted_2",
        "label_suffix": "             : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      },
      "domain": {
        "show": true,
        "domain_prefix": "~ ",
        "domain_prefix_color": "red",
        "label": "Domain",
        "label_color": "muted_2",
        "label_suffix": "                    : ",
        "label_suffix_color": "red",
        "value_color": "muted_2",
        "value_suffix": "",
        "value_suffix_color": "red"
      }
    }
  },
  "detailed_resource_usage": {
    "enabled": true,
    "top_line_spacing": 0,
    "order": [
      "uptime",
      "cpu_usage",
      "ram_usage",
      "gpu_usage",
      "disk_usage"
    ],
    "header": {
      "show": true,
      "prefix": "~>> ",
      "prefix_color": "green",
      "text": "Performance ",
      "text_color": "red",
      "suffix": "———————————————————————————————————————————————————",
      "suffix_color": "green"
    },
    "fields": {
      "uptime": {
        "show": true,
        "uptime_prefix": "~ ",
        "uptime_prefix_color": "red",
        "label": "System Uptime",
        "label_color": "orange",
        "label_suffix": " : ",
        "label_suffix_color": "green",
        "value_color": "orange",
        "value_suffix": "",
        "value_suffix_color": "orange"
      },
      "cpu_usage": {
        "show": true,
        "cpu_usage_prefix": "~ ",
        "cpu_usage_prefix_color": "red",
        "label": "CPU Usage",
        "label_color": "red",
        "label_suffix": "     : ",
        "label_suffix_color": "green",
        "value_color": "red",
        "value_suffix": "%",
        "value_suffix_color": "red",
        "visualizer": {
          "enabled": true,
          "width": 43,
          "filled": "█",
          "filled_color": "red",
          "empty": "█",
          "empty_color": "muted_2",
          "left": "[",
          "left_color": "muted_2",
          "right": "]",
          "right_color": "muted_2"
        }
      },
      "ram_usage": {
        "show": true,
        "ram_usage_prefix": "~ ",
        "ram_usage_prefix_color": "red",
        "label": "RAM Usage",
        "label_color": "green",
        "label_suffix": "     : ",
        "label_suffix_color": "green",
        "value_color": "green",
        "value_suffix": "%",
        "value_suffix_color": "green",
        "visualizer": {
          "enabled": true,
          "width": 43,
          "filled": "█",
          "filled_color": "green",
          "empty": "█",
          "empty_color": "muted_2",
          "left": "[",
          "left_color": "muted_2",
          "right": "]",
          "right_color": "muted_2"
        }
      },
      "gpu_usage": {
        "show": true,
        "gpu_usage_prefix": "~ ",
        "gpu_usage_prefix_color": "red",
        "label": "GPU Usage",
        "label_color": "purple",
        "label_suffix": "     : ",
        "label_suffix_color": "green",
        "value_color": "purple",
        "value_suffix": "%",
        "value_suffix_color": "purple",
        "visualizer": {
          "enabled": true,
          "width": 43,
          "filled": "█",
          "filled_color": "purple",
          "empty": "█",
          "empty_color": "muted_2",
          "left": "[",
          "left_color": "muted_2",
          "right": "]",
          "right_color": "muted_2"
        }
      },
      "disk_usage": {
        "show": true,
        "disk_usage_prefix": "~ ",
        "disk_usage_prefix_color": "red",
        "label": "Disk Usage",
        "label_color": "blue",
        "label_suffix": "    : ",
        "label_suffix_color": "green",
        "value_color": "blue",
        "value_suffix": "%",
        "value_suffix_color": "blue",
        "visualizer": {
          "enabled": true,
          "width": 43,
          "filled": "█",
          "filled_color": "blue",
          "empty": "█",
          "empty_color": "muted_2",
          "left": "[",
          "left_color": "muted_2",
          "right": "]",
          "right_color": "muted_2"
        }
      }
    }
  },
  "detailed_audio_and_power": {
    "enabled": false,
    "top_line_spacing": 0,
    "order": [
      "output",
      "input",
      "power"
    ],
    "output": {
      "show": true,
      "header": {
        "prefix": "#- ",
        "prefix_color": "muted_2",
        "text": "Audio Output ",
        "text_color": "red",
        "suffix": "---------------------------------------------------#",
        "suffix_color": "muted_2"
      },
      "fields": {
        "device": {
          "prefix": "~ ",
          "prefix_color": "red",
          "index_color": "muted_2",
          "name_color": "muted_2",
          "value_suffix": "",
          "value_suffix_color": "red",
          "active_label": "(active)",
          "active_label_color": "muted_2"
        }
      }
    },
    "input": {
      "show": true,
      "top_line_spacing": 0,
      "header": {
        "prefix": "#- ",
        "prefix_color": "muted_2",
        "text": "Audio Input ",
        "text_color": "red",
        "suffix": "----------------------------------------------------#",
        "suffix_color": "muted_2"
      },
      "fields": {
        "device": {
          "prefix": "~ ",
          "prefix_color": "red",
          "index_color": "muted_2",
          "name_color": "muted_2",
          "value_suffix": "",
          "value_suffix_color": "red",
          "active_label": "(active)",
          "active_label_color": "muted_2"
        }
      }
    },
    "power": {
      "show": true,
      "top_line_spacing": 0,
      "header": {
        "prefix": "#- ",
        "prefix_color": "muted_2",
        "text": "Power  ",
        "text_color": "red",
        "suffix": "---------------------------------------------------------#",
        "suffix_color": "muted_2"
      },
      "fields": {
        "wired": {
          "bracket_open": "[",
          "bracket_close": "]",
          "brackets_color": "muted_2",
          "text": "Wired connection",
          "text_color": "muted_2",
          "value_suffix": "",
          "value_suffix_color": "red"
        },
        "battery": {
          "prefix": "~ ",
          "prefix_color": "red",
          "label": "Battery powered ",
          "label_color": "muted_2",
          "label_suffix": "",
          "label_suffix_color": "red",
          "bracket_open": "(",
          "bracket_close": ")",
          "brackets_color": "muted_2",
          "value_color": "muted_2",
          "value_suffix": "%",
          "value_suffix_color": "muted_2",
          "charging_text": "(Charging)",
          "charging_color": "muted_2",
          "not_charging_text": "(Not Charging)",
          "not_charging_color": "muted_2"
        }
      }
    }
  }
})BFCFG";
