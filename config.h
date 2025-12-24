#ifndef CONFIG_H
#define CONFIG_H

#define CONFIG_FILENAME ".teditrc"

typedef struct {
    int tab_stop;
    int show_line_numbers;
    char *theme;
    int tab_width;
} EditorConfig;

EditorConfig* config_load(void);
void config_free(EditorConfig *config);
void config_save(EditorConfig *config);

#endif

