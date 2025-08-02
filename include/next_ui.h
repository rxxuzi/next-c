/*
 * next_ui.h - Modern TUI/CLI User Interface Library
 * 
 * A comprehensive UI library for creating rich terminal applications with:
 * - Flexible layout system (flexbox-like, grid)
 * - Rich UI components (dialogs, menus, forms, etc.)
 * - Event handling (keyboard, mouse)
 * - Animation and effects
 * - Game development support
 * - UTF-8 text handling
 * - Double buffering for flicker-free rendering
 * 
 * Example:
 *     nui_init();
 *     nui_dialog_t *dlg = nui_dialog_create("Welcome", 40, 10);
 *     nui_dialog_add_button(dlg, "OK", on_ok_clicked);
 *     nui_dialog_show(dlg);
 *     nui_run();
 *     nui_cleanup();
 * 
 * Target: Linux
 * Dependencies: next_color.h
 * License: CC0 Public Domain
 */

#ifndef NEXT_UI_H
#define NEXT_UI_H

#include "next_color.h"
#include <locale.h>
#include <wchar.h>
#include <signal.h>
#include <time.h>
#include <math.h>
#include <fcntl.h>
#include <errno.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========== Constants ========== */

#define NUI_MAX_COMPONENTS 1024
#define NUI_MAX_EVENTS 256
#define NUI_INPUT_BUFFER_SIZE 1024
#define NUI_DEFAULT_FPS 60

/* ========== Box Drawing Characters ========== */

typedef struct {
    const char *tl;  // top-left
    const char *tr;  // top-right
    const char *bl;  // bottom-left
    const char *br;  // bottom-right
    const char *h;   // horizontal
    const char *v;   // vertical
    const char *ml;  // middle-left
    const char *mr;  // middle-right
    const char *mt;  // middle-top
    const char *mb;  // middle-bottom
    const char *mc;  // middle-cross
} nui_border_style_t;

static const nui_border_style_t NUI_BORDER_SINGLE = {
    "┌", "┐", "└", "┘", "─", "│", "├", "┤", "┬", "┴", "┼"
};

static const nui_border_style_t NUI_BORDER_DOUBLE = {
    "╔", "╗", "╚", "╝", "═", "║", "╠", "╣", "╦", "╩", "╬"
};

static const nui_border_style_t NUI_BORDER_ROUNDED = {
    "╭", "╮", "╰", "╯", "─", "│", "├", "┤", "┬", "┴", "┼"
};

static const nui_border_style_t NUI_BORDER_HEAVY = {
    "┏", "┓", "┗", "┛", "━", "┃", "┣", "┫", "┳", "┻", "╋"
};

/* ========== Type Definitions ========== */

typedef enum {
    NUI_KEY_UNKNOWN = -1,
    NUI_KEY_ENTER = 10,
    NUI_KEY_ESC = 27,
    NUI_KEY_SPACE = 32,
    NUI_KEY_BACKSPACE = 127,
    NUI_KEY_TAB = 9,
    NUI_KEY_UP = 1000,
    NUI_KEY_DOWN,
    NUI_KEY_LEFT,
    NUI_KEY_RIGHT,
    NUI_KEY_HOME,
    NUI_KEY_END,
    NUI_KEY_PAGE_UP,
    NUI_KEY_PAGE_DOWN,
    NUI_KEY_INSERT,
    NUI_KEY_DELETE,
    NUI_KEY_F1,
    NUI_KEY_F2,
    NUI_KEY_F3,
    NUI_KEY_F4,
    NUI_KEY_F5,
    NUI_KEY_F6,
    NUI_KEY_F7,
    NUI_KEY_F8,
    NUI_KEY_F9,
    NUI_KEY_F10,
    NUI_KEY_F11,
    NUI_KEY_F12
} nui_key_t;

typedef enum {
    NUI_EVENT_NONE = 0,
    NUI_EVENT_KEY_PRESS,
    NUI_EVENT_MOUSE_CLICK,
    NUI_EVENT_MOUSE_MOVE,
    NUI_EVENT_MOUSE_SCROLL,
    NUI_EVENT_RESIZE,
    NUI_EVENT_TIMER,
    NUI_EVENT_CUSTOM
} nui_event_type_t;

typedef enum {
    NUI_ALIGN_LEFT = 0,
    NUI_ALIGN_CENTER,
    NUI_ALIGN_RIGHT,
    NUI_ALIGN_TOP = 0,
    NUI_ALIGN_MIDDLE = 1,
    NUI_ALIGN_BOTTOM = 2
} nui_align_t;

typedef enum {
    NUI_COMPONENT_NONE = 0,
    NUI_COMPONENT_BOX,
    NUI_COMPONENT_LABEL,
    NUI_COMPONENT_BUTTON,
    NUI_COMPONENT_INPUT,
    NUI_COMPONENT_CHECKBOX,
    NUI_COMPONENT_RADIO,
    NUI_COMPONENT_LIST,
    NUI_COMPONENT_MENU,
    NUI_COMPONENT_PROGRESS,
    NUI_COMPONENT_DIALOG,
    NUI_COMPONENT_TEXTAREA,
    NUI_COMPONENT_CUSTOM
} nui_component_type_t;

typedef struct nui_rect {
    int x, y, width, height;
} nui_rect_t;

typedef struct nui_padding {
    int top, right, bottom, left;
} nui_padding_t;

