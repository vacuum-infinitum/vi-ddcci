#include "vcp_op_lut.h"
#include "vcp_op_struct.h"

#include <vi-lib/vi-lib.h>

static struct ddcci_vcp_op const __lut[DDCCI_VCP_OP_CODE_MAX_COUNT] =
{
#define RO            DDCCI_VCP_OP_RO
#define WO            DDCCI_VCP_OP_WO
#define RW            DDCCI_VCP_OP_RW
#define Continuous    DDCCI_VCP_OP_Continuous
#define NonContinuous DDCCI_VCP_OP_NonContinuous
#define Table         DDCCI_VCP_OP_Table
/* Preset Operations VCP Codes */
  [0x00] = {RW|Table,         "Code Page"},
  [0x04] = {WO|NonContinuous, "Restore Factory Defaults"},
  [0x05] = {WO|NonContinuous, "Restore Factory Luminance / Contrast Defaults"},
  [0x06] = {WO|NonContinuous, "Restore Factory Geometry Defaults"},
  [0x08] = {WO|NonContinuous, "Restore Factory Color Defaults"},
  [0x0A] = {WO|NonContinuous, "Restore Factory TV Defaults"},
  [0xB0] = {WO|NonContinuous, "Settings"},

/* Image Adjustment VCP Codes */
  [0x0B] = {RO|NonContinuous, "User Color Temperature Increment"},
  [0x0C] = {RW|Continuous,    "User Color Temperature"},

