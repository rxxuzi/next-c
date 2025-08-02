/*
 * next_input.h - Advanced Terminal Input Processing Library
 * 
 * A comprehensive input library for terminal applications with:
 * - Full keyboard input detection (keys, modifiers, combinations)
 * - Mouse input support (clicks, motion, scroll)
 * - Input history and replay
 * - Hotkey/shortcut registration
 * - Macro recording and playback
 * - Input pattern analysis
 * - Async input handling
 * - Input filtering and transformation
 * - Multi-device support
 * 
 * Example:
 *     nx_input_init();
 *     nx_bind_key("Ctrl+S", save_callback);
 *     nx_on_mouse_click(NX_MOUSE_LEFT, click_handler);
 *     nx_start_macro_recording();
 *     nx_input_loop();
 * 
 * Naming convention: All functions/types start with nx_
 * Target: Linux
 * License: CC0 Public Domain
 */

#ifndef NEXT_INPUT_H
#define NEXT_INPUT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <signal.h>
#include <pthread.h>
#include <errno.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========== Constants ========== */

#define NX_MAX_KEY_SEQUENCE 32
#define NX_MAX_HOTKEYS 256
#define NX_MAX_INPUT_HISTORY 1000
#define NX_MAX_MACRO_SIZE 10000
#define NX_INPUT_BUFFER_SIZE 4096

/* ========== Type Definitions ========== */

// Key codes
typedef enum {
    KEY_UNKNOWN = -1,
    
    // ASCII keys
    KEY_SPACE = 32,
    KEY_EXCLAIM = 33,
    
    // Numbers
    KEY_0 = 48,
    KEY_1 = 49,
    KEY_2 = 50,
    KEY_3 = 51,
    KEY_4 = 52,
    KEY_5 = 53,
    KEY_6 = 54,
    KEY_7 = 55,
    KEY_8 = 56,
    KEY_9 = 57,
    
    // Uppercase letters
    KEY_A = 65,
    KEY_B = 66,
    KEY_C = 67,
    KEY_D = 68,
    KEY_E = 69,
    KEY_F = 70,
    KEY_G = 71,
    KEY_H = 72,
    KEY_I = 73,
    KEY_J = 74,
    KEY_K = 75,
    KEY_L = 76,
    KEY_M = 77,
    KEY_N = 78,
    KEY_O = 79,
    KEY_P = 80,
    KEY_Q = 81,
    KEY_R = 82,
    KEY_S = 83,
    KEY_T = 84,
    KEY_U = 85,
    KEY_V = 86,
    KEY_W = 87,
    KEY_X = 88,
    KEY_Y = 89,
    KEY_Z = 90,
    
    // Lowercase letters
    KEY_a = 97,
    KEY_b = 98,
    KEY_c = 99,
    KEY_d = 100,
    KEY_e = 101,
    KEY_f = 102,
    KEY_g = 103,
    KEY_h = 104,
    KEY_i = 105,
    KEY_j = 106,
    KEY_k = 107,
    KEY_l = 108,
    KEY_m = 109,
    KEY_n = 110,
    KEY_o = 111,
    KEY_p = 112,
    KEY_q = 113,
    KEY_r = 114,
    KEY_s = 115,
    KEY_t = 116,
    KEY_u = 117,
    KEY_v = 118,
    KEY_w = 119,
    KEY_x = 120,
    KEY_y = 121,
    KEY_z = 122,
    
    // Control keys
    KEY_ENTER = 0x100,
    KEY_TAB,
    KEY_BACKSPACE,
    KEY_ESCAPE,
    KEY_DELETE,
    KEY_INSERT,
    
    // Navigation keys
    KEY_UP,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    KEY_HOME,
    KEY_END,
    KEY_PAGE_UP,
    KEY_PAGE_DOWN,
    
    // Function keys
    KEY_F1,
    KEY_F2,
    KEY_F3,
    KEY_F4,
    KEY_F5,
    KEY_F6,
    KEY_F7,
    KEY_F8,
    KEY_F9,
    KEY_F10,
    KEY_F11,
    KEY_F12,
    KEY_F13,
    KEY_F14,
    KEY_F15,
    KEY_F16,
    KEY_F17,
    KEY_F18,
    KEY_F19,
    KEY_F20,
    
    // Keypad
    KEY_KP_0,
    KEY_KP_1,
    KEY_KP_2,
    KEY_KP_3,
    KEY_KP_4,
    KEY_KP_5,
    KEY_KP_6,
    KEY_KP_7,
    KEY_KP_8,
    KEY_KP_9,
    KEY_KP_DECIMAL,
    KEY_KP_DIVIDE,
    KEY_KP_MULTIPLY,
    KEY_KP_SUBTRACT,
    KEY_KP_ADD,
    KEY_KP_ENTER,
    
    // Special
    KEY_PRINT_SCREEN,
    KEY_PAUSE,
    KEY_MENU,
    
    KEY_MAX
} nx_key_t;