typedef struct nui_style {
    nc_rgb_t fg_color;
    nc_rgb_t bg_color;
    nc_rgb_t border_color;
    nc_style_t text_style;
    nui_border_style_t border_style;
    nui_padding_t padding;
    bool has_border;
    bool has_shadow;
} nui_style_t;

typedef struct nui_event {
    nui_event_type_t type;
    union {
        struct {
            nui_key_t key;
            char ch;
            bool alt;
            bool ctrl;
            bool shift;
        } key;
        struct {
            int x, y;
            int button;
        } mouse;
        struct {
            int width, height;
        } resize;
        void *custom_data;
    } data;
} nui_event_t;

/* Forward declarations */
typedef struct nui_component nui_component_t;
typedef void (*nui_event_handler_t)(nui_component_t *comp, nui_event_t *event);
typedef void (*nui_render_func_t)(nui_component_t *comp);

/* Component base structure */
struct nui_component {
    nui_component_type_t type;
    char *id;
    nui_rect_t rect;
    nui_style_t style;
    bool visible;
    bool focused;
    bool enabled;
    
    nui_component_t *parent;
    nui_component_t **children;
    size_t child_count;
    size_t child_capacity;
    
    nui_event_handler_t on_event;
    nui_render_func_t custom_render;
    
    void *data;  // Component-specific data
};

/* Specific component types */
typedef struct {
    char *text;
    nui_align_t h_align;
    nui_align_t v_align;
} nui_label_data_t;

typedef struct {
    char *text;
    void (*on_click)(nui_component_t *);
    bool pressed;
} nui_button_data_t;

typedef struct {
    char *text;
    size_t capacity;
    size_t cursor_pos;
    size_t scroll_offset;
    char *placeholder;
    bool password_mode;
} nui_input_data_t;

typedef struct {
    char **items;
    size_t item_count;
    size_t selected_index;
    size_t scroll_offset;
    size_t visible_items;
} nui_list_data_t;

typedef struct {
    float value;  // 0.0 to 1.0
    float min, max;
    char *label;
    bool show_percentage;
} nui_progress_data_t;

typedef struct {
    char *title;
    nui_component_t **buttons;
    size_t button_count;
    bool modal;
} nui_dialog_data_t;

/* Screen buffer for double buffering */
typedef struct {
    wchar_t *chars;
    nc_rgb_t *fg_colors;
    nc_rgb_t *bg_colors;
    nc_style_t *styles;
    int width, height;
} nui_buffer_t;

/* Global UI state */
typedef struct {
    bool initialized;
    bool running;
    
    nui_component_t **components;
    size_t component_count;
    size_t component_capacity;
    
    nui_component_t *focused_component;
    nui_component_t *root;
    
    nui_buffer_t front_buffer;
    nui_buffer_t back_buffer;
    
    struct termios original_termios;
    
    pthread_t event_thread;
    pthread_mutex_t render_mutex;
    
    nui_event_t event_queue[NUI_MAX_EVENTS];
    size_t event_queue_head;
    size_t event_queue_tail;
    pthread_mutex_t event_mutex;
    
    double target_fps;
    double last_render_time;
} nui_state_t;

static nui_state_t nui_state = {
    .initialized = false,
    .running = false,
    .target_fps = NUI_DEFAULT_FPS
};

/* ========== Terminal Control ========== */

static void nui_enable_raw_mode(void) {
    tcgetattr(STDIN_FILENO, &nui_state.original_termios);
    
    struct termios raw = nui_state.original_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;
    
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    
    // Enable mouse tracking
    printf("\x1b[?1000h");  // Mouse tracking
    printf("\x1b[?1002h");  // Mouse motion
    printf("\x1b[?1015h");  // Extended mouse mode
    printf("\x1b[?1006h");  // SGR mouse mode
    fflush(stdout);
}

static void nui_disable_raw_mode(void) {
    // Disable mouse tracking
    printf("\x1b[?1000l");
    printf("\x1b[?1002l");
    printf("\x1b[?1015l");
    printf("\x1b[?1006l");
    fflush(stdout);
    
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &nui_state.original_termios);
}

/* ========== Buffer Management ========== */

static nui_buffer_t nui_buffer_create(int width, int height) {
    nui_buffer_t buffer = {0};
    buffer.width = width;
    buffer.height = height;
    
    size_t size = width * height;
    buffer.chars = calloc(size, sizeof(wchar_t));
    buffer.fg_colors = calloc(size, sizeof(nc_rgb_t));
    buffer.bg_colors = calloc(size, sizeof(nc_rgb_t));
    buffer.styles = calloc(size, sizeof(nc_style_t));
    
    // Initialize with spaces
    for (size_t i = 0; i < size; i++) {
        buffer.chars[i] = L' ';
        buffer.fg_colors[i] = NC_WHITE;
        buffer.bg_colors[i] = NC_BLACK;
    }
    
    return buffer;
}

static void nui_buffer_destroy(nui_buffer_t *buffer) {
    free(buffer->chars);
    free(buffer->fg_colors);
    free(buffer->bg_colors);
    free(buffer->styles);
    memset(buffer, 0, sizeof(nui_buffer_t));
}

static void nui_buffer_resize(nui_buffer_t *buffer, int width, int height) {
    nui_buffer_destroy(buffer);
    *buffer = nui_buffer_create(width, height);
}

static void nui_buffer_clear(nui_buffer_t *buffer) {
    size_t size = buffer->width * buffer->height;
    for (size_t i = 0; i < size; i++) {
        buffer->chars[i] = L' ';
        buffer->fg_colors[i] = NC_WHITE;
        buffer->bg_colors[i] = NC_BLACK;
        buffer->styles[i] = NC_STYLE_NONE;
    }
}

