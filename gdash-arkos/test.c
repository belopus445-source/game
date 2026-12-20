#include "config.h"
#include "paths.h"
#include "prefs.h"
#include <assert.h>
#include <string.h>
#include <unistd.h>
int main(void){
 char cwd[256]; assert(getcwd(cwd,sizeof cwd));paths_init(NULL);assert(!strcmp(path_base(),cwd));
 assert(screen_width==640 && screen_height==480);assert(!strcmp(config_lang_iso2(),"ru"));
 assert(read_config(path_config())==-1);config.cursor_speed=480;assert(!write_config(path_config()));
 assert(!read_config(path_config()) && config.cursor_speed==480);
 prefs_load(path_prefs());prefs_set_int("volume",7);assert(prefs_get_int("volume",0)==7);
 return 0;
}
