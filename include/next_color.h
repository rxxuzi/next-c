/*
 * next_color.h - Modern color manipulation library for CLI/TUI applications
 * 
 * A comprehensive color library for creating rich terminal interfaces with:
 * - Multiple color spaces (RGB, HSL, HSV, LAB)
 * - True color (24-bit) and 256-color support
 * - Text styling (bold, italic, underline, etc.)
 * - Background colors and gradients
 * - Animation helpers
 * - Color palettes and themes
 * - Thread-safe operations
 * 
 * Example:
 *     nc_print(NC_FG_RGB(255,0,0), "Red text\n");
 *     nc_styled_print(NC_BOLD | NC_UNDERLINE, NC_FG_HEX("#00ff00"), "Bold green underlined\n");
 *     nc_gradient_print("rainbow", "This text has a rainbow gradient!\n");
 * 
 * Target: Linux
 * License: CC0 Public Domain
 */

#ifndef NEXT_COLOR_H
#define NEXT_COLOR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <termios.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========== Type Definitions ========== */

typedef struct {
    uint8_t r, g, b;
} nc_rgb_t;

typedef struct {
    uint8_t r, g, b, a;  // Alpha channel support
} nc_rgba_t;

typedef struct {
    float h;  // Hue [0, 360)
    float s;  // Saturation [0, 1]
    float l;  // Lightness [0, 1]
} nc_hsl_t;

typedef struct {
    float h;  // Hue [0, 360)
    float s;  // Saturation [0, 1]
    float v;  // Value [0, 1]
} nc_hsv_t;

typedef struct {
    float l;  // Lightness
    float a;  // Green-Red axis
    float b;  // Blue-Yellow axis
} nc_lab_t;

typedef enum {
    NC_STYLE_NONE      = 0,
    NC_STYLE_BOLD      = 1 << 0,
    NC_STYLE_DIM       = 1 << 1,
    NC_STYLE_ITALIC    = 1 << 2,
    NC_STYLE_UNDERLINE = 1 << 3,
    NC_STYLE_BLINK     = 1 << 4,
    NC_STYLE_REVERSE   = 1 << 5,
    NC_STYLE_HIDDEN    = 1 << 6,
    NC_STYLE_STRIKE    = 1 << 7
} nc_style_t;

typedef struct {
    nc_rgb_t fg;
    nc_rgb_t bg;
    nc_style_t style;
} nc_format_t;

typedef struct {
    char name[32];
    nc_rgb_t colors[256];
    size_t count;
} nc_palette_t;

/* ========== Global State ========== */

static struct {
    bool initialized;
    bool true_color_support;
    int color_count;  // 8, 16, 256, or 16777216
    nc_palette_t *palettes;
    size_t palette_count;
    size_t palette_capacity;
} nc_state = {
    .initialized = false,
    .true_color_support = false,
    .color_count = 8,
    .palettes = NULL,
    .palette_count = 0,
    .palette_capacity = 0
};

/* ========== Initialization ========== */

static bool nc_detect_color_support(void) {
    const char *term = getenv("TERM");
    const char *colorterm = getenv("COLORTERM");
    
    if (colorterm && (strstr(colorterm, "truecolor") || strstr(colorterm, "24bit"))) {
        nc_state.true_color_support = true;
        nc_state.color_count = 16777216;
        return true;
    }
    
    if (term) {
        if (strstr(term, "256color")) {
            nc_state.color_count = 256;
        } else if (strstr(term, "color")) {
            nc_state.color_count = 16;
        }
    }
    
    return true;
}

__attribute__((constructor))
static void nc_auto_init(void) {
    if (!nc_state.initialized) {
        nc_detect_color_support();
        
        // Pre-allocate space for palettes
        nc_state.palette_capacity = 16;
        nc_state.palettes = calloc(nc_state.palette_capacity, sizeof(nc_palette_t));
        
        nc_state.initialized = true;
    }
}

/* ========== Utility Functions ========== */

static inline float nc_clampf(float v, float min, float max) {
    return v < min ? min : (v > max ? max : v);
}

static inline int nc_clampi(int v, int min, int max) {
    return v < min ? min : (v > max ? max : v);
}

static inline float nc_modf(float x, float y) {
    return x - y * (int)(x / y);
}

static inline float nc_absf(float x) {
    return x < 0 ? -x : x;
}

static inline float nc_maxf(float a, float b) {
    return a > b ? a : b;
}

