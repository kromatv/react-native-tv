#pragma once

/* The part of Elementary the host calls: the app's window. Here it is a canvas
 * in memory, whose picture simulator_screen.h gives. Declared from Elementary's
 * Elm_Win: https://docs.enlightenment.org/api/efl/legacy/group__Win.html */

#include <Ecore.h>
#include <Ecore_Evas.h>
#include <Ecore_Input.h>
#include <Evas.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef Evas_Object Elm_Win;

typedef enum { ELM_WIN_UNKNOWN = -1, ELM_WIN_BASIC } Elm_Win_Type;

int elm_init(int argc, char **argv);
int elm_shutdown(void);

void elm_config_accel_preference_set(const char *preference);

/// Opens the one window an app has, as large as RN_TIZEN_SIMULATOR_SCREEN_SIZE
/// says. NULL while another one is open.
Evas_Object *elm_win_add(Evas_Object *parent, const char *name, Elm_Win_Type type);
void elm_win_title_set(Evas_Object *window, const char *title);
void elm_win_autodel_set(Evas_Object *window, Eina_Bool autodel);
void elm_win_resize_object_add(Evas_Object *window, Evas_Object *content);
void elm_win_screen_size_get(const Evas_Object *window, int *x, int *y, int *width, int *height);
void elm_win_alpha_set(Evas_Object *window, Eina_Bool alpha);
Eina_Bool elm_win_alpha_get(const Evas_Object *window);
void elm_win_noblank_set(Evas_Object *window, Eina_Bool noblank);
Eina_Bool elm_win_noblank_get(const Evas_Object *window);

#ifdef __cplusplus
}
#endif