// Modifier keys
typedef enum {
    MOD_NONE  = 0,
    MOD_SHIFT = 1 << 0,
    MOD_CTRL  = 1 << 1,
    MOD_ALT   = 1 << 2,
    MOD_SUPER = 1 << 3,  // Windows/Command key
    MOD_CAPS  = 1 << 4,
    MOD_NUM   = 1 << 5
} nx_mod_t;

// Mouse buttons
typedef enum {
    MOUSE_NONE = 0,
    MOUSE_LEFT = 1,
    MOUSE_MIDDLE = 2,
    MOUSE_RIGHT = 3,
    MOUSE_SCROLL_UP = 4,
    MOUSE_SCROLL_DOWN = 5,
    MOUSE_BUTTON_4 = 6,
    MOUSE_BUTTON_5 = 7,
    MOUSE_BUTTON_6 = 8,
    MOUSE_BUTTON_7 = 9
} nx_mouse_button_t;

// Event types
typedef enum {
    EVENT_NONE = 0,
    EVENT_KEY_PRESS,
    EVENT_KEY_RELEASE,
    EVENT_KEY_REPEAT,
    EVENT_MOUSE_PRESS,
    EVENT_MOUSE_RELEASE,
    EVENT_MOUSE_MOVE,
    EVENT_MOUSE_SCROLL,
    EVENT_MOUSE_DRAG,
    EVENT_RESIZE,
    EVENT_FOCUS_IN,
    EVENT_FOCUS_OUT,
    EVENT_PASTE,
    EVENT_DROP
} nx_event_type_t;

// Input event structure
typedef struct nx_event {
    nx_event_type_t type;
    uint64_t timestamp;  // Microseconds since epoch
    
    union {
        struct {
            nx_key_t key;
            nx_mod_t modifiers;
            char utf8[5];  // UTF-8 character representation
            bool is_repeat;
            int repeat_count;
        } keyboard;
        
        struct {
            int x, y;  // Position
            int dx, dy;  // Delta for motion
            nx_mouse_button_t button;
            nx_mod_t modifiers;
            int click_count;  // For double/triple clicks
        } mouse;
        
        struct {
            int width, height;
            int old_width, old_height;
        } resize;
        
        struct {
            char *text;
            size_t length;
        } paste;
    } data;
    
    void *user_data;
} nx_event_t;

// Callback types
typedef void (*nx_event_handler_t)(const nx_event_t *event);
typedef void (*nx_hotkey_handler_t)(void);
typedef bool (*nx_input_filter_t)(nx_event_t *event);  // Return false to block event

// Hotkey binding
typedef struct {
    char *key_sequence;  // e.g., "Ctrl+Shift+S"
    nx_key_t key;
    nx_mod_t modifiers;
    nx_hotkey_handler_t handler;
    void *user_data;
    bool enabled;
} nx_hotkey_t;

// Input statistics
typedef struct {
    uint64_t total_events;
    uint64_t key_presses;
    uint64_t mouse_clicks;
    uint64_t mouse_moves;
    double keys_per_second;
    double clicks_per_second;
    uint64_t last_activity_time;
    
    // Key frequency analysis
    uint32_t key_frequency[KEY_MAX];
    uint32_t key_combinations[NX_MAX_HOTKEYS];
    
    // Timing analysis
    double average_key_interval;
    double average_click_interval;
    uint64_t fastest_key_sequence_time;
    uint64_t slowest_key_sequence_time;
} nx_input_stats_t;

// Macro recording
typedef struct {
    nx_event_t *events;
    size_t event_count;
    size_t capacity;
    uint64_t start_time;
    uint64_t duration;
    bool is_recording;
    bool is_playing;
    float playback_speed;
} nx_macro_t;

// Input history
typedef struct {
    nx_event_t *events;
    size_t count;
    size_t capacity;
    size_t current_index;  // For navigation
} nx_history_t;

