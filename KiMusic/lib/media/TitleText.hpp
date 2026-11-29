// =============================================================================
//  TitleText.hpp  -  Limpa o titulo mostrado na etiqueta da fita
// -----------------------------------------------------------------------------
//  Sem LVGL nem Arduino: testado no PC (test/host/title_test.cpp).
// =============================================================================
#ifndef MEDIA_TITLETEXT_HPP
#define MEDIA_TITLETEXT_HPP

#include <stddef.h>

namespace TitleText
{
    // "Horizonte [Music Video]" -> "Horizonte". Tira [colchetes] e (parenteses) com
    // palavras de video ("Official Video", "MV"); mantem "(Remix)", "(feat. ...)".
    void clean(const char *in, char *out, size_t size);

    // "Slow GM - Florescer" + artista "Slow GM" -> "Florescer" (em title).
    // Nada muda se o artista for "Sem ..."/vazio ou se o titulo ficaria vazio.
    void stripArtistPrefix(char *title, const char *artist);
}

#endif
