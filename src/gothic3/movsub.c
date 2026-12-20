/* ムービー字幕の入り口（Gothic 3 のムービーには台詞がないので何もしない） */
#include <windows.h>
#include "g3jp.h"
void movsub_init(void) {}
void movsub_on_device(void *dev) { (void)dev; }
void movsub_present(void *dev) { (void)dev; }
void movsub_skip(void) {}