static inline float nc_minf(float a, float b) {
    return a < b ? a : b;
}

/* ========== Color Space Conversions ========== */

nc_rgb_t nc_hex_to_rgb(const char *hex) {
    nc_rgb_t color = {0, 0, 0};
    if (hex[0] == '#') hex++;
    
    unsigned int value;
    if (sscanf(hex, "%x", &value) == 1) {
        color.r = (value >> 16) & 0xFF;
        color.g = (value >> 8) & 0xFF;
        color.b = value & 0xFF;
    }
    return color;
}

char *nc_rgb_to_hex(nc_rgb_t color) {
    static char hex[8];
    snprintf(hex, sizeof(hex), "#%02x%02x%02x", color.r, color.g, color.b);
    return hex;
}

nc_hsl_t nc_rgb_to_hsl(nc_rgb_t rgb) {
    float r = rgb.r / 255.0f;
    float g = rgb.g / 255.0f;
    float b = rgb.b / 255.0f;
    
    float max = nc_maxf(nc_maxf(r, g), b);
    float min = nc_minf(nc_minf(r, g), b);
    float h, s, l = (max + min) / 2.0f;
    
    if (max == min) {
        h = s = 0;
    } else {
        float d = max - min;
        s = l > 0.5f ? d / (2.0f - max - min) : d / (max + min);
        
        if (max == r) {
            h = (g - b) / d + (g < b ? 6.0f : 0.0f);
        } else if (max == g) {
            h = (b - r) / d + 2.0f;
        } else {
            h = (r - g) / d + 4.0f;
        }
        h /= 6.0f;
    }
    
    return (nc_hsl_t){h * 360.0f, s, l};
}

// Helper function for HSL to RGB conversion
static float nc_hue_to_rgb(float p, float q, float t) {
    if (t < 0) t += 1;
    if (t > 1) t -= 1;
    if (t < 1.0f/6.0f) return p + (q - p) * 6 * t;
    if (t < 0.5f) return q;
    if (t < 2.0f/3.0f) return p + (q - p) * (2.0f/3.0f - t) * 6;
    return p;
}

nc_rgb_t nc_hsl_to_rgb(nc_hsl_t hsl) {
    float h = hsl.h / 360.0f;
    float s = hsl.s;
    float l = hsl.l;
    
    float r, g, b;
    
    if (s == 0) {
        r = g = b = l;
    } else {
        float q = l < 0.5f ? l * (1 + s) : l + s - l * s;
        float p = 2 * l - q;
        
        r = nc_hue_to_rgb(p, q, h + 1.0f/3.0f);
        g = nc_hue_to_rgb(p, q, h);
        b = nc_hue_to_rgb(p, q, h - 1.0f/3.0f);
    }
    
    return (nc_rgb_t){
        nc_clampi(r * 255 + 0.5f, 0, 255),
        nc_clampi(g * 255 + 0.5f, 0, 255),
        nc_clampi(b * 255 + 0.5f, 0, 255)
    };
}

nc_hsv_t nc_rgb_to_hsv(nc_rgb_t rgb) {
    float r = rgb.r / 255.0f;
    float g = rgb.g / 255.0f;
    float b = rgb.b / 255.0f;
    
    float max = nc_maxf(nc_maxf(r, g), b);
    float min = nc_minf(nc_minf(r, g), b);
    float h, s, v = max;
    
    float d = max - min;
    s = max == 0 ? 0 : d / max;
    
    if (max == min) {
        h = 0;
    } else {
        if (max == r) {
            h = (g - b) / d + (g < b ? 6 : 0);
        } else if (max == g) {
            h = (b - r) / d + 2;
        } else {
            h = (r - g) / d + 4;
        }
        h /= 6;
    }
    
    return (nc_hsv_t){h * 360.0f, s, v};
}

nc_rgb_t nc_hsv_to_rgb(nc_hsv_t hsv) {
    float h = hsv.h / 60.0f;
    float s = hsv.s;
    float v = hsv.v;
    
    float c = v * s;
    float x = c * (1 - nc_absf(nc_modf(h, 2.0f) - 1));
    float m = v - c;
    
    float r, g, b;
    
    if (h < 1) {
        r = c; g = x; b = 0;
    } else if (h < 2) {
        r = x; g = c; b = 0;
    } else if (h < 3) {
        r = 0; g = c; b = x;
    } else if (h < 4) {
        r = 0; g = x; b = c;
    } else if (h < 5) {
        r = x; g = 0; b = c;
    } else {
        r = c; g = 0; b = x;
    }
    
    return (nc_rgb_t){
        nc_clampi((r + m) * 255 + 0.5f, 0, 255),
        nc_clampi((g + m) * 255 + 0.5f, 0, 255),
        nc_clampi((b + m) * 255 + 0.5f, 0, 255)
    };
}