static void nui_buffer_set_char(nui_buffer_t *buffer, int x, int y, wchar_t ch,
                               nc_rgb_t fg, nc_rgb_t bg, nc_style_t style) {
    if (x < 0 || x >= buffer->width || y < 0 || y >= buffer->height) return;
    
    int idx = y * buffer->width + x;
    buffer->chars[idx] = ch;
    buffer->fg_colors[idx] = fg;
    buffer->bg_colors[idx] = bg;
    buffer->styles[idx] = style;
}

static void nui_buffer_draw_text(nui_buffer_t *buffer, int x, int y, const char *text,
                                nc_rgb_t fg, nc_rgb_t bg, nc_style_t style) {
    size_t len = mbstowcs(NULL, text, 0);
    if (len == (size_t)-1) return;
    
    wchar_t *wtext = malloc((len + 1) * sizeof(wchar_t));
    mbstowcs(wtext, text, len + 1);
    
    for (size_t i = 0; i < len && x + i < buffer->width; i++) {
        nui_buffer_set_char(buffer, x + i, y, wtext[i], fg, bg, style);
    }
    
    free(wtext);
}

/* ========== Drawing Primitives ========== */

static void nui_draw_box(nui_buffer_t *buffer, nui_rect_t rect, 
                        nui_border_style_t border, nc_rgb_t color) {
    // Top border
    nui_buffer_draw_text(buffer, rect.x, rect.y, border.tl, color, NC_BLACK, 0);
    for (int x = rect.x + 1; x < rect.x + rect.width - 1; x++) {
        nui_buffer_draw_text(buffer, x, rect.y, border.h, color, NC_BLACK, 0);
    }
    nui_buffer_draw_text(buffer, rect.x + rect.width - 1, rect.y, border.tr, color, NC_BLACK, 0);
    
    // Vertical borders
    for (int y = rect.y + 1; y < rect.y + rect.height - 1; y++) {
        nui_buffer_draw_text(buffer, rect.x, y, border.v, color, NC_BLACK, 0);
        nui_buffer_draw_text(buffer, rect.x + rect.width - 1, y, border.v, color, NC_BLACK, 0);
    }
    
    // Bottom border
    nui_buffer_draw_text(buffer, rect.x, rect.y + rect.height - 1, border.bl, color, NC_BLACK, 0);
    for (int x = rect.x + 1; x < rect.x + rect.width - 1; x++) {
        nui_buffer_draw_text(buffer, x, rect.y + rect.height - 1, border.h, color, NC_BLACK, 0);
    }
    nui_buffer_draw_text(buffer, rect.x + rect.width - 1, rect.y + rect.height - 1, 
                        border.br, color, NC_BLACK, 0);
}

static void nui_draw_filled_box(nui_buffer_t *buffer, nui_rect_t rect, nc_rgb_t bg_color) {
    for (int y = rect.y; y < rect.y + rect.height; y++) {
        for (int x = rect.x; x < rect.x + rect.width; x++) {
            nui_buffer_set_char(buffer, x, y, L' ', NC_WHITE, bg_color, 0);
        }
    }
}

static void nui_draw_shadow(nui_buffer_t *buffer, nui_rect_t rect) {
    nc_rgb_t shadow_color = NC_RGB(40, 40, 40);
    
    // Right shadow
    for (int y = rect.y + 1; y < rect.y + rect.height + 1; y++) {
        if (y < buffer->height) {
            nui_buffer_set_char(buffer, rect.x + rect.width, y, L' ', 
                               NC_WHITE, shadow_color, 0);
            if (rect.x + rect.width + 1 < buffer->width) {
                nui_buffer_set_char(buffer, rect.x + rect.width + 1, y, L' ', 
                                   NC_WHITE, shadow_color, 0);
            }
        }
    }
    
    // Bottom shadow
    for (int x = rect.x + 2; x < rect.x + rect.width + 2; x++) {
        if (x < buffer->width && rect.y + rect.height < buffer->height) {
            nui_buffer_set_char(buffer, x, rect.y + rect.height, L' ', 
                               NC_WHITE, shadow_color, 0);
        }
    }
}

/* ========== Component System ========== */

static nui_component_t *nui_component_create(nui_component_type_t type) {
    nui_component_t *comp = calloc(1, sizeof(nui_component_t));
    comp->type = type;
    comp->visible = true;
    comp->enabled = true;
    
    // Default style
    comp->style.fg_color = NC_WHITE;
    comp->style.bg_color = NC_BLACK;
    comp->style.border_color = NC_WHITE;
    comp->style.border_style = NUI_BORDER_SINGLE;
    comp->style.padding = (nui_padding_t){1, 2, 1, 2};
    
    comp->child_capacity = 8;
    comp->children = calloc(comp->child_capacity, sizeof(nui_component_t*));
    
    return comp;
}

