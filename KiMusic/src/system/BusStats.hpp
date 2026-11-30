// =============================================================================
//  system/BusStats.hpp  -  Medicoes do barramento SPI e do SD (para o log)
// -----------------------------------------------------------------------------
//  A tela e o SD dividem o SPI. A exclusao ja vem das bibliotecas (transacao do
//  TFT_eSPI e do SD sobre o mutex do HAL de SPI; FATFS reentrante), entao aqui
//  so se mede: o maior tempo de cada caminho e os erros de leitura. A linha
//  "Saude" do log (main.cpp) mostra e zera os maximos.
// =============================================================================
#ifndef SYSTEM_BUSSTATS_HPP
#define SYSTEM_BUSSTATS_HPP

#include <stdint.h>

namespace BusStats
{
    enum Path
    {
        Screen,    // espera pela transacao antes de desenhar uma faixa da tela
        SdRead,    // bloco de 32 KB da tarefa sdread (espera + transferencia)
        Cover,     // uma leitura da capa/tags (FileReader::readAt)
        Catalog,   // uma linha de playlist ou a gravacao nas Favoritas
        PATH_COUNT
    };

    extern volatile uint32_t maxUs[PATH_COUNT];
    extern volatile uint32_t sdErrors;   // leituras do SD que vieram curtas/falharam

    inline void note(Path path, uint32_t us)
    {
        if (us > maxUs[path]) maxUs[path] = us;   // shortcut: sem trava; um maximo perdido entre nucleos nao importa
    }
}

#endif