// Global input state
typedef struct {
    bool initialized;
    bool running;
    
    // Terminal state
    struct termios original_termios;
    bool raw_mode_enabled;
    bool mouse_tracking_enabled;
    
    // Event handling
    nx_event_handler_t event_handlers[32];
    size_t handler_count;
    
    nx_input_filter_t filters[32];
    size_t filter_count;
    
    // Hotkeys
    nx_hotkey_t hotkeys[NX_MAX_HOTKEYS];
    size_t hotkey_count;
    
    // State tracking
    bool keys_pressed[KEY_MAX];
    nx_mod_t current_modifiers;
    int mouse_x, mouse_y;
    bool mouse_buttons[10];
    
    // Features
    nx_macro_t macro_recorder;
    nx_history_t history;
    nx_input_stats_t stats;
    
    // Threading
    pthread_t input_thread;
    pthread_mutex_t event_mutex;
    pthread_cond_t event_cond;
    
    // Event queue
    nx_event_t *event_queue;
    size_t queue_head;
    size_t queue_tail;
    size_t queue_capacity;
    
    // Configuration
    bool echo_enabled;
    bool capture_mouse;
    bool capture_paste;
    bool auto_repeat;
    int repeat_delay_ms;
    int repeat_rate_ms;
    double double_click_time;
    
} nx_input_state_t;

static nx_input_state_t nx_input = {
    .initialized = false,
    .running = false,
    .double_click_time = 0.5,
    .repeat_delay_ms = 500,
    .repeat_rate_ms = 30,
    .queue_capacity = 1024
};

/* ========== Terminal Control ========== */

static void nx_enable_raw_mode(void) {
    if (nx_input.raw_mode_enabled) return;
    
    tcgetattr(STDIN_FILENO, &nx_input.original_termios);
    
    struct termios raw = nx_input.original_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    // Keep ISIG to allow Ctrl+C to work normally
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    
    // Make stdin non-blocking
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    
    nx_input.raw_mode_enabled = true;
}

static void nx_disable_raw_mode(void) {
    if (!nx_input.raw_mode_enabled) return;
    
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &nx_input.original_termios);
    nx_input.raw_mode_enabled = false;
}

static void nx_enable_mouse_tracking(void) {
    if (nx_input.mouse_tracking_enabled) return;
    
    // Enable various mouse tracking modes
    printf("\x1b[?1000h");  // Basic mouse tracking
    printf("\x1b[?1002h");  // Mouse motion tracking
    printf("\x1b[?1003h");  // All mouse tracking
    printf("\x1b[?1006h");  // SGR extended mode
    printf("\x1b[?1015h");  // URXVT extended mode
    fflush(stdout);
    
    nx_input.mouse_tracking_enabled = true;
}

static void nx_disable_mouse_tracking(void) {
    if (!nx_input.mouse_tracking_enabled) return;
    
    printf("\x1b[?1000l");
    printf("\x1b[?1002l");
    printf("\x1b[?1003l");
    printf("\x1b[?1006l");
    printf("\x1b[?1015l");
    fflush(stdout);
    
    nx_input.mouse_tracking_enabled = false;
}

/* ========== Event Queue ========== */

static bool nx_push_event(const nx_event_t *event) {
    pthread_mutex_lock(&nx_input.event_mutex);
    
    size_t next_tail = (nx_input.queue_tail + 1) % nx_input.queue_capacity;
    if (next_tail == nx_input.queue_head) {
        pthread_mutex_unlock(&nx_input.event_mutex);
        return false;  // Queue full
    }
    
    nx_input.event_queue[nx_input.queue_tail] = *event;
    nx_input.queue_tail = next_tail;
    
    pthread_cond_signal(&nx_input.event_cond);
    pthread_mutex_unlock(&nx_input.event_mutex);
    
    return true;
}

static bool nx_pop_event(nx_event_t *event) {
    pthread_mutex_lock(&nx_input.event_mutex);
    
    if (nx_input.queue_head == nx_input.queue_tail) {
        pthread_mutex_unlock(&nx_input.event_mutex);
        return false;  // Queue empty
    }
    
    *event = nx_input.event_queue[nx_input.queue_head];
    nx_input.queue_head = (nx_input.queue_head + 1) % nx_input.queue_capacity;
    
    pthread_mutex_unlock(&nx_input.event_mutex);
    return true;
}

/* ========== Key Parsing ========== */