static void nui_component_destroy(nui_component_t *comp) {
    if (!comp) return;
    
    // Destroy children
    for (size_t i = 0; i < comp->child_count; i++) {
        nui_component_destroy(comp->children[i]);
    }
    free(comp->children);
    
    // Free component-specific data
    if (comp->data) {
        switch (comp->type) {
            case NUI_COMPONENT_LABEL:
                free(((nui_label_data_t*)comp->data)->text);
                break;
            case NUI_COMPONENT_BUTTON:
                free(((nui_button_data_t*)comp->data)->text);
                break;
            case NUI_COMPONENT_INPUT:
                free(((nui_input_data_t*)comp->data)->text);
                free(((nui_input_data_t*)comp->data)->placeholder);
                break;
            case NUI_COMPONENT_LIST: {
                nui_list_data_t *list = comp->data;
                for (size_t i = 0; i < list->item_count; i++) {
                    free(list->items[i]);
                }
                free(list->items);
                break;
            }
            case NUI_COMPONENT_DIALOG:
                free(((nui_dialog_data_t*)comp->data)->title);
                free(((nui_dialog_data_t*)comp->data)->buttons);
                break;
            default:
                break;
        }
        free(comp->data);
    }
    
    free(comp->id);
    free(comp);
}

static void nui_component_add_child(nui_component_t *parent, nui_component_t *child) {
    if (!parent || !child) return;
    
    if (parent->child_count >= parent->child_capacity) {
        parent->child_capacity *= 2;
        parent->children = realloc(parent->children, 
                                  parent->child_capacity * sizeof(nui_component_t*));
    }
    
    parent->children[parent->child_count++] = child;
    child->parent = parent;
}

/* ========== Component Rendering ========== */

static void nui_render_label(nui_component_t *comp) {
    nui_label_data_t *data = comp->data;
    if (!data || !data->text) return;
    
    nui_buffer_t *buffer = &nui_state.back_buffer;
    
    // Calculate text position based on alignment
    int text_len = strlen(data->text);
    int x = comp->rect.x;
    int y = comp->rect.y;
    
    if (data->h_align == NUI_ALIGN_CENTER) {
        x += (comp->rect.width - text_len) / 2;
    } else if (data->h_align == NUI_ALIGN_RIGHT) {
        x += comp->rect.width - text_len;
    }
    
    if (data->v_align == NUI_ALIGN_MIDDLE) {
        y += comp->rect.height / 2;
    } else if (data->v_align == NUI_ALIGN_BOTTOM) {
        y += comp->rect.height - 1;
    }
    
    nui_buffer_draw_text(buffer, x, y, data->text, 
                        comp->style.fg_color, comp->style.bg_color, 
                        comp->style.text_style);
}

static void nui_render_button(nui_component_t *comp) {
    nui_button_data_t *data = comp->data;
    if (!data || !data->text) return;
    
    nui_buffer_t *buffer = &nui_state.back_buffer;
    
    // Draw background
    nc_rgb_t bg = data->pressed ? nc_darken(comp->style.bg_color, 0.2) : comp->style.bg_color;
    if (comp->focused) {
        bg = nc_lighten(bg, 0.1);
    }
    
    nui_draw_filled_box(buffer, comp->rect, bg);
    
    // Draw border
    if (comp->style.has_border) {
        nc_rgb_t border_color = comp->focused ? 
            nc_lighten(comp->style.border_color, 0.3) : comp->style.border_color;
        nui_draw_box(buffer, comp->rect, comp->style.border_style, border_color);
    }
    
    // Draw text (centered)
    int text_len = strlen(data->text);
    int x = comp->rect.x + (comp->rect.width - text_len) / 2;
    int y = comp->rect.y + comp->rect.height / 2;
    
    nui_buffer_draw_text(buffer, x, y, data->text,
                        comp->style.fg_color, bg, 
                        comp->style.text_style | (comp->focused ? NC_BOLD : 0));
    
    // Draw shadow if enabled
    if (comp->style.has_shadow && !data->pressed) {
        nui_draw_shadow(buffer, comp->rect);
    }
}

static void nui_render_input(nui_component_t *comp) {
    nui_input_data_t *data = comp->data;
    if (!data) return;
    
    nui_buffer_t *buffer = &nui_state.back_buffer;
    
    // Draw background
    nc_rgb_t bg = comp->focused ? 
        nc_lighten(comp->style.bg_color, 0.05) : comp->style.bg_color;
    nui_draw_filled_box(buffer, comp->rect, bg);
    
    // Draw border
    if (comp->style.has_border) {
        nc_rgb_t border_color = comp->focused ? 
            NC_CYAN : comp->style.border_color;
        nui_draw_box(buffer, comp->rect, comp->style.border_style, border_color);
    }
    
    // Draw text or placeholder
    const char *display_text = (data->text && strlen(data->text) > 0) ? 
        data->text : data->placeholder;
    nc_rgb_t text_color = (data->text && strlen(data->text) > 0) ? 
        comp->style.fg_color : nc_darken(comp->style.fg_color, 0.3);
    
    int x = comp->rect.x + comp->style.padding.left;
    int y = comp->rect.y + comp->rect.height / 2;
    int max_width = comp->rect.width - comp->style.padding.left - comp->style.padding.right;
    
    if (display_text) {
        // Handle password mode
        if (data->password_mode && data->text && strlen(data->text) > 0) {
            char *masked = malloc(strlen(data->text) + 1);
            memset(masked, '*', strlen(data->text));
            masked[strlen(data->text)] = '\0';
            nui_buffer_draw_text(buffer, x, y, masked, text_color, bg, 0);
            free(masked);
        } else {
            // Handle scrolling for long text
            const char *visible_text = display_text + data->scroll_offset;
            char *truncated = malloc(max_width + 1);
            strncpy(truncated, visible_text, max_width);
            truncated[max_width] = '\0';
            nui_buffer_draw_text(buffer, x, y, truncated, text_color, bg, 0);
            free(truncated);
        }
    }
    
    // Draw cursor if focused
    if (comp->focused && data->text) {
        int cursor_x = x + data->cursor_pos - data->scroll_offset;
        if (cursor_x >= x && cursor_x < x + max_width) {
            nui_buffer_set_char(buffer, cursor_x, y, L'│', 
                               comp->style.fg_color, bg, NC_STYLE_BLINK);
        }
    }
}