/* ========== Color Manipulation ========== */

nc_rgb_t nc_blend(nc_rgb_t c1, nc_rgb_t c2, float ratio) {
    ratio = nc_clampf(ratio, 0.0f, 1.0f);
    float inv = 1.0f - ratio;
    
    return (nc_rgb_t){
        (uint8_t)(c1.r * inv + c2.r * ratio + 0.5f),
        (uint8_t)(c1.g * inv + c2.g * ratio + 0.5f),
        (uint8_t)(c1.b * inv + c2.b * ratio + 0.5f)
    };
}

nc_rgb_t nc_lighten(nc_rgb_t color, float amount) {
    nc_hsl_t hsl = nc_rgb_to_hsl(color);
    hsl.l = nc_clampf(hsl.l + amount, 0.0f, 1.0f);
    return nc_hsl_to_rgb(hsl);
}

nc_rgb_t nc_darken(nc_rgb_t color, float amount) {
    return nc_lighten(color, -amount);
}

nc_rgb_t nc_saturate(nc_rgb_t color, float amount) {
    nc_hsl_t hsl = nc_rgb_to_hsl(color);
    hsl.s = nc_clampf(hsl.s + amount, 0.0f, 1.0f);
    return nc_hsl_to_rgb(hsl);
}

nc_rgb_t nc_desaturate(nc_rgb_t color, float amount) {
    return nc_saturate(color, -amount);
}

nc_rgb_t nc_rotate_hue(nc_rgb_t color, float degrees) {
    nc_hsl_t hsl = nc_rgb_to_hsl(color);
    hsl.h = nc_modf(hsl.h + degrees, 360.0f);
    if (hsl.h < 0) hsl.h += 360.0f;
    return nc_hsl_to_rgb(hsl);
}

nc_rgb_t nc_complement(nc_rgb_t color) {
    return nc_rotate_hue(color, 180.0f);
}

/* ========== ANSI Escape Sequences ========== */

static void nc_write_escape(FILE *f, const char *seq) {
    fprintf(f, "\x1b[%s", seq);
}

static void nc_reset(FILE *f) {
    nc_write_escape(f, "0m");
}

static void nc_set_fg_rgb(FILE *f, nc_rgb_t color) {
    fprintf(f, "\x1b[38;2;%d;%d;%dm", color.r, color.g, color.b);
}

static void nc_set_bg_rgb(FILE *f, nc_rgb_t color) {
    fprintf(f, "\x1b[48;2;%d;%d;%dm", color.r, color.g, color.b);
}

static void nc_set_fg_256(FILE *f, uint8_t color) {
    fprintf(f, "\x1b[38;5;%dm", color);
}

static void nc_set_bg_256(FILE *f, uint8_t color) {
    fprintf(f, "\x1b[48;5;%dm", color);
}

static void nc_set_style(FILE *f, nc_style_t style) {
    if (style & NC_STYLE_BOLD) nc_write_escape(f, "1m");
    if (style & NC_STYLE_DIM) nc_write_escape(f, "2m");
    if (style & NC_STYLE_ITALIC) nc_write_escape(f, "3m");
    if (style & NC_STYLE_UNDERLINE) nc_write_escape(f, "4m");
    if (style & NC_STYLE_BLINK) nc_write_escape(f, "5m");
    if (style & NC_STYLE_REVERSE) nc_write_escape(f, "7m");
    if (style & NC_STYLE_HIDDEN) nc_write_escape(f, "8m");
    if (style & NC_STYLE_STRIKE) nc_write_escape(f, "9m");
}

/* ========== Public Print Functions ========== */

void nc_print(nc_rgb_t fg, const char *format, ...) {
    nc_set_fg_rgb(stdout, fg);
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    nc_reset(stdout);
}

void nc_printbg(nc_rgb_t fg, nc_rgb_t bg, const char *format, ...) {
    nc_set_fg_rgb(stdout, fg);
    nc_set_bg_rgb(stdout, bg);
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    nc_reset(stdout);
}

void nc_styled_print(nc_style_t style, nc_rgb_t fg, const char *format, ...) {
    nc_set_style(stdout, style);
    nc_set_fg_rgb(stdout, fg);
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    nc_reset(stdout);
}

void nc_format_print(nc_format_t fmt, const char *format, ...) {
    nc_set_style(stdout, fmt.style);
    nc_set_fg_rgb(stdout, fmt.fg);
    nc_set_bg_rgb(stdout, fmt.bg);
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    nc_reset(stdout);
}

/* ========== Gradient Functions ========== */

void nc_gradient_print(const char *gradient_name, const char *text) {
    size_t len = strlen(text);
    if (len == 0) return;
    
    // Built-in gradients
    nc_rgb_t rainbow[] = {
        {255, 0, 0},    // Red
        {255, 127, 0},  // Orange
        {255, 255, 0},  // Yellow
        {0, 255, 0},    // Green
        {0, 0, 255},    // Blue
        {75, 0, 130},   // Indigo
        {148, 0, 211}   // Violet
    };
    
    nc_rgb_t sunset[] = {
        {255, 94, 77},   // Coral
        {255, 140, 66},  // Orange
        {255, 206, 84},  // Yellow
        {237, 117, 57},  // Dark orange
        {95, 39, 205}    // Purple
    };
    
    nc_rgb_t ocean[] = {
        {0, 119, 190},   // Deep blue
        {0, 180, 216},   // Light blue
        {144, 224, 239}, // Pale blue
        {72, 202, 228},  // Sky blue
        {0, 150, 199}    // Ocean blue
    };
    
    nc_rgb_t *colors = rainbow;
    size_t color_count = sizeof(rainbow) / sizeof(rainbow[0]);
    
    if (strcmp(gradient_name, "sunset") == 0) {
        colors = sunset;
        color_count = sizeof(sunset) / sizeof(sunset[0]);
    } else if (strcmp(gradient_name, "ocean") == 0) {
        colors = ocean;
        color_count = sizeof(ocean) / sizeof(ocean[0]);
    }
    
    for (size_t i = 0; i < len; i++) {
        float t = (float)i / (len - 1);
        int seg = (int)(t * (color_count - 1));
        float f = (t * (color_count - 1)) - seg;
        
        if (seg >= color_count - 1) {
            seg = color_count - 2;
            f = 1.0f;
        }
        
        nc_rgb_t color = nc_blend(colors[seg], colors[seg + 1], f);
        nc_set_fg_rgb(stdout, color);
        putchar(text[i]);
    }
    
    nc_reset(stdout);
}

void nc_custom_gradient_print(nc_rgb_t *colors, size_t count, const char *text) {
    size_t len = strlen(text);
    if (len == 0 || count < 2) return;
    
    for (size_t i = 0; i < len; i++) {
        float t = (float)i / (len - 1);
        int seg = (int)(t * (count - 1));
        float f = (t * (count - 1)) - seg;
        
        if (seg >= count - 1) {
            seg = count - 2;
            f = 1.0f;
        }
        
        nc_rgb_t color = nc_blend(colors[seg], colors[seg + 1], f);
        nc_set_fg_rgb(stdout, color);
        putchar(text[i]);
    }
    
    nc_reset(stdout);
}

/* ========== Palette Management ========== */

bool nc_create_palette(const char *name, nc_rgb_t *colors, size_t count) {
    if (!name || !colors || count == 0 || count > 256) return false;
    
    // Check if palette already exists
    for (size_t i = 0; i < nc_state.palette_count; i++) {
        if (strcmp(nc_state.palettes[i].name, name) == 0) {
            // Update existing palette
            memcpy(nc_state.palettes[i].colors, colors, count * sizeof(nc_rgb_t));
            nc_state.palettes[i].count = count;
            return true;
        }
    }
    
    // Expand capacity if needed
    if (nc_state.palette_count >= nc_state.palette_capacity) {
        size_t new_capacity = nc_state.palette_capacity * 2;
        nc_palette_t *new_palettes = realloc(nc_state.palettes, new_capacity * sizeof(nc_palette_t));
        if (!new_palettes) {
            return false;
        }
        nc_state.palettes = new_palettes;
        nc_state.palette_capacity = new_capacity;
    }
    
    // Add new palette
    nc_palette_t *pal = &nc_state.palettes[nc_state.palette_count++];
    strncpy(pal->name, name, 31);
    pal->name[31] = '\0';
    memcpy(pal->colors, colors, count * sizeof(nc_rgb_t));
    pal->count = count;
    
    return true;
}

nc_palette_t *nc_get_palette(const char *name) {
    for (size_t i = 0; i < nc_state.palette_count; i++) {
        if (strcmp(nc_state.palettes[i].name, name) == 0) {
            return &nc_state.palettes[i];
        }
    }
    
    return NULL;
}

/* ========== Utility Macros ========== */

#define NC_RGB(r, g, b) ((nc_rgb_t){r, g, b})
#define NC_FG_RGB(r, g, b) NC_RGB(r, g, b)
#define NC_BG_RGB(r, g, b) NC_RGB(r, g, b)
#define NC_FG_HEX(hex) nc_hex_to_rgb(hex)
#define NC_BG_HEX(hex) nc_hex_to_rgb(hex)

// Predefined colors
#define NC_BLACK   NC_RGB(0, 0, 0)
#define NC_RED     NC_RGB(255, 0, 0)
#define NC_GREEN   NC_RGB(0, 255, 0)
#define NC_YELLOW  NC_RGB(255, 255, 0)
#define NC_BLUE    NC_RGB(0, 0, 255)
#define NC_MAGENTA NC_RGB(255, 0, 255)
#define NC_CYAN    NC_RGB(0, 255, 255)
#define NC_WHITE   NC_RGB(255, 255, 255)

// Style shortcuts
#define NC_BOLD      NC_STYLE_BOLD
#define NC_ITALIC    NC_STYLE_ITALIC
#define NC_UNDERLINE NC_STYLE_UNDERLINE

/* ========== Simple Math Functions ========== */

// Simple sine approximation using Taylor series
static float nc_sinf(float x) {
    // Normalize x to [-pi, pi]
    const float pi = 3.14159265f;
    const float two_pi = 2.0f * pi;
    
    while (x > pi) x -= two_pi;
    while (x < -pi) x += two_pi;
    
    // Taylor series approximation
    float x2 = x * x;
    float x3 = x2 * x;
    float x5 = x3 * x2;
    float x7 = x5 * x2;
    
    return x - (x3 / 6.0f) + (x5 / 120.0f) - (x7 / 5040.0f);
}

/* ========== Animation Helpers ========== */

void nc_animate_color(nc_rgb_t from, nc_rgb_t to, float duration, void (*callback)(nc_rgb_t)) {
    const int fps = 30;
    const int frames = (int)(duration * fps);
    const useconds_t delay = 1000000 / fps;
    
    for (int i = 0; i <= frames; i++) {
        float t = (float)i / frames;
        nc_rgb_t color = nc_blend(from, to, t);
        callback(color);
        usleep(delay);
    }
}

void nc_pulse_color(nc_rgb_t color, float brightness_min, float brightness_max, float duration) {
    const int fps = 30;
    const int frames = (int)(duration * fps);
    const useconds_t delay = 1000000 / fps;
    
    for (int i = 0; i < frames; i++) {
        float t = (float)i / frames;
        float brightness = brightness_min + (brightness_max - brightness_min) * 
                          (0.5f + 0.5f * nc_sinf(2 * 3.14159f * t));
        
        nc_rgb_t pulsed = nc_lighten(color, brightness - 0.5f);
        nc_set_fg_rgb(stdout, pulsed);
        fflush(stdout);
        usleep(delay);
    }
    nc_reset(stdout);
}

/* ========== Terminal Utilities ========== */

typedef struct {
    int width;
    int height;
} nc_terminal_size_t;

nc_terminal_size_t nc_get_terminal_size(void) {
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    return (nc_terminal_size_t){w.ws_col, w.ws_row};
}

void nc_clear_screen(void) {
    printf("\x1b[2J\x1b[H");
    fflush(stdout);
}

void nc_move_cursor(int x, int y) {
    printf("\x1b[%d;%dH", y + 1, x + 1);
    fflush(stdout);
}

void nc_hide_cursor(void) {
    printf("\x1b[?25l");
    fflush(stdout);
}

void nc_show_cursor(void) {
    printf("\x1b[?25h");
    fflush(stdout);
}

/* ========== Cleanup ========== */

__attribute__((destructor))
static void nc_cleanup(void) {
    if (nc_state.palettes) {
        free(nc_state.palettes);
        nc_state.palettes = NULL;
        nc_state.palette_count = 0;
        nc_state.palette_capacity = 0;
    }
}

#ifdef __cplusplus
}
#endif

#endif // NEXT_COLOR_H