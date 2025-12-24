#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <pwd.h>
#include "config.h"

EditorConfig* config_load(void) {
    EditorConfig *config = malloc(sizeof(EditorConfig));
    if (!config) return NULL;
    
    /* Default values */
    config->tab_stop = 4;
    config->show_line_numbers = 0;
    config->tab_width = 4;
    config->theme = strdup("default");
    
    /* Try to load from ~/.teditrc */
    const char *home = getenv("HOME");
    if (!home) {
        struct passwd *pw = getpwuid(getuid());
        if (pw) home = pw->pw_dir;
    }
    
    if (home) {
        char config_path[512];
        snprintf(config_path, sizeof(config_path), "%s/%s", home, CONFIG_FILENAME);
        
        FILE *f = fopen(config_path, "r");
        if (f) {
            char line[256];
            while (fgets(line, sizeof(line), f)) {
                if (strncmp(line, "tab_stop=", 9) == 0) {
                    config->tab_stop = atoi(line + 9);
                } else if (strncmp(line, "show_line_numbers=", 18) == 0) {
                    config->show_line_numbers = atoi(line + 18);
                } else if (strncmp(line, "tab_width=", 10) == 0) {
                    config->tab_width = atoi(line + 10);
                } else if (strncmp(line, "theme=", 6) == 0) {
                    char *theme = line + 6;
                    size_t len = strlen(theme);
                    if (theme[len-1] == '\n') theme[len-1] = '\0';
                    free(config->theme);
                    config->theme = strdup(theme);
                }
            }
            fclose(f);
        }
    }
    
    return config;
}

void config_free(EditorConfig *config) {
    if (config) {
        if (config->theme) free(config->theme);
        free(config);
    }
}

void config_save(EditorConfig *config) {
    if (!config) return;
    
    const char *home = getenv("HOME");
    if (!home) {
        struct passwd *pw = getpwuid(getuid());
        if (pw) home = pw->pw_dir;
    }
    
    if (home) {
        char config_path[512];
        snprintf(config_path, sizeof(config_path), "%s/%s", home, CONFIG_FILENAME);
        
        FILE *f = fopen(config_path, "w");
        if (f) {
            fprintf(f, "tab_stop=%d\n", config->tab_stop);
            fprintf(f, "show_line_numbers=%d\n", config->show_line_numbers);
            fprintf(f, "tab_width=%d\n", config->tab_width);
            fprintf(f, "theme=%s\n", config->theme ? config->theme : "default");
            fclose(f);
        }
    }
}

