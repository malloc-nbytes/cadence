#include "editor.h"
#include "input.h"
#include "array.h"

#include <assert.h>

int
create_playlist(library *lib)
{
        char *name;
        char *should_add_tracks;

        static ccstr_ar yesno = array_empty();
        if (yesno.len == 0) {
                array_append(yesno, "yes");
                array_append(yesno, "no");
        }

        if (!(name = input_in_minibuffer("Name: ", 0, NULL)))
                return 0;

        if (!(should_add_tracks = input_in_minibuffer("Add tracks?: ", 0, &yesno))) {
                free(name);
                return 0;
        }

        free(should_add_tracks);
        free(name);

        return 1;
}