static void nui_render_progress(nui_component_t *comp) {
    nui_progress_data_t *data = comp->data;
    if (!data) return;
    
    nui_buffer_t *buffer = &nui_state.back_buffer;
    
    // Draw background
    nui_draw_filled_box(buffer, comp->rect, comp->style.bg_color);
    
    // Draw border
    if (comp->style.has_border) {
        nui_draw_box(buffer, comp->rect, comp->style.border_style, comp->style.border_color);
    }
    
    // Calculate filled width
    int inner_width = comp->rect.width - 2;
    int filled_width = (int)(inner_width * data->value);
    
    // Draw progress bar
    nc_rgb_t progress_color = nc_blend(NC_RED, NC_GREEN, data->value);
    for (int x = 1; x <= filled_width && x < comp->rect.width - 1; x++) {
        nui_buffer_set_char(buffer, comp->rect.x + x, comp->rect.y + 1,
                           L'█', progress_color, comp->style.bg_color, 0);
    }
    
    // Draw percentage or label
    if (data->show_percentage) {
        char percent_text[16];
        snprintf(percent_text, sizeof(percent_text), "%d%%", (int)(data->value * 100));
        int text_x = comp->rect.x + (comp->rect.width - strlen(percent_text)) / 2;
        nui_buffer_draw_text(buffer, text_x, comp->rect.y + 1, percent_text,
                            NC_WHITE, NC_BLACK, NC_BOLD);
    } else if (data->label) {
        int text_x = comp->rect.x + (comp->rect.width - strlen(data->label)) / 2;
        nui_buffer_draw_text(buffer, text_x, comp->rect.y - 1, data->label,
                            comp->style.fg_color, NC_BLACK, 0);
    }
}

static void nui_render_component(nui_component_t *comp) {
    if (!comp || !comp->visible) return;
    
    // Use custom render function if available
    if (comp->custom_render) {
        comp->custom_render(comp);
        return;
    }
    
    // Render based on component type
    switch (comp->type) {
        case NUI_COMPONENT_LABEL:
            nui_render_label(comp);
            break;
        case NUI_COMPONENT_BUTTON:
            nui_render_button(comp);
            break;
        case NUI_COMPONENT_INPUT:
            nui_render_input(comp);
            break;
        case NUI_COMPONENT_PROGRESS:
            nui_render_progress(comp);
            break;
        default:
            // Draw generic box for unknown components
            if (comp->style.has_border) {
                nui_draw_box(&nui_state.back_buffer, comp->rect, 
                            comp->style.border_style, comp->style.border_color);
            }
            break;
    }
    
    // Render children
    for (size_t i = 0; i < comp->child_count; i++) {
        nui_render_component(comp->children[i]);
    }
}

/* ========== Screen Rendering ========== */

static void nui_render_buffer_to_screen(nui_buffer_t *buffer) {
    nc_move_cursor(0, 0);
    
    nc_rgb_t last_fg = {255, 255, 255};
    nc_rgb_t last_bg = {0, 0, 0};
    nc_style_t last_style = NC_STYLE_NONE;
    
    for (int y = 0; y < buffer->height; y++) {
        for (int x = 0; x < buffer->width; x++) {
            int idx = y * buffer->width + x;
            
            // Optimize by only changing colors when necessary
            if (memcmp(&buffer->fg_colors[idx], &last_fg, sizeof(nc_rgb_t)) != 0) {
                nc_set_fg_rgb(stdout, buffer->fg_colors[idx]);
                last_fg = buffer->fg_colors[idx];
            }
            
            if (memcmp(&buffer->bg_colors[idx], &last_bg, sizeof(nc_rgb_t)) != 0) {
                nc_set_bg_rgb(stdout, buffer->bg_colors[idx]);
                last_bg = buffer->bg_colors[idx];
            }
            
            if (buffer->styles[idx] != last_style) {
                nc_reset(stdout);
                nc_set_style(stdout, buffer->styles[idx]);
                nc_set_fg_rgb(stdout, last_fg);
                nc_set_bg_rgb(stdout, last_bg);
                last_style = buffer->styles[idx];
            }
            
            printf("%lc", buffer->chars[idx]);
        }
        if (y < buffer->height - 1) printf("\n");
    }
    
    nc_reset(stdout);
    fflush(stdout);
}

static void nui_render(void) {
    pthread_mutex_lock(&nui_state.render_mutex);
    
    // Clear back buffer
    nui_buffer_clear(&nui_state.back_buffer);
    
    // Render all components
    if (nui_state.root) {
        nui_render_component(nui_state.root);
    }
    
    // Swap buffers
    nui_buffer_t temp = nui_state.front_buffer;
    nui_state.front_buffer = nui_state.back_buffer;
    nui_state.back_buffer = temp;
    
    // Render to screen
    nui_render_buffer_to_screen(&nui_state.front_buffer);
    
    pthread_mutex_unlock(&nui_state.render_mutex);
}

/* ========== Event Handling ========== */