static const struct {
    const char *sequence;
    nx_key_t key;
} nx_key_sequences[] = {
    // Arrow keys
    {"\x1b[A", KEY_UP},
    {"\x1b[B", KEY_DOWN},
    {"\x1b[C", KEY_RIGHT},
    {"\x1b[D", KEY_LEFT},
    
    // Function keys
    {"\x1bOP", KEY_F1},
    {"\x1bOQ", KEY_F2},
    {"\x1bOR", KEY_F3},
    {"\x1bOS", KEY_F4},
    {"\x1b[15~", KEY_F5},
    {"\x1b[17~", KEY_F6},
    {"\x1b[18~", KEY_F7},
    {"\x1b[19~", KEY_F8},
    {"\x1b[20~", KEY_F9},
    {"\x1b[21~", KEY_F10},
    {"\x1b[23~", KEY_F11},
    {"\x1b[24~", KEY_F12},
    
    // Navigation keys
    {"\x1b[H", KEY_HOME},
    {"\x1b[F", KEY_END},
    {"\x1b[2~", KEY_INSERT},
    {"\x1b[3~", KEY_DELETE},
    {"\x1b[5~", KEY_PAGE_UP},
    {"\x1b[6~", KEY_PAGE_DOWN},
    
    // Modified arrow keys (Ctrl)
    {"\x1b[1;5A", KEY_UP},
    {"\x1b[1;5B", KEY_DOWN},
    {"\x1b[1;5C", KEY_RIGHT},
    {"\x1b[1;5D", KEY_LEFT},
    
    {NULL, KEY_UNKNOWN}
};

static nx_key_t nx_parse_key_sequence(const char *seq, nx_mod_t *modifiers) {
    *modifiers = MOD_NONE;
    
    // Check for modifier sequences
    if (strstr(seq, ";2")) *modifiers |= MOD_SHIFT;
    if (strstr(seq, ";3")) *modifiers |= MOD_ALT;
    if (strstr(seq, ";4")) *modifiers |= MOD_SHIFT | MOD_ALT;
    if (strstr(seq, ";5")) *modifiers |= MOD_CTRL;
    if (strstr(seq, ";6")) *modifiers |= MOD_SHIFT | MOD_CTRL;
    if (strstr(seq, ";7")) *modifiers |= MOD_ALT | MOD_CTRL;
    if (strstr(seq, ";8")) *modifiers |= MOD_SHIFT | MOD_ALT | MOD_CTRL;
    
    // Find matching sequence
    for (int i = 0; nx_key_sequences[i].sequence != NULL; i++) {
        if (strncmp(seq, nx_key_sequences[i].sequence, strlen(nx_key_sequences[i].sequence)) == 0) {
            return nx_key_sequences[i].key;
        }
    }
    
    return KEY_UNKNOWN;
}

/* ========== Mouse Parsing ========== */

static bool nx_parse_mouse_sgr(const char *seq, nx_event_t *event) {
    // SGR format: \x1b[<button;x;y(M or m)
    int button, x, y;
    char release;
    
    if (sscanf(seq, "\x1b[<%d;%d;%d%c", &button, &x, &y, &release) == 4) {
        event->type = (release == 'M') ? EVENT_MOUSE_PRESS : EVENT_MOUSE_RELEASE;
        event->data.mouse.x = x - 1;
        event->data.mouse.y = y - 1;
        
        // Decode button
        if (button & 32) {
            event->type = EVENT_MOUSE_MOVE;
        }
        
        switch (button & 3) {
            case 0: event->data.mouse.button = MOUSE_LEFT; break;
            case 1: event->data.mouse.button = MOUSE_MIDDLE; break;
            case 2: event->data.mouse.button = MOUSE_RIGHT; break;
            case 3: event->data.mouse.button = MOUSE_NONE; break;
        }
        
        // Scroll wheel
        if (button == 64) {
            event->type = EVENT_MOUSE_SCROLL;
            event->data.mouse.button = MOUSE_SCROLL_UP;
        } else if (button == 65) {
            event->type = EVENT_MOUSE_SCROLL;
            event->data.mouse.button = MOUSE_SCROLL_DOWN;
        }
        
        // Modifiers
        event->data.mouse.modifiers = MOD_NONE;
        if (button & 4) event->data.mouse.modifiers |= MOD_SHIFT;
        if (button & 8) event->data.mouse.modifiers |= MOD_ALT;
        if (button & 16) event->data.mouse.modifiers |= MOD_CTRL;
        
        return true;
    }
    
    return false;
}

/* ========== Input Processing ========== */

static uint64_t nx_get_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000ULL + ts.tv_nsec / 1000;
}

