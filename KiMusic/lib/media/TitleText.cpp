// =============================================================================
//  TitleText.cpp  -  Implementacao (ver TitleText.hpp)
// =============================================================================
#include "TitleText.hpp"

#include <ctype.h>
#include <string.h>
#include <strings.h>

namespace TitleText
{

// 'word' (minusculas) como palavra inteira em s[0..len), sem diferenciar maiusculas.
static bool containsWord(const char *s, size_t len, const char *word)
{
    size_t w = strlen(word);
    for (size_t i = 0; i + w <= len; i++) {
        size_t k = 0;
        while (k < w && tolower((unsigned char)s[i + k]) == word[k]) k++;
        bool startOk = i == 0 || !isalnum((unsigned char)s[i - 1]);
        bool endOk = i + w == len || !isalnum((unsigned char)s[i + w]);
        if (k == w && startOk && endOk) return true;
    }
    return false;
}

void clean(const char *in, char *out, size_t size)
{
    static const char *const NOISE[] = {"official", "oficial", "video", "videoclipe", "lyric",
                                        "lyrics", "audio", "visualizer", "mv", "clipe"};
    if (size == 0) return;

    size_t n = 0;
    const char *p = in;
    while (*p && n + 1 < size) {
        char open = *p;
        char close = open == '[' ? ']' : open == '(' ? ')' : 0;
        if (close) {
            const char *end = strchr(p + 1, close);
            if (end) {
                bool drop = (open == '[');
                for (const char *word : NOISE) {
                    if (drop) break;
                    drop = containsWord(p + 1, (size_t)(end - p - 1), word);
                }
                if (drop) {
                    p = end + 1;
                    continue;
                }
            }
        }
        out[n++] = *p++;
    }
    out[n] = '\0';

    // Espacos duplicados e pontas soltas (" - ", " | ").
    size_t w = 0;
    for (size_t r = 0; out[r]; r++) {
        if (out[r] == ' ' && (w == 0 || out[w - 1] == ' ')) continue;
        out[w++] = out[r];
    }
    while (w > 0 && (out[w - 1] == ' ' || out[w - 1] == '-' || out[w - 1] == '|')) w--;
    out[w] = '\0';

    if (w == 0) {   // o titulo era so etiqueta: volta ao original
        strncpy(out, in, size - 1);
        out[size - 1] = '\0';
    }
}

void stripArtistPrefix(char *title, const char *artist)
{
    static const char *const SEPARATORS[] = {" - ", " \xE2\x80\x93 ", " \xE2\x80\x94 ", ": "};   // -, en, em, :
    size_t a = artist ? strlen(artist) : 0;
    if (a == 0 || strncmp(artist, "Sem ", 4) == 0 || strncasecmp(title, artist, a) != 0) {
        return;
    }
    for (const char *sep : SEPARATORS) {
        size_t s = strlen(sep);
        if (strncmp(title + a, sep, s) == 0 && title[a + s] != '\0') {
            memmove(title, title + a + s, strlen(title + a + s) + 1);
            return;
        }
    }
}

}