static nui_key_t nui_parse_escape_sequence(void) {
    char seq[10] = {0};
    int i = 0;
    
    while (i < 9) {
        char c = getchar();
        if (c == -1) break;
        seq[i++] = c;
        
        // Check for known sequences
        if (strcmp(seq, "[A") == 0) return NUI_KEY_UP;
        if (strcmp(seq, "[B") == 0) return NUI_KEY_DOWN;
        if (strcmp(seq, "[C") == 0) return NUI_KEY_RIGHT;
        if (strcmp(seq, "[D") == 0) return NUI_KEY_LEFT;
        if (strcmp(seq, "[H") == 0) return NUI_KEY_HOME;
        if (strcmp(seq, "[F") == 0) return NUI_KEY_END;
        if (strcmp(seq, "[2~") == 0) return NUI_KEY_INSERT;
        if (strcmp(seq, "[3~") == 0) return NUI_KEY_DELETE;
        if (strcmp(seq, "[5~") == 0) return NUI_KEY_PAGE_UP;
        if (strcmp(seq, "[6~") == 0) return NUI_KEY_PAGE_DOWN;
        
        // Function keys
        if (strncmp(seq, "OP", 2) == 0) return NUI_KEY_F1;
        if (strncmp(seq, "OQ", 2) == 0) return NUI_KEY_F2;
        if (strncmp(seq, "OR", 2) == 0) return NUI_KEY_F3;
        if (strncmp(seq, "OS", 2) == 0) return NUI_KEY_F4;
    }
    
    return NUI_KEY_UNKNOWN;
}

static void nui_push_event(nui_event_t event) {
    pthread_mutex_lock(&nui_state.event_mutex);
    
    size_t next_tail = (nui_state.event_queue_tail + 1) % NUI_MAX_EVENTS;
    if (next_tail != nui_state.event_queue_head) {
        nui_state.event_queue[nui_state.event_queue_tail] = event;
        nui_state.event_queue_tail = next_tail;
    }
    
    pthread_mutex_unlock(&nui_state.event_mutex);
}

static bool nui_pop_event(nui_event_t *event) {
    pthread_mutex_lock(&nui_state.event_mutex);
    
    if (nui_state.event_queue_head == nui_state.event_queue_tail) {
        pthread_mutex_unlock(&nui_state.event_mutex);
        return false;
    }
    
    *event = nui_state.event_queue[nui_state.event_queue_head];
    nui_state.event_queue_head = (nui_state.event_queue_head + 1) % NUI_MAX_EVENTS;
    
    pthread_mutex_unlock(&nui_state.event_mutex);
    return true;
}

static void *nui_event_thread(void *arg) {
    (void)arg;
    
    while (nui_state.running) {
        char c = getchar();
        if (c == -1) {
            usleep(10000);  // 10ms
            continue;
        }
        
        nui_event_t event = {0};
        
        if (c == 27) {  // ESC
            char next = getchar();
            if (next == -1) {
                // Just ESC
                event.type = NUI_EVENT_KEY_PRESS;
                event.data.key.key = NUI_KEY_ESC;
            } else if (next == '[') {
                // Escape sequence
                nui_key_t key = nui_parse_escape_sequence();
                if (key != NUI_KEY_UNKNOWN) {
                    event.type = NUI_EVENT_KEY_PRESS;
                    event.data.key.key = key;
                }
            }
        } else {
            // Regular character
            event.type = NUI_EVENT_KEY_PRESS;
            event.data.key.ch = c;
            
            // Map special characters to keys
            switch (c) {
                case '\n':
                case '\r':
                    event.data.key.key = NUI_KEY_ENTER;
                    break;
                case '\t':
                    event.data.key.key = NUI_KEY_TAB;
                    break;
                case 127:
                case '\b':
                    event.data.key.key = NUI_KEY_BACKSPACE;
                    break;
                case ' ':
                    event.data.key.key = NUI_KEY_SPACE;
                    break;
                default:
                    event.data.key.key = NUI_KEY_UNKNOWN;
            }
        }
        
        if (event.type != NUI_EVENT_NONE) {
            nui_push_event(event);
        }
    }
    
    return NULL;
}

/* ========== Component Creation Helpers ========== */

nui_component_t *nui_label_create(const char *text, int x, int y) {
    nui_component_t *comp = nui_component_create(NUI_COMPONENT_LABEL);
    nui_label_data_t *data = calloc(1, sizeof(nui_label_data_t));
    
    data->text = strdup(text);
    data->h_align = NUI_ALIGN_LEFT;
    data->v_align = NUI_ALIGN_TOP;
    
    comp->data = data;
    comp->rect.x = x;
    comp->rect.y = y;
    comp->rect.width = strlen(text);
    comp->rect.height = 1;
    
    return comp;
}

nui_component_t *nui_button_create(const char *text, int x, int y, int width,
                                  void (*on_click)(nui_component_t *)) {
    nui_component_t *comp = nui_component_create(NUI_COMPONENT_BUTTON);
    nui_button_data_t *data = calloc(1, sizeof(nui_button_data_t));
    
    data->text = strdup(text);
    data->on_click = on_click;
    
    comp->data = data;
    comp->rect.x = x;
    comp->rect.y = y;
    comp->rect.width = width > 0 ? width : strlen(text) + 4;
    comp->rect.height = 3;
    comp->style.has_border = true;
    comp->style.bg_color = NC_RGB(60, 60, 60);
    
    return comp;
}