static void nx_process_key_event(char ch, const char *seq, size_t seq_len) {
    nx_event_t event = {0};
    event.timestamp = nx_get_time_us();
    
    nx_mod_t modifiers = MOD_NONE;
    nx_key_t key = KEY_UNKNOWN;
    
    if (seq_len > 1 && seq[0] == '\x1b') {
        // Escape sequence
        key = nx_parse_key_sequence(seq, &modifiers);
    } else if (ch == '\x1b') {
        key = KEY_ESCAPE;
    } else if (ch == '\n' || ch == '\r') {
        key = KEY_ENTER;
    } else if (ch == '\t') {
        key = KEY_TAB;
    } else if (ch == 127 || ch == '\b') {
        key = KEY_BACKSPACE;
    } else if (ch >= 1 && ch <= 26) {
        // Ctrl+A through Ctrl+Z
        key = KEY_a + (ch - 1);
        modifiers |= MOD_CTRL;
    } else if (ch >= 32 && ch <= 126) {
        // Printable ASCII
        key = ch;
    }
    
    if (key != KEY_UNKNOWN) {
        event.type = EVENT_KEY_PRESS;
        event.data.keyboard.key = key;
        event.data.keyboard.modifiers = modifiers | nx_input.current_modifiers;
        
        // Set UTF-8 representation
        if (ch >= 32 && ch <= 126) {
            event.data.keyboard.utf8[0] = ch;
            event.data.keyboard.utf8[1] = '\0';
        }
        
        // Check for repeat
        if (nx_input.keys_pressed[key]) {
            event.data.keyboard.is_repeat = true;
            event.type = EVENT_KEY_REPEAT;
        } else {
            nx_input.keys_pressed[key] = true;
        }
        
        // Update statistics
        nx_input.stats.key_presses++;
        nx_input.stats.key_frequency[key]++;
        
        nx_push_event(&event);
    }
}

static void *nx_input_thread(void *arg) {
    (void)arg;
    
    char buffer[NX_INPUT_BUFFER_SIZE];
    size_t buffer_pos = 0;
    
    while (nx_input.running) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        
        struct timeval timeout = {0, 10000};  // 10ms timeout
        
        if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &timeout) > 0) {
            char ch;
            ssize_t n = read(STDIN_FILENO, &ch, 1);
            
            if (n > 0) {
                buffer[buffer_pos++] = ch;
                
                // Check for complete sequences
                if (ch == '\x1b') {
                    // Start of escape sequence, wait for more
                    usleep(1000);  // 1ms to collect sequence
                    
                    while (read(STDIN_FILENO, &ch, 1) > 0 && buffer_pos < NX_INPUT_BUFFER_SIZE - 1) {
                        buffer[buffer_pos++] = ch;
                        
                        // Check for mouse sequence
                        if (buffer[0] == '\x1b' && buffer[1] == '[' && buffer[2] == '<') {
                            if (ch == 'M' || ch == 'm') {
                                buffer[buffer_pos] = '\0';
                                nx_event_t mouse_event = {0};
                                if (nx_parse_mouse_sgr(buffer, &mouse_event)) {
                                    mouse_event.timestamp = nx_get_time_us();
                                    
                                    // Track mouse position
                                    nx_input.mouse_x = mouse_event.data.mouse.x;
                                    nx_input.mouse_y = mouse_event.data.mouse.y;
                                    
                                    // Update stats
                                    if (mouse_event.type == EVENT_MOUSE_PRESS) {
                                        nx_input.stats.mouse_clicks++;
                                    }
                                    
                                    nx_push_event(&mouse_event);
                                }
                                buffer_pos = 0;
                                break;
                            }
                        }
                    }
                    
                    if (buffer_pos > 0) {
                        buffer[buffer_pos] = '\0';
                        nx_process_key_event(buffer[0], buffer, buffer_pos);
                        buffer_pos = 0;
                    }
                } else {
                    // Regular character
                    nx_process_key_event(ch, buffer, 1);
                    buffer_pos = 0;
                }
            }
        }
        
        // Update statistics
        uint64_t now = nx_get_time_us();
        double elapsed = (now - nx_input.stats.last_activity_time) / 1000000.0;
        if (elapsed > 1.0) {
            nx_input.stats.keys_per_second = nx_input.stats.key_presses / elapsed;
            nx_input.stats.clicks_per_second = nx_input.stats.mouse_clicks / elapsed;
            nx_input.stats.last_activity_time = now;
        }
    }
    
    return NULL;
}

/* ========== History Management ========== */

static void nx_history_add(const nx_event_t *event) {
    if (nx_input.history.count >= nx_input.history.capacity) {
        // Shift history
        memmove(nx_input.history.events, nx_input.history.events + 1,
                (nx_input.history.capacity - 1) * sizeof(nx_event_t));
        nx_input.history.count = nx_input.history.capacity - 1;
    }
    
    nx_input.history.events[nx_input.history.count++] = *event;
    nx_input.history.current_index = nx_input.history.count;
}