  [0x0E] = {RW|Continuous,    "Clock"},
  [0x10] = {RW|Continuous,    "Luminance"},
  [0x11] = {RW|NonContinuous, "Flesh Tone Enhancement"},
  [0x12] = {RW|Continuous,    "Contrast"},
  [0x13] = {RW|Continuous,    "Backlight Control"}, /* 2.2a deprecated */
  [0x14] = {RW|NonContinuous, "Select Color Preset"},
  [0x16] = {RW|Continuous,    "Video Gain (Drive): Red"},
  [0x17] = {RW|Continuous,    "User Color Vision Compensation"},
  [0x18] = {RW|Continuous,    "Video Gain (Drive): Green"},
  [0x1A] = {RW|Continuous,    "Video Gain (Drive): Blue"},
  [0x1C] = {RW|Continuous,    "Focus"},
  [0x1E] = {RW|NonContinuous, "Auto Setup"},
  [0x1F] = {RW|NonContinuous, "Auto Color Setup"},
  [0x2E] = {RW|NonContinuous, "Gray Scale Expansion"},
  [0x3E] = {RW|Continuous,    "Clock Phase"},
  [0x56] = {RW|Continuous,    "Horizontal Moire"},
  [0x58] = {RW|Continuous,    "Vertical Moire"},
  [0x59] = {RW|Continuous,    "6 Axis Saturation Control: Red"},
  [0x5A] = {RW|Continuous,    "6 Axis Saturation Control: Yellow"},
  [0x5B] = {RW|Continuous,    "6 Axis Saturation Control: Green"},
  [0x5C] = {RW|Continuous,    "6 Axis Saturation Control: Cyan"},
  [0x5D] = {RW|Continuous,    "6 Axis Saturation Control: Blue"},
  [0x5E] = {RW|Continuous,    "6 Axis Saturation Control: Magenta"},
  [0x6B] = {RW|Continuous,    "Backlight Level: White"},
  [0x6C] = {RW|Continuous,    "Video Black Level: Red"},
  [0x6D] = {RW|Continuous,    "Backlight Level: Red"},
  [0x6E] = {RW|Continuous,    "Video Black Level: Green"},
  [0x6F] = {RW|Continuous,    "Backlight Level: Green"},
  [0x70] = {RW|Continuous,    "Video Black Level: Blue"},
  [0x71] = {RW|Continuous,    "Backlight Level: Blue"},
  [0x72] = {RW|NonContinuous, "Gamma"},
  [0x73] = {RO|Table,         "LUT Size"},
  [0x74] = {RW|Table,         "Single Point LUT Operation"},
  [0x75] = {RW|Table,         "Block LUT Operation"},
  [0x7C] = {RW|Continuous,    "Adjust Zoom"},
  [0x87] = {RW|Continuous,    "Sharpness"},
  [0x88] = {RW|Continuous,    "Velocity Scan Modulation"},
  [0x8A] = {RW|Continuous,    "Color Saturation"},
  [0x8C] = {RW|Continuous,    "TV - Sharpness"},
  [0x8E] = {RW|Continuous,    "TV - Contrast"},
  [0x90] = {RW|Continuous,    "Hue"},
  [0x92] = {RW|Continuous,    "TV - Black Level / Luminance"},
  [0x9A] = {RW|Continuous,    "Window Background"},
  [0x9B] = {RW|Continuous,    "6 Axis Hue Control: Red"},
  [0x9C] = {RW|Continuous,    "6 Axis Hue Control: Yellow"},
  [0x9D] = {RW|Continuous,    "6 Axis Hue Control: Green"},
  [0x9E] = {RW|Continuous,    "6 Axis Hue Control: Cyan"},
  [0x9F] = {RW|Continuous,    "6 Axis Hue Control: Blue"},
  [0xA0] = {RW|Continuous,    "6 Axis Hue Control: Magenta"},
  [0xA2] = {WO|NonContinuous, "Auto Setup On / Off"},
  [0xA4] = {RW|Table,         "Window Mask Control"},
  [0xA5] = {RW|Continuous,    "Window Select"},
  [0xA6] = {RW|Continuous,    "Window Size"},
  [0xA7] = {RW|Continuous,    "Window Transparency"},
  [0xAA] = {RO|NonContinuous, "Screen Orientation"},
  [0xD4] = {RW|NonContinuous, "Stereo Video Mode"},
  [0xDC] = {RW|NonContinuous, "Display Application"},

/* Display Control VCP Codes */
  [0xB4] = {RW|Table,         "Source Timing Mode"},
  [0xCA] = {RW|NonContinuous, "OSD / Button Control"},
  [0xAC] = {RO|Continuous,    "Horizontal Frequency"},
  [0xAE] = {RO|Continuous,    "Vertical Frequency"},
  [0xB5] = {WO|NonContinuous, "Source Color Coding"},
  [0xC0] = {RO|Continuous,    "Display Usage Time"},
  [0xC8] = {RO|NonContinuous, "Display Controller ID"},
  [0xC9] = {RO|Continuous,    "Display Firmware Level"},
  [0xCC] = {RW|NonContinuous, "OSD Language"},
  [0xD6] = {RW|NonContinuous, "Power Mode"},
  [0xDB] = {RW|NonContinuous, "Image Mode"},
  [0xDF] = {RO|NonContinuous, "VCP Version"},

/* Geometry VCP Codes */
  [0x20] = {RW|Continuous,    "Horizontal Position (Phase)"},
  [0x22] = {RW|Continuous,    "Horizontal Size"},
  [0x24] = {RW|Continuous,    "Horizontal Pincushion"},
  [0x26] = {RW|Continuous,    "Horizontal Pincushion Balance"},
  [0x28] = {RW|Continuous,    "Horizontal Convergence R/B"},
  [0x29] = {RW|Continuous,    "Horizontal Convergence M/G"},
  [0x2A] = {RW|Continuous,    "Horizontal Linearity"},
  [0x2C] = {RW|Continuous,    "Horizontal Linearity Balance"},
  [0x30] = {RW|Continuous,    "Vertical Position (Phase)"},
  [0x32] = {RW|Continuous,    "Vertical Size"},
  [0x34] = {RW|Continuous,    "Vertical Pincushion"},
  [0x36] = {RW|Continuous,    "Vertical Pincushion Balance"},
  [0x38] = {RW|Continuous,    "Vertical Convergence R/B"},
  [0x39] = {RW|Continuous,    "Vertical Convergence M/G"},
  [0x3A] = {RW|Continuous,    "Vertical Linearity"},
  [0x3C] = {RW|Continuous,    "Vertical Linearity Balance"},
  [0x40] = {RW|Continuous,    "Horizontal Parallelogram"},
  [0x41] = {RW|Continuous,    "Vertical Parallelogram"},
  [0x42] = {RW|Continuous,    "Horizontal Keystone"},
  [0x43] = {RW|Continuous,    "Vertical Keystone"},
  [0x44] = {RW|Continuous,    "Rotation"},
  [0x46] = {RW|Continuous,    "Top Corner Flare"},
  [0x48] = {RW|Continuous,    "Top Corner Hook"},
  [0x4A] = {RW|Continuous,    "Bottom Corner Flare"},
  [0x4C] = {RW|Continuous,    "Bottom Corner Hook"},
  [0x82] = {RW|NonContinuous, "Horizontal Mirror (Flip)"},
  [0x84] = {RW|NonContinuous, "Vertical Mirror (Flip)"},
  [0x86] = {RW|NonContinuous, "Display Scaling"},
  [0x95] = {RW|Continuous,    "Window Position (TL_X)"},
  [0x96] = {RW|Continuous,    "Window Position (TL_Y)"},
  [0x97] = {RW|Continuous,    "Window Position (BR_X)"},
  [0x98] = {RW|Continuous,    "Window Position (BR_Y)"},
  [0xDA] = {RW|NonContinuous, "Scan Mode"},

/* Miscellaneous Functions VCP Codes */
  [0x01] = {WO|NonContinuous, "Degauss"},
  [0x02] = {RW|NonContinuous, "New Control Value"},
  [0x03] = {RO|NonContinuous, "Soft Controls"},
  [0x52] = {RO|NonContinuous, "Active Control"},
  [0x54] = {RW|NonContinuous, "Performance Preservation"},
  [0x60] = {RW|NonContinuous, "Input Select"},
  [0x66] = {RW|NonContinuous, "Ambient Light Sensor"},
  [0x76] = {WO|Table,         "Ambient Light Sensor"},
  [0x78] = {RO|Table,         "Display Identification Data Operation"},
  [0x8B] = {WO|NonContinuous, "TV - Channel Up / Down"},
  [0xB2] = {RO|NonContinuous, "Flat Panel Sub-Pixel Layout"},
  [0xB6] = {RO|NonContinuous, "Display Technology Type"},
  [0xC2] = {RO|Continuous,    "Display Descriptor Length"},
  [0xC3] = {RW|Table,         "Transmit Display Descriptor"},
  [0xC4] = {RW|NonContinuous, "Enable Display of 'Display Descriptor'"},
  [0xC6] = {RO|NonContinuous, "Application Enable Key"},
  [0xC7] = {WO|NonContinuous, "Display Enable Key"}, /* 2.2a deprecated */
  [0xCD] = {RW|NonContinuous, "Status Indicators (Host)"},
  [0xCE] = {RO|NonContinuous, "Auxiliary Display Size"},
  [0xCF] = {WO|Table,         "Auxiliary Display Data"},
  [0xD0] = {RW|NonContinuous, "Output Select"},
  [0xD2] = {RW|Table,         "Asset Tag"},
  [0xD7] = {RW|NonContinuous, "Auxiliary Power Output"},
  [0xDE] = {RW|NonContinuous, "Scratch Pad"},

/* Audio Function VCP Codes */
  [0x62] = {RW|NonContinuous, "Audio: Speaker Volume"},
  [0x63] = {RW|NonContinuous, "Speaker Select"},
  [0x64] = {RW|Continuous,    "Audio: Microphone Volume"},
  [0x65] = {RO|NonContinuous, "Audio: Jack Connection Status"},
  [0x8D] = {RW|NonContinuous, "Audio: Mute / Screen Blank"},
  [0x8F] = {RW|NonContinuous, "Audio Treble"},
  [0x91] = {RW|NonContinuous, "Audio Bass"},
  [0x93] = {RW|NonContinuous, "Audio Balance Left / Right"},
  [0x94] = {RW|NonContinuous, "Audio Processor Module"},

/* DPVL Support VCP Codes */
  [0xB7] = {RO|NonContinuous, "DPVL: Monitor Status"},
  [0xB8] = {RW|Continuous,    "DPVL: Packet Count"},
  [0xB9] = {RW|Continuous,    "DPVL: Mointor X Origin"},
  [0xBA] = {RW|Continuous,    "DPVL: Mointor Y Origin"},
  [0xBB] = {RW|Continuous,    "DPVL: Header Error Count"},
  [0xBC] = {RW|Continuous,    "DPVL: Body CRC Error Count"},
  [0xBD] = {RW|Continuous,    "DPVL: Client ID"},
  [0xBE] = {RW|NonContinuous, "DVI: Link Control"},

#undef Table
#undef NonContinuous
#undef Continuous
#undef RW
#undef WO
#undef RO
};

struct ddcci_vcp_op const *
ddcci_vcp_op_lut_at(ddcci_vcp_op_code code)
{
  return &__lut[code];
}

ddcci_vcp_op_code
ddcci_vcp_op_lut_code_of(struct ddcci_vcp_op const *op)
{
  struct ddcci_vcp_op const *b = __lut;
  struct ddcci_vcp_op const *e = __lut + count_of(__lut);

  assert(b <= op && op < e);
  return (ddcci_vcp_op_code)(op - b);
}

bool
ddcci_vcp_op_is_std(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_code_is_std(ddcci_vcp_op_lut_code_of(op));
}