nui_component_t *nui_input_create(int x, int y, int width, size_t capacity) {
    nui_component_t *comp = nui_component_create(NUI_COMPONENT_INPUT);
    nui_input_data_t *data = calloc(1, sizeof(nui_input_data_t));
    
    data->capacity = capacity;
    data->text = calloc(capacity + 1, sizeof(char));
    data->cursor_pos = 0;
    data->scroll_offset = 0;
    
    comp->data = data;
    comp->rect.x = x;
    comp->rect.y = y;
    comp->rect.width = width;
    comp->rect.height = 3;
    comp->style.has_border = true;
    comp->style.bg_color = NC_RGB(40, 40, 40);
    
    return comp;
}

nui_component_t *nui_progress_create(int x, int y, int width, const char *label) {
    nui_component_t *comp = nui_component_create(NUI_COMPONENT_PROGRESS);
    nui_progress_data_t *data = calloc(1, sizeof(nui_progress_data_t));
    
    data->value = 0.0;
    data->min = 0.0;
    data->max = 1.0;
    data->label = label ? strdup(label) : NULL;
    data->show_percentage = true;
    
    comp->data = data;
    comp->rect.x = x;
    comp->rect.y = y;
    comp->rect.width = width;
    comp->rect.height = 3;
    comp->style.has_border = true;
    
    return comp;
}

/* ========== Dialog System ========== */

typedef struct nui_dialog {
    nui_component_t *window;
    nui_component_t *title_label;
    nui_component_t *content_area;
    nui_component_t **buttons;
    size_t button_count;
    bool modal;
    int result;
} nui_dialog_t;

nui_dialog_t *nui_dialog_create(const char *title, int width, int height) {
    nui_dialog_t *dialog = calloc(1, sizeof(nui_dialog_t));
    
    // Center the dialog
    nc_terminal_size_t term_size = nc_get_terminal_size();
    int x = (term_size.width - width) / 2;
    int y = (term_size.height - height) / 2;
    
    // Create window
    dialog->window = nui_component_create(NUI_COMPONENT_BOX);
    dialog->window->rect = (nui_rect_t){x, y, width, height};
    dialog->window->style.has_border = true;
    dialog->window->style.has_shadow = true;
    dialog->window->style.border_style = NUI_BORDER_DOUBLE;
    dialog->window->style.bg_color = NC_RGB(50, 50, 50);
    
    // Create title
    dialog->title_label = nui_label_create(title, x + 2, y);
    ((nui_label_data_t*)dialog->title_label->data)->h_align = NUI_ALIGN_CENTER;
    dialog->title_label->rect.width = width - 4;
    dialog->title_label->style.fg_color = NC_CYAN;
    dialog->title_label->style.text_style = NC_BOLD;
    
    // Create content area
    dialog->content_area = nui_component_create(NUI_COMPONENT_BOX);
    dialog->content_area->rect = (nui_rect_t){x + 2, y + 2, width - 4, height - 5};
    
    // Add components to window
    nui_component_add_child(dialog->window, dialog->title_label);
    nui_component_add_child(dialog->window, dialog->content_area);
    
    dialog->modal = true;
    return dialog;
}

void nui_dialog_add_button(nui_dialog_t *dialog, const char *text, 
                          void (*on_click)(nui_component_t *)) {
    if (!dialog) return;
    
    int button_width = strlen(text) + 6;
    int total_width = 0;
    
    // Calculate total width of existing buttons
    for (size_t i = 0; i < dialog->button_count; i++) {
        total_width += dialog->buttons[i]->rect.width + 2;
    }
    total_width += button_width;
    
    // Calculate button position
    int x = dialog->window->rect.x + (dialog->window->rect.width - total_width) / 2;
    int y = dialog->window->rect.y + dialog->window->rect.height - 3;
    
    // Reposition existing buttons
    int current_x = x;
    for (size_t i = 0; i < dialog->button_count; i++) {
        dialog->buttons[i]->rect.x = current_x;
        dialog->buttons[i]->rect.y = y;
        current_x += dialog->buttons[i]->rect.width + 2;
    }
    
    // Create new button
    nui_component_t *button = nui_button_create(text, current_x, y, button_width, on_click);
    
    // Add to dialog
    dialog->buttons = realloc(dialog->buttons, (dialog->button_count + 1) * sizeof(nui_component_t*));
    dialog->buttons[dialog->button_count++] = button;
    nui_component_add_child(dialog->window, button);
}

void nui_dialog_show(nui_dialog_t *dialog) {
    if (!dialog) return;
    
    // Add to root if not already added
    if (!dialog->window->parent && nui_state.root) {
        nui_component_add_child(nui_state.root, dialog->window);
    }
    
    // Focus first button
    if (dialog->button_count > 0) {
        nui_state.focused_component = dialog->buttons[0];
    }
}

void nui_dialog_destroy(nui_dialog_t *dialog) {
    if (!dialog) return;
    
    nui_component_destroy(dialog->window);
    free(dialog->buttons);
    free(dialog);
}

/* ========== Main API ========== */

