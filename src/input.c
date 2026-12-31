#include "global.h"
#include "input.h"
#include "term.h"
#include "trie.h"
#include "colors.h"
#include "array.h"

#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>

static void
free_completions(char ***ar, size_t *n)
{
        if (*n == 0)
                return;
        for (size_t i = 0; i < *n; ++i)
                free((*ar)[i]);
        free(*ar);
        *ar = NULL;
        *n = 0;
}

char *
input_in_minibuffer(const char     *prompt,
                    int             space_acts_as_tab,
                    const ccstr_ar *ac)
{
        str res;
        size_t prompt_n;
        size_t cx;
        void *t;
        size_t completions_i;

        if (!prompt)
                prompt = "";

        res = str_create();
        prompt_n = strlen(prompt);
        cx = 0;

        if (ac) {
                t = trie_alloc();
                for (size_t i = 0; i < ac->len; ++i)
                        trie_insert(t, ac->data[i]);
        }
        else
                t = NULL;

        completions_i = 0;

        show_cursor();

        while (1) {
                size_t completions_n;
                char **completions;

                completions_n = 0;
                completions = NULL;

                gotoxy(0, g_config.term.h);
                clear_line_imm();
                printf("%s%s", prompt, res.chars);

                // Completions
                if (t) {
                        completions = trie_get_completions(t, res.chars, 5, &completions_n);

                        for (size_t i = 0; i < completions_n; ++i) {
                                printf(GRAY);

                                if (i == 0)
                                        printf("{");

                                if (i == completions_i) printf(YELLOW BOLD);
                                printf("%s", completions[i]);
                                if (i == completions_i) printf(RESET GRAY);

                                if (i == completions_n-1)
                                        printf("}");
                                else
                                        printf(" | ");

                                printf(RESET);
                        }
                }

                // Begin user input drawing
                gotoxy(prompt_n + cx, g_config.term.h);
                FLUSH;
                char ch;

                switch (get_input(&ch)) {
                case INPUT_TYPE_NORMAL: {
                        if (ENTER(ch)) {
                                if (!ac)
                                        goto done;
                                if (completions_i >= completions_n)
                                        break;

                                // Make the result the selected auto complete.
                                str_overwrite(&res, completions[completions_i]);
                                free_completions(&completions, &completions_n);
                                goto done;
                        }
                        if (ch == ' ' && space_acts_as_tab) {
                                if (!ac || completions_n == 0)
                                        break;
                                str_overwrite(&res, completions[completions_i]);
                                cx = res.len;
                                completions_i = 0;
                        }
                        else if (BACKSPACE(ch)) {
                                if (cx == 0)
                                        break;
                                str_rm(&res, --cx);
                        }
                        else if (isprint(ch))
                                str_insert(&res, cx++, ch);
                        completions_i = 0;
                } break;
                case INPUT_TYPE_CTRL: {
                        if (TAB(ch)) {
                                if (!ac || completions_n == 0)
                                        break;
                                str_overwrite(&res, completions[completions_i]);
                                cx = res.len;
                                completions_i = 0;
                        } else if (ch == CTRL_N) {
                                if (completions_i+1 < completions_n)
                                        ++completions_i;
                        } else if (ch == CTRL_P) {
                                if (completions_i > 0)
                                        --completions_i;
                        } else if (ch == CTRL_B) {
                                if (cx > 0)
                                        --cx;
                        } else if (ch == CTRL_F) {
                                if (cx < res.len)
                                        ++cx;
                        } else if (ch == CTRL_D) {
                                if (res.len > 0) {
                                        str_rm(&res, cx);
                                        if (cx >= res.len)
                                                cx = res.len;
                                }
                        } else if (ch == CTRL_A) {
                                cx = 0;
                        } else if (ch == CTRL_E) {
                                cx = res.len;
                        } else if (ch == CTRL_G) {
                                free_completions(&completions, &completions_n);
                                str_clear(&res);
                                goto done;
                        }
                } break;
                case INPUT_TYPE_ALT:
                        break;
                case INPUT_TYPE_ARROW: {
                        if (ch == RIGHT_ARROW) {
                                if (cx >= res.len)
                                        break;
                                ++cx;
                        } else if (ch == LEFT_ARROW) {
                                if (cx == 0)
                                        break;
                                --cx;
                        }
                        completions_i = 0;
                } break;
                default:
                        break;
                }

                free_completions(&completions, &completions_n);
        }

 done:
        hide_cursor();

        if (t)
                trie_destroy(t);

        if (res.len == 0) {
                str_destroy(&res);
                return NULL;
        }

        return res.chars;
}
