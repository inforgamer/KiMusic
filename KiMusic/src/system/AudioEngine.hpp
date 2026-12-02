// =============================================================================
//  system/AudioEngine.hpp  -  Decodificador MP3 + DAC PCM5102A (I2S)
// -----------------------------------------------------------------------------
//  Implementa AudioBackend com a biblioteca ESP8266Audio (MP3 e FLAC):
//
//    SD (arquivo) -> tarefa "sdread" -> anel na PSRAM -> decodificador MP3 (libmad)
//                 -> KiAudioOutput: I2S 32 bits, volume em dB com rampa -> PCM5102A -> P2
//
//  - A decodificacao roda numa tarefa propria no nucleo 0; o loop do Arduino
//    (tela, botoes) fica no nucleo 1. Assim redesenhar a tela ou decodificar
//    a capa nao corta o som.
//  - Um mutex protege o decodificador: os comandos (start/pause/...) chegam
//    do loop e a tarefa so decodifica entre eles.
//  - A leitura do SD fica numa tarefa so dela (blocos de 32 KB) e o anel
//    (Config::AUDIO_RING_KB, ~3 s a 320 kbps com 128 KB) cobre as pausas do SD,
//    que divide o barramento SPI com o display. Underruns vao para o log.
//  - Sem estalo: fade de 8 ms em play/pause/troca de faixa/stop e o pino XSMT
//    do PCM5102A mudo ate o DMA encher de som novo (boot e cada musica).
//  - Tempo tocado = amostras enviadas ao DAC / taxa de amostragem.
//  - Robustez: watchdog na tarefa de decodificacao; arquivo com erro termina a
//    musica (o Player pula) e vai para o log; SD removido -> mediaMissing().
// =============================================================================
#ifndef SYSTEM_AUDIOENGINE_HPP
#define SYSTEM_AUDIOENGINE_HPP

#include <Arduino.h>
#include <FS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "Config.hpp"
#include "core/AudioBackend.hpp"

class AudioFileSourceFS;
class AudioGenerator;
class AudioGeneratorMP3;
class KiFlac;
class KiAudioOutput;

class AudioEngine : public AudioBackend
{
    public:
        AudioEngine(fs::FS &fs, uint8_t pinBck, uint8_t pinLrck, uint8_t pinDout, uint8_t pinMute);

        // Configura o I2S e cria a tarefa de decodificacao. Chamar uma vez no setup().
        void begin();

        // ---- AudioBackend ----
        bool start(const std::string &path, const Mp3Info &info, uint32_t startSeconds) override;
        void pause() override;
        void resume() override;
        void stop() override;
        void setVolume(int volume) override;
        void setReplayGain(ReplayGainMode mode) override { rgMode = mode; }
        uint32_t position() const override;
        uint32_t underruns() const;        // vezes que o decodificador esperou o SD
        uint64_t busyUs() const;           // tempo ocupado (decodificar + ler o SD), em us
        bool finished() const override { return isFinished; }
        void setNext(const std::string &path, const Mp3Info &info) override;
        bool takeAdvanced() override { bool a = advanced; advanced = false; return a; }
        bool mediaMissing() const override { return cardMissing; }

    private:
        enum class State : uint8_t { Idle, Playing, Paused };

#ifdef BOARD_HAS_PSRAM
        static constexpr uint32_t BUFFER_BYTES = Config::AUDIO_RING_KB * 1024;   // na PSRAM
#else
        static constexpr uint32_t BUFFER_BYTES = 16 * 1024;
#endif
        static constexpr uint32_t TASK_STACK = 12 * 1024;  // libmad e libFLAC usam bastante pilha
        static constexpr UBaseType_t TASK_PRIORITY = 5;   // decodificar vem antes de ler o SD
        static constexpr uint32_t READER_STACK = 4 * 1024;
        static constexpr UBaseType_t READER_PRIORITY = 4; // ambos acima do loop do Arduino (1, nucleo 1)
        static constexpr BaseType_t TASK_CORE = 0;
        static constexpr float VOLUME_MIN_DB = -60.0f;   // volume 1; abaixo disso (0) e mudo
        static constexpr float RG_HEADROOM_DB = 1.0f;    // ReplayGain com folga (picos nao distorcem)

        fs::FS &fs;
        uint8_t pinBck, pinLrck, pinDout, pinMute;

        SemaphoreHandle_t lock = nullptr;
        TaskHandle_t task = nullptr;

        KiAudioOutput *output = nullptr;
        AudioGeneratorMP3 *mp3 = nullptr;
        KiFlac *flac = nullptr;
        AudioGenerator *gen = nullptr;     // mp3 ou flac (o da musica atual)
        AudioFileSourceFS *file = nullptr;
        AudioFileSourceFS *nextFile = nullptr;   // proxima faixa, ja aberta (gapless)
        std::string nextPath;
        bool nextFlac = false;
        volatile bool advanced = false;    // passou sozinho para a proxima (takeAdvanced)
        bool cardMissing = false;          // ultimo start() falhou sem a pasta de musicas
        volatile bool pausePending = false; // pause() pediu; a tarefa de audio termina
        uint32_t silentAt = 0;              // quando o fade-out do pause chegou ao silencio
        portMUX_TYPE pauseMux = portMUX_INITIALIZER_UNLOCKED;

        // Ganho = volume (dB) x ReplayGain da musica tocando (com 1 dB de folga).
        ReplayGainMode rgMode = ReplayGainMode::Album;
        volatile float volumeGain = 0.0f;
        float trackGain = 1.0f;            // ReplayGain da musica atual
        float nextGain = 1.0f;             // da proxima (aplicado na troca gapless)
        float replayGainFor(const Mp3Info &info) const;
        void applyGain();

        bool decoderOpen = false;          // mp3->begin() foi chamado e ainda nao teve stop()
        volatile State state = State::Idle;
        volatile bool isFinished = false;
        uint32_t startOffsetSeconds = 0;   // posicao em que a musica comecou a tocar

        static void taskEntry(void *self);
        static void readerEntry(void *);
        void taskLoop();

        void closeLocked();                // fecha decodificador e arquivo (com o mutex)
        void fadeOutLocked();
        void finishPauseLocked();          // tarefa de audio: termina o pause pedido
        bool handoffLocked();              // fim do arquivo: segue no proximo sem silencio
        AudioFileSourceFS *openAt(const std::string &path, uint32_t offset);   // nullptr se falhar
        static void closeFile(AudioFileSourceFS *&f);              // fade-out e espera o DMA tocar o silencio (com o mutex)
};

#endif