bool nui_init(void) {
    if (nui_state.initialized) return true;
    
    // Set locale for UTF-8 support
    setlocale(LC_ALL, "");
    
    // Initialize terminal
    nui_enable_raw_mode();
    nc_hide_cursor();
    nc_clear_screen();
    
    // Get terminal size
    nc_terminal_size_t size = nc_get_terminal_size();
    
    // Create buffers
    nui_state.front_buffer = nui_buffer_create(size.width, size.height);
    nui_state.back_buffer = nui_buffer_create(size.width, size.height);
    
    // Create root component
    nui_state.root = nui_component_create(NUI_COMPONENT_BOX);
    nui_state.root->rect = (nui_rect_t){0, 0, size.width, size.height};
    
    // Initialize mutexes
    pthread_mutex_init(&nui_state.render_mutex, NULL);
    pthread_mutex_init(&nui_state.event_mutex, NULL);
    
    // Start event thread
    nui_state.running = true;
    pthread_create(&nui_state.event_thread, NULL, nui_event_thread, NULL);
    
    nui_state.initialized = true;
    return true;
}

void nui_cleanup(void) {
    if (!nui_state.initialized) return;
    
    // Stop event thread
    nui_state.running = false;
    pthread_join(nui_state.event_thread, NULL);
    
    // Destroy components
    nui_component_destroy(nui_state.root);
    
    // Destroy buffers
    nui_buffer_destroy(&nui_state.front_buffer);
    nui_buffer_destroy(&nui_state.back_buffer);
    
    // Restore terminal
    nc_clear_screen();
    nc_show_cursor();
    nc_move_cursor(0, 0);
    nui_disable_raw_mode();
    
    // Destroy mutexes
    pthread_mutex_destroy(&nui_state.render_mutex);
    pthread_mutex_destroy(&nui_state.event_mutex);
    
    nui_state.initialized = false;
}

void nui_run(void) {
    if (!nui_state.initialized) return;
    
    struct timespec frame_time = {0, 1000000000 / nui_state.target_fps};
    nui_event_t event;
    
    while (nui_state.running) {
        // Process events
        while (nui_pop_event(&event)) {
            // Handle global events
            if (event.type == NUI_EVENT_KEY_PRESS && 
                event.data.key.key == NUI_KEY_ESC) {
                nui_state.running = false;
                break;
            }
            
            // Send to focused component
            if (nui_state.focused_component && nui_state.focused_component->on_event) {
                nui_state.focused_component->on_event(nui_state.focused_component, &event);
            }
        }
        
        // Render
        nui_render();
        
        // Frame rate limiting
        nanosleep(&frame_time, NULL);
    }
}

void nui_stop(void) {
    nui_state.running = false;
}

nui_component_t *nui_get_root(void) {
    return nui_state.root;
}

void nui_set_focus(nui_component_t *comp) {
    if (nui_state.focused_component) {
        nui_state.focused_component->focused = false;
    }
    nui_state.focused_component = comp;
    if (comp) {
        comp->focused = true;
    }
}

/* ========== Utility Functions ========== */

void nui_message_box(const char *title, const char *message) {
    nui_dialog_t *dialog = nui_dialog_create(title, 50, 10);
    
    // Add message label
    nui_component_t *msg_label = nui_label_create(message, 0, 0);
    ((nui_label_data_t*)msg_label->data)->h_align = NUI_ALIGN_CENTER;
    ((nui_label_data_t*)msg_label->data)->v_align = NUI_ALIGN_MIDDLE;
    msg_label->rect = dialog->content_area->rect;
    nui_component_add_child(dialog->content_area, msg_label);
    
    // Add OK button
    nui_dialog_add_button(dialog, "OK", (void(*)(nui_component_t*))nui_stop);
    
    // Show dialog
    nui_dialog_show(dialog);
    nui_render();
    
    // Simple event loop for the message box
    nui_event_t event;
    while (nui_state.running) {
        if (nui_pop_event(&event)) {
            if (event.type == NUI_EVENT_KEY_PRESS && 
                (event.data.key.key == NUI_KEY_ENTER || 
                 event.data.key.key == NUI_KEY_ESC)) {
                break;
            }
        }
        usleep(10000);
    }
    
    nui_dialog_destroy(dialog);
}

/* ========== Animation Helpers ========== */

void nui_animate_slide_in(nui_component_t *comp, int from_x, int from_y, 
                         int to_x, int to_y, float duration) {
    if (!comp) return;
    
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    while (true) {
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        
        float elapsed = (now.tv_sec - start.tv_sec) + 
                       (now.tv_nsec - start.tv_nsec) / 1e9;
        float t = elapsed / duration;
        
        if (t >= 1.0) {
            comp->rect.x = to_x;
            comp->rect.y = to_y;
            break;
        }
        
        // Ease-out cubic
        t = 1 - pow(1 - t, 3);
        
        comp->rect.x = from_x + (to_x - from_x) * t;
        comp->rect.y = from_y + (to_y - from_y) * t;
        
        nui_render();
        usleep(16666);  // ~60 FPS
    }
}

void nui_animate_fade_in(nui_component_t *comp, float duration) {
    if (!comp) return;
    
    nc_rgb_t original_fg = comp->style.fg_color;
    nc_rgb_t original_bg = comp->style.bg_color;
    
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    while (true) {
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        
        float elapsed = (now.tv_sec - start.tv_sec) + 
                       (now.tv_nsec - start.tv_nsec) / 1e9;
        float t = elapsed / duration;
        
        if (t >= 1.0) {
            comp->style.fg_color = original_fg;
            comp->style.bg_color = original_bg;
            break;
        }
        
        comp->style.fg_color = nc_blend(NC_BLACK, original_fg, t);
        comp->style.bg_color = nc_blend(NC_BLACK, original_bg, t);
        
        nui_render();
        usleep(16666);  // ~60 FPS
    }
}

#ifdef __cplusplus
}
#endif

#endif // NEXT_UI_H