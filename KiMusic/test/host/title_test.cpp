// Teste da limpeza de titulo da etiqueta (lib/media/TitleText) no PC.
#include "test_util.hpp"
#include "TitleText.hpp"

#include <string>

static std::string shown(const char *title, const char *artist)
{
    char buf[128];
    TitleText::clean(title, buf, sizeof(buf));
    TitleText::stripArtistPrefix(buf, artist);
    return buf;
}

int main()
{
    std::printf("Titulo da etiqueta\n");
    CHECK_EQ(shown("Slow GM - Florescer (Kamisama)", "Slow GM"), std::string("Florescer (Kamisama)"));
    CHECK_EQ(shown("slow gm \xE2\x80\x93 Florescer", "Slow GM"), std::string("Florescer"));
    CHECK_EQ(shown("Florescer", "Slow GM"), std::string("Florescer"));
    CHECK_EQ(shown("Slow GM", "Slow GM"), std::string("Slow GM"));
    CHECK_EQ(shown("Horizonte [Music Video]", "YuutaMusic"), std::string("Horizonte"));
    CHECK_EQ(shown("Track (Remix)", "Sem artista"), std::string("Track (Remix)"));
    // Palavra inteira: "Mvula" nao e "MV".
    CHECK_EQ(shown("Canção (feat. Mvula)", "X"), std::string("Canção (feat. Mvula)"));
    CHECK_EQ(shown("Canção (MV)", "X"), std::string("Canção"));

    if (testFailures()) { std::printf("%d falha(s).\n", testFailures()); return 1; }
    std::printf("Todos os testes passaram.\n");
    return 0;
}
