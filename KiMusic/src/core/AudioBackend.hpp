// =============================================================================
//  core/AudioBackend.hpp  -  O que o Player precisa de um tocador de audio
// -----------------------------------------------------------------------------
//  Implementacoes:
//    - system/AudioEngine : decodifica MP3 do SD e envia ao DAC PCM5102A (I2S)
//    - testes no PC       : FakeAudio em test/host/core_test.cpp
//
//  Todos os metodos sao chamados do loop principal e devem retornar rapido;
//  a decodificacao em si acontece em outra tarefa (ver AudioEngine).
// =============================================================================
#ifndef CORE_AUDIOBACKEND_HPP
#define CORE_AUDIOBACKEND_HPP

#include <stdint.h>
#include <string>

#include "Mp3Info.hpp"
#include "core/Types.hpp"

class AudioBackend
{
    public:
        virtual ~AudioBackend() {}

        // Comeca a tocar 'path' a partir de startSeconds (info da o byte certo).
        // Retorna false se o arquivo nao puder ser aberto.
        virtual bool start(const std::string &path, const Mp3Info &info, uint32_t startSeconds) = 0;

        virtual void pause() = 0;    // silencia e para de decodificar (mantem a posicao)
        virtual void resume() = 0;   // continua de onde parou
        virtual void stop() = 0;     // fecha o arquivo

        virtual void setVolume(int volume) = 0;   // 0..100
        virtual void setReplayGain(ReplayGainMode mode) { (void)mode; }   // vale a partir da proxima musica

        // Segundos tocados desde o inicio da musica.
        virtual uint32_t position() const = 0;

        // true quando a musica terminou (ou deu erro de leitura) desde o ultimo start().
        virtual bool finished() const = 0;

        // Gapless: a musica que vem depois desta ("" = nenhuma). O backend ja abre o
        // arquivo e, no fim da atual, continua nela sem silencio e avisa em takeAdvanced().
        virtual void setNext(const std::string &path, const Mp3Info &info) { (void)path; (void)info; }
        virtual bool takeAdvanced() { return false; }   // true uma vez por troca automatica

        // O ultimo start() falhou porque o cartao nao esta la (o Player pausa e avisa).
        virtual bool mediaMissing() const { return false; }
};

#endif
