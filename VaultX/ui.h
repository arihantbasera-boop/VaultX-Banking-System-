#ifndef VAULTX_UI_H
#define VAULTX_UI_H
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif
static int vaultx_color = 0;
static inline void ui_init(void) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode)) {
        vaultx_color = SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
    }
#else
    vaultx_color = 1;
#endif
}
static inline void ui_color(const char *code) { if (vaultx_color) fputs(code, stdout); }
static inline void ui_title(const char *name, const char *subtitle) {
    puts("");
    ui_color("\033[36m");
    puts("+--------------------------------------------------+");
    printf("| %-48.48s |\n", name);
    puts("+--------------------------------------------------+");
    ui_color("\033[0m");
    if (subtitle) { ui_color("\033[90m"); printf("  %s\n", subtitle); ui_color("\033[0m"); }
}
static inline void ui_section(const char *name) {
    ui_color("\033[32m");
    printf("\n  == %s ==\n", name);
    ui_color("\033[0m");
}
#endif