nx_event_t *nx_history_get_previous(void) {
    if (nx_input.history.current_index > 0) {
        nx_input.history.current_index--;
        return &nx_input.history.events[nx_input.history.current_index];
    }
    return NULL;
}

nx_event_t *nx_history_get_next(void) {
    if (nx_input.history.current_index < nx_input.history.count - 1) {
        nx_input.history.current_index++;
        return &nx_input.history.events[nx_input.history.current_index];
    }
    return NULL;
}

/* ========== Hotkey Management ========== */

static bool nx_parse_key_string(const char *str, nx_key_t *key, nx_mod_t *modifiers) {
    *modifiers = MOD_NONE;
    
    // Parse modifiers
    if (strstr(str, "Ctrl+") || strstr(str, "ctrl+")) {
        *modifiers |= MOD_CTRL;
        str = strchr(str, '+') + 1;
    }
    if (strstr(str, "Alt+") || strstr(str, "alt+")) {
        *modifiers |= MOD_ALT;
        str = strchr(str, '+') + 1;
    }
    if (strstr(str, "Shift+") || strstr(str, "shift+")) {
        *modifiers |= MOD_SHIFT;
        str = strchr(str, '+') + 1;
    }
    if (strstr(str, "Super+") || strstr(str, "super+")) {
        *modifiers |= MOD_SUPER;
        str = strchr(str, '+') + 1;
    }
    
    // Parse key
    if (strlen(str) == 1) {
        *key = str[0];
        return true;
    } else if (strcasecmp(str, "space") == 0) {
        *key = KEY_SPACE;
    } else if (strcasecmp(str, "enter") == 0) {
        *key = KEY_ENTER;
    } else if (strcasecmp(str, "tab") == 0) {
        *key = KEY_TAB;
    } else if (strcasecmp(str, "escape") == 0 || strcasecmp(str, "esc") == 0) {
        *key = KEY_ESCAPE;
    } else if (strcasecmp(str, "backspace") == 0) {
        *key = KEY_BACKSPACE;
    } else if (strcasecmp(str, "delete") == 0) {
        *key = KEY_DELETE;
    } else if (strcasecmp(str, "up") == 0) {
        *key = KEY_UP;
    } else if (strcasecmp(str, "down") == 0) {
        *key = KEY_DOWN;
    } else if (strcasecmp(str, "left") == 0) {
        *key = KEY_LEFT;
    } else if (strcasecmp(str, "right") == 0) {
        *key = KEY_RIGHT;
    } else if (str[0] == 'F' || str[0] == 'f') {
        int fnum = atoi(str + 1);
        if (fnum >= 1 && fnum <= 20) {
            *key = KEY_F1 + (fnum - 1);
        } else {
            return false;
        }
    } else {
        return false;
    }
    
    return true;
}

bool nx_bind_key(const char *key_sequence, nx_hotkey_handler_t handler) {
    if (nx_input.hotkey_count >= NX_MAX_HOTKEYS) return false;
    
    nx_key_t key;
    nx_mod_t modifiers;
    
    if (!nx_parse_key_string(key_sequence, &key, &modifiers)) {
        return false;
    }
    
    nx_hotkey_t *hotkey = &nx_input.hotkeys[nx_input.hotkey_count++];
    hotkey->key_sequence = strdup(key_sequence);
    hotkey->key = key;
    hotkey->modifiers = modifiers;
    hotkey->handler = handler;
    hotkey->enabled = true;
    
    return true;
}

bool nx_unbind_key(const char *key_sequence) {
    for (size_t i = 0; i < nx_input.hotkey_count; i++) {
        if (strcmp(nx_input.hotkeys[i].key_sequence, key_sequence) == 0) {
            free(nx_input.hotkeys[i].key_sequence);
            
            // Shift remaining hotkeys
            memmove(&nx_input.hotkeys[i], &nx_input.hotkeys[i + 1],
                    (nx_input.hotkey_count - i - 1) * sizeof(nx_hotkey_t));
            nx_input.hotkey_count--;
            return true;
        }
    }
    return false;
}

/* ========== Macro Recording ========== */

void nx_start_macro_recording(void) {
    nx_macro_t *macro = &nx_input.macro_recorder;
    
    if (macro->is_recording) return;
    
    macro->event_count = 0;
    macro->start_time = nx_get_time_us();
    macro->is_recording = true;
}

void nx_stop_macro_recording(void) {
    nx_macro_t *macro = &nx_input.macro_recorder;
    
    if (!macro->is_recording) return;
    
    macro->duration = nx_get_time_us() - macro->start_time;
    macro->is_recording = false;
}

void nx_play_macro(float speed) {
    nx_macro_t *macro = &nx_input.macro_recorder;
    
    if (macro->is_playing || macro->event_count == 0) return;
    
    macro->is_playing = true;
    macro->playback_speed = speed;
    
    // Play back events in a separate thread
    // TODO: Implement macro playback thread
    
    macro->is_playing = false;
}

/* ========== Event Handling ========== */

void nx_add_event_handler(nx_event_handler_t handler) {
    if (nx_input.handler_count < 32) {
        nx_input.event_handlers[nx_input.handler_count++] = handler;
    }
}

void nx_add_input_filter(nx_input_filter_t filter) {
    if (nx_input.filter_count < 32) {
        nx_input.filters[nx_input.filter_count++] = filter;
    }
}

static void nx_dispatch_event(nx_event_t *event) {
    // Apply filters
    for (size_t i = 0; i < nx_input.filter_count; i++) {
        if (!nx_input.filters[i](event)) {
            return;  // Event filtered out
        }
    }
    
    // Add to history
    nx_history_add(event);
    
    // Record macro if active
    if (nx_input.macro_recorder.is_recording) {
        if (nx_input.macro_recorder.event_count < nx_input.macro_recorder.capacity) {
            nx_input.macro_recorder.events[nx_input.macro_recorder.event_count++] = *event;
        }
    }
    
    // Check hotkeys
    if (event->type == EVENT_KEY_PRESS) {
        for (size_t i = 0; i < nx_input.hotkey_count; i++) {
            nx_hotkey_t *hotkey = &nx_input.hotkeys[i];
            if (hotkey->enabled &&
                hotkey->key == event->data.keyboard.key &&
                hotkey->modifiers == event->data.keyboard.modifiers) {
                hotkey->handler();
                return;  // Consume event
            }
        }
    }
    
    // Dispatch to handlers
    for (size_t i = 0; i < nx_input.handler_count; i++) {
        nx_input.event_handlers[i](event);
    }
    
    // Update statistics
    nx_input.stats.total_events++;
}

/* ========== Main API ========== */

bool nx_input_init(void) {
    if (nx_input.initialized) return true;
    
    // Initialize event queue
    nx_input.event_queue = calloc(nx_input.queue_capacity, sizeof(nx_event_t));
    if (!nx_input.event_queue) return false;
    
    // Initialize history
    nx_input.history.capacity = NX_MAX_INPUT_HISTORY;
    nx_input.history.events = calloc(nx_input.history.capacity, sizeof(nx_event_t));
    
    // Initialize macro recorder
    nx_input.macro_recorder.capacity = NX_MAX_MACRO_SIZE;
    nx_input.macro_recorder.events = calloc(nx_input.macro_recorder.capacity, sizeof(nx_event_t));
    
    // Initialize mutexes
    pthread_mutex_init(&nx_input.event_mutex, NULL);
    pthread_cond_init(&nx_input.event_cond, NULL);
    
    // Enable raw mode and mouse tracking
    nx_enable_raw_mode();
    if (nx_input.capture_mouse) {
        nx_enable_mouse_tracking();
    }
    
    // Start input thread
    nx_input.running = true;
    pthread_create(&nx_input.input_thread, NULL, nx_input_thread, NULL);
    
    nx_input.initialized = true;
    nx_input.stats.last_activity_time = nx_get_time_us();
    
    return true;
}

void nx_input_cleanup(void) {
    if (!nx_input.initialized) return;
    
    // Stop input thread
    nx_input.running = false;
    pthread_join(nx_input.input_thread, NULL);
    
    // Restore terminal
    nx_disable_mouse_tracking();
    nx_disable_raw_mode();
    
    // Free memory
    free(nx_input.event_queue);
    free(nx_input.history.events);
    free(nx_input.macro_recorder.events);
    
    // Free hotkeys
    for (size_t i = 0; i < nx_input.hotkey_count; i++) {
        free(nx_input.hotkeys[i].key_sequence);
    }
    
    // Destroy mutexes
    pthread_mutex_destroy(&nx_input.event_mutex);
    pthread_cond_destroy(&nx_input.event_cond);
    
    nx_input.initialized = false;
}

bool nx_poll_event(nx_event_t *event) {
    return nx_pop_event(event);
}

bool nx_wait_event(nx_event_t *event) {
    pthread_mutex_lock(&nx_input.event_mutex);
    
    while (nx_input.queue_head == nx_input.queue_tail && nx_input.running) {
        pthread_cond_wait(&nx_input.event_cond, &nx_input.event_mutex);
    }
    
    pthread_mutex_unlock(&nx_input.event_mutex);
    
    return nx_pop_event(event);
}

void nx_input_loop(void) {
    nx_event_t event;
    
    while (nx_input.running) {
        if (nx_wait_event(&event)) {
            nx_dispatch_event(&event);
        }
    }
}

/* ========== Configuration ========== */

void nx_set_mouse_capture(bool enable) {
    nx_input.capture_mouse = enable;
    if (nx_input.initialized) {
        if (enable) {
            nx_enable_mouse_tracking();
        } else {
            nx_disable_mouse_tracking();
        }
    }
}

void nx_set_echo(bool enable) {
    nx_input.echo_enabled = enable;
}

void nx_set_auto_repeat(bool enable, int delay_ms, int rate_ms) {
    nx_input.auto_repeat = enable;
    nx_input.repeat_delay_ms = delay_ms;
    nx_input.repeat_rate_ms = rate_ms;
}

void nx_set_double_click_time(double seconds) {
    nx_input.double_click_time = seconds;
}

/* ========== Statistics ========== */

nx_input_stats_t nx_get_input_stats(void) {
    return nx_input.stats;
}

void nx_reset_input_stats(void) {
    memset(&nx_input.stats, 0, sizeof(nx_input_stats_t));
    nx_input.stats.last_activity_time = nx_get_time_us();
}

/* ========== Utility Functions ========== */

const char *nx_key_to_string(nx_key_t key) {
    static char buffer[32];
    
    // Handle special keys first
    switch (key) {
        case KEY_SPACE: return "Space";
        case KEY_ENTER: return "Enter";
        case KEY_TAB: return "Tab";
        case KEY_BACKSPACE: return "Backspace";
        case KEY_ESCAPE: return "Escape";
        case KEY_DELETE: return "Delete";
        case KEY_UP: return "Up";
        case KEY_DOWN: return "Down";
        case KEY_LEFT: return "Left";
        case KEY_RIGHT: return "Right";
        case KEY_HOME: return "Home";
        case KEY_END: return "End";
        case KEY_PAGE_UP: return "PageUp";
        case KEY_PAGE_DOWN: return "PageDown";
        case KEY_INSERT: return "Insert";
        case KEY_F1: return "F1";
        case KEY_F2: return "F2";
        case KEY_F3: return "F3";
        case KEY_F4: return "F4";
        case KEY_F5: return "F5";
        case KEY_F6: return "F6";
        case KEY_F7: return "F7";
        case KEY_F8: return "F8";
        case KEY_F9: return "F9";
        case KEY_F10: return "F10";
        case KEY_F11: return "F11";
        case KEY_F12: return "F12";
    }
    
    // Handle printable ASCII characters
    if (key >= 32 && key <= 126) {
        snprintf(buffer, sizeof(buffer), "%c", (char)key);
        return buffer;
    }
    
    // Default
    snprintf(buffer, sizeof(buffer), "Key_%d", key);
    return buffer;
}

const char *nx_modifiers_to_string(nx_mod_t modifiers) {
    static char buffer[64];
    buffer[0] = '\0';
    
    if (modifiers & MOD_CTRL) strcat(buffer, "Ctrl+");
    if (modifiers & MOD_ALT) strcat(buffer, "Alt+");
    if (modifiers & MOD_SHIFT) strcat(buffer, "Shift+");
    if (modifiers & MOD_SUPER) strcat(buffer, "Super+");
    
    // Remove trailing '+'
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '+') {
        buffer[len - 1] = '\0';
    }
    
    return buffer;
}

void nx_simulate_key(nx_key_t key, nx_mod_t modifiers) {
    nx_event_t event = {0};
    event.type = EVENT_KEY_PRESS;
    event.timestamp = nx_get_time_us();
    event.data.keyboard.key = key;
    event.data.keyboard.modifiers = modifiers;
    
    nx_push_event(&event);
}

void nx_simulate_mouse_click(int x, int y, nx_mouse_button_t button) {
    nx_event_t event = {0};
    event.type = EVENT_MOUSE_PRESS;
    event.timestamp = nx_get_time_us();
    event.data.mouse.x = x;
    event.data.mouse.y = y;
    event.data.mouse.button = button;
    
    nx_push_event(&event);
    
    // Simulate release
    event.type = EVENT_MOUSE_RELEASE;
    event.timestamp = nx_get_time_us() + 100000;  // 100ms later
    nx_push_event(&event);
}

#ifdef __cplusplus
}
#endif

#endif // NEXT_INPUT_H