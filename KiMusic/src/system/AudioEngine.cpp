// =============================================================================
//  system/AudioEngine.cpp  -  Implementacao (ver AudioEngine.hpp)
// =============================================================================
#include "system/AudioEngine.hpp"

#include <AudioFileSourceFS.h>
#include <AudioGeneratorMP3.h>
#include <AudioGeneratorFLAC.h>
#include <AudioOutput.h>
#include <driver/i2s.h>
#include <esp_task_wdt.h>
#include <esp_timer.h>

#include "system/BusStats.hpp"

// Tempo ocupado das tarefas de audio e de leitura (nucleo 0), para a carga no log.
static volatile uint64_t busyMicros = 0;

// -----------------------------------------------------------------------------
//  KiAudioOutput: saida I2S de 32 bits com volume e rampa
// -----------------------------------------------------------------------------
//  O decodificador entrega 16 bits. Aqui a amostra e multiplicada pelo ganho em
//  ponto flutuante e sai em 32 bits: atenuar nao joga fora bits (a -40 dB o
//  PCM5102A ainda recebe os 16 bits inteiros, so deslocados para baixo).
//  Toda mudanca de ganho anda em rampa de RAMP_MS (sem degrau audivel); a mesma
//  rampa faz o fade de play/pause, troca de faixa e desligar (setOpen).
//  XSMT (mudo do DAC): holdMute() deixa mudo ate o DMA encher de som novo.
//  O driver fica instalado entre musicas; stop() so zera o DMA.
//  Envio em blocos: os quadros vao para 'batch' e so seguem para o DMA de
//  BATCH_FRAMES em BATCH_FRAMES (uma chamada de i2s_write por bloco, nao por
//  amostra: a 80 MHz, com a tela apagada, o custo por chamada pesava). 'samples'
//  e 'unmuteIn' contam o que o DMA aceitou. flush() empurra o que sobrou.
class KiAudioOutput : public AudioOutput
{
    public:
        static constexpr float RAMP_MS = 8.0f;
        static constexpr int DMA_BUFS = 16, DMA_LEN = 128;   // 2048 quadros = ~46 ms a 44,1 kHz
        static constexpr uint32_t BATCH_FRAMES = 128;        // bloco local (1 KB) antes do i2s_write

        KiAudioOutput(uint8_t bck, uint8_t lrck, uint8_t dout, uint8_t mutePin)
            : bck(bck), lrck(lrck), dout(dout), mutePin(mutePin)
        {
            hertz = 44100;
            bps = 16;
            channels = 2;
        }

        volatile uint32_t samples = 0;

        // Ganho linear 0..1 (o volume em dB e convertido em AudioEngine::setVolume).
        bool SetGain(float f) override
        {
            if (f < 0.0f) f = 0.0f;
            if (f > 1.0f) f = 1.0f;
            target = f * 65536.0f;   // 65536 = ganho 1.0 (16 bits -> topo dos 32 bits)
            return true;
        }

        // Toca na taxa do arquivo (sem reamostrar). Trocar o relogio com som no DMA
        // estala: mudo, DMA zerado, nova taxa, e o som volta em fade quando o DMA encher.
        // (Na troca de faixa o fade-out ja aconteceu em AudioEngine::start.)
        bool SetRate(int hz) override
        {
            if (installed && (uint32_t)hz != (uint32_t)hertz) {
                holdMute();
                discard();                 // pendente na taxa antiga
                i2s_zero_dma_buffer(PORT);
                i2s_set_sample_rates(PORT, hz);
                gain = 0.0f;
                log_d("Audio: taxa %d Hz", hz);
            }
            hertz = hz;
            return true;
        }

        bool begin() override
        {
            if (!installed) {
                i2s_config_t cfg = {};
                cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
                cfg.sample_rate = hertz;
                cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
                cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
                cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
                cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
                cfg.dma_buf_count = DMA_BUFS;
                cfg.dma_buf_len = DMA_LEN;
                cfg.use_apll = true;
                cfg.tx_desc_auto_clear = true;   // silencio se o DMA esvaziar
                i2s_pin_config_t pins = {};
                pins.mck_io_num = I2S_PIN_NO_CHANGE;
                pins.bck_io_num = bck;
                pins.ws_io_num = lrck;
                pins.data_out_num = dout;
                pins.data_in_num = I2S_PIN_NO_CHANGE;
                if (i2s_driver_install(PORT, &cfg, 0, nullptr) != ESP_OK) {
                    return false;
                }
                i2s_set_pin(PORT, &pins);
                installed = true;
            }
            if (!keepDma) {
                discard();
                i2s_zero_dma_buffer(PORT);
            }
            return true;   // taxa: a da instalacao ou a ultima de SetRate
        }

        bool ConsumeSample(int16_t sample[2]) override
        {
            if (batchFill == BATCH_FRAMES) {
                send(0);
                if (batchFill == BATCH_FRAMES) {
                    return false;   // bloco cheio e DMA cheio: reenviada depois (sem avancar a rampa)
                }
            }
            MakeSampleStereo16(sample);
            float g = gain;
            float tgt = open ? target : 0.0f;
            if (g != tgt) {   // rampa: alcanca o alvo em RAMP_MS
                float step = 65536.0f * 1000.0f / (RAMP_MS * hertz);
                float diff = tgt - g;
                g = (diff > step) ? g + step : (diff < -step) ? g - step : tgt;
            }
            batch[batchFill][0] = (int32_t)(sample[RIGHTCHANNEL] * g);   // RIGHT_LEFT: direito no 1o slot
            batch[batchFill][1] = (int32_t)(sample[LEFTCHANNEL] * g);
            batchFill++;
            gain = g;
            if (batchFill == BATCH_FRAMES) {
                send(0);
            }
            return true;
        }

        // Empurra o bloco pendente para o DMA (espera abrir espaco). Fade-out,
        // pause e troca gapless: nada pendente se perde.
        void flush() override
        {
            for (int tries = 0; batchFill && tries < 20; tries++) {
                send(pdMS_TO_TICKS(10));
            }
            if (batchFill) discard();   // DMA parado (nao deveria): nao trava a tarefa
        }

        bool stop() override
        {
            if (installed && !keepDma) {
                discard();   // stop descarta o pendente junto com o DMA
                i2s_zero_dma_buffer(PORT);
            }
            return true;
        }

        // Troca de faixa sem silencio: o fim da anterior continua no DMA.
        bool keepDma = false;

        uint32_t rate() const { return hertz; }

        // Fade: false = rampa ate o silencio; true = rampa ate o volume.
        void setOpen(bool o) { open = o; }
        bool silent() const { return !open && gain == 0.0f; }

        // Tempo para o que ja esta no bloco e no DMA tocar (ms).
        uint32_t dmaMs() const { return 1000u * (DMA_BUFS * DMA_LEN + BATCH_FRAMES) / (hertz ? hertz : 44100) + 1; }

        void mute(bool on)
        {
            unmuteIn = 0;
            digitalWrite(mutePin, on ? LOW : HIGH);
        }
        void holdMute()   // mudo agora; som de novo quando o DMA estiver cheio
        {
            digitalWrite(mutePin, LOW);
            unmuteIn = DMA_BUFS * DMA_LEN;
        }

    private:
        static constexpr i2s_port_t PORT = I2S_NUM_0;
        uint8_t bck, lrck, dout, mutePin;
        bool installed = false;
        volatile bool open = false;
        volatile uint32_t unmuteIn = 0;   // amostras ate tirar o mudo (0 = nada pendente)
        float gain = 0.0f;              // ganho aplicado agora (x 65536), so a tarefa de audio mexe
        volatile float target = 0.0f;   // ganho pedido (x 65536)

        int32_t batch[BATCH_FRAMES][2];
        uint32_t batchFill = 0;         // quadros no bloco
        uint32_t batchSent = 0;         // bytes do inicio do bloco que o DMA ja aceitou (envio parcial)

        // Envia o que der do bloco; o que sobrar vai para o inicio e sai primeiro na proxima vez.
        void send(TickType_t wait)
        {
            uint32_t total = batchFill * sizeof(batch[0]);
            size_t written = 0;
            i2s_write(PORT, (uint8_t *)batch + batchSent, total - batchSent, &written, wait);
            uint32_t framesBefore = batchSent / sizeof(batch[0]);
            batchSent += written;
            uint32_t frames = batchSent / sizeof(batch[0]);
            accepted(frames - framesBefore);
            if (frames == batchFill) {
                batchFill = 0;
                batchSent = 0;
            } else if (frames > 0) {
                memmove(batch, batch[frames], (batchFill - frames) * sizeof(batch[0]));
                batchFill -= frames;
                batchSent -= frames * sizeof(batch[0]);
            }
        }

        void accepted(uint32_t frames)   // quadros que entraram no DMA
        {
            samples += frames;
            uint32_t left = unmuteIn;
            if (left && frames >= left) {
                unmuteIn = 0;
                digitalWrite(mutePin, HIGH);   // DMA cheio de som novo: tira o mudo
            } else if (left) {
                unmuteIn = left - frames;
            }
        }

        void discard()
        {
            batchFill = 0;
            batchSent = 0;
        }
};

// -----------------------------------------------------------------------------
//  RingSource: buffer circular entre a tarefa que le o SD e o decodificador
// -----------------------------------------------------------------------------
//  A tarefa "sdread" chama fillStep(): com o buffer abaixo da metade, le o SD
//  em blocos de READ_CHUNK ate quase encher. O decodificador so le da memoria,
//  entao uma leitura lenta do SD (o barramento e dividido com a tela, o FAT e
//  dividido com a capa) nao para o som. As duas tarefas ficam no nucleo 0.
class RingSource : public AudioFileSource
{
    public:
        volatile uint32_t underruns = 0;

        void setMemory(uint8_t *mem, uint32_t bytes) { buf = mem; size = bytes; }

        // Passa a ler 'f' (ja aberto e posicionado). nullptr = solta o arquivo (e o proximo).
        void attach(AudioFileSource *f)
        {
            xSemaphoreTake(io, portMAX_DELAY);
            src = f;
            nextSrc = nullptr;
            boundary = NONE;
            base = f ? f->getPos() : 0;
            curSize = f ? f->getSize() : 0;
            head = tail = 0;
            eof = false;
            refilling = true;
            xSemaphoreGive(io);
        }

        // Gapless: quando 'f' (ja posicionado) chegar, o anel continua nele logo
        // depois do fim do atual; o decodificador ve o fim no ponto da emenda.
        void queue(AudioFileSource *f)
        {
            xSemaphoreTake(io, portMAX_DELAY);
            nextSrc = f;
            xSemaphoreGive(io);
        }

        // Desiste do proximo. false se a leitura ja passou para ele (nao da para tirar).
        bool unqueue()
        {
            xSemaphoreTake(io, portMAX_DELAY);
            bool ok = boundary == NONE;
            if (ok) nextSrc = nullptr;
            xSemaphoreGive(io);
            return ok;
        }

        bool spliced() const { return boundary != NONE; }

        // O decodificador terminou o atual: o anel passa a ser o proximo arquivo.
        void advance()
        {
            xSemaphoreTake(io, portMAX_DELAY);
            tail = boundary;           // o que o decodificador anterior nao leu fica para tras
            base = nextBase - boundary;
            curSize = src ? src->getSize() : 0;
            boundary = NONE;
            xSemaphoreGive(io);
        }

        // Tarefa de leitura: true se leu algo.
        bool fillStep()
        {
            xSemaphoreTake(io, portMAX_DELAY);
            uint32_t n = 0;
            uint32_t used = head - tail;
            uint32_t chunk = size / 2 < READ_CHUNK ? size / 2 : READ_CHUNK;
            if (src && !eof) {
                if (used < size / 2) refilling = true;
                if (size - used < chunk) refilling = false;
            }
            if (src && eof && nextSrc && boundary == NONE) {   // emenda o proximo arquivo
                boundary = head;
                src = nextSrc;
                nextSrc = nullptr;
                nextBase = src->getPos();
                eof = false;
                refilling = true;
            }
            if (src && !eof && refilling) {
                uint32_t at = head % size;
                uint32_t len = chunk < size - at ? chunk : size - at;   // ate o fim do anel
                int64_t start = esp_timer_get_time();
                n = src->read(buf + at, len);
                uint32_t took = (uint32_t)(esp_timer_get_time() - start);
                busyMicros += took;
                BusStats::note(BusStats::SdRead, took);
                if (n == 0) {
                    if (src->getPos() < src->getSize()) BusStats::sdErrors++;   // parou antes do fim
                    eof = true;
                }
                head += n;
            }
            xSemaphoreGive(io);
            return n > 0;
        }

        uint32_t read(void *data, uint32_t len) override
        {
            uint8_t *out = (uint8_t *)data;
            uint32_t got = 0;
            bool counted = false;
            uint32_t waitedSince = 0;
            while (got < len) {
                uint32_t end = boundary != NONE ? boundary : head;
                uint32_t avail = end - tail;
                if (avail == 0) {
                    if (boundary != NONE || !src) break;   // fim deste arquivo (emenda) ou sem arquivo
                    if (eof && !nextSrc) break;            // fim (com proximo na fila: espera a emenda)
                    if (!counted) {
                        counted = true;
                        waitedSince = millis();
                        if (tail == 0) continue;   // comeco da musica: o anel ainda esta enchendo
                        underruns++;               // tocando e o SD nao acompanhou
                        log_w("Audio: underrun #%u (buffer do SD vazio)", (unsigned)underruns);
                    }
                    if (millis() - waitedSince > READ_TIMEOUT_MS) break;   // SD parou: trata como fim
                    vTaskDelay(1);
                    continue;
                }
                uint32_t at = tail % size;
                uint32_t n = len - got;
                if (n > avail) n = avail;
                if (n > size - at) n = size - at;
                memcpy(out + got, buf + at, n);
                tail += n;
                got += n;
            }
            return got;
        }

        bool seek(int32_t pos, int dir) override   // so SEEK_SET (o FLAC usa)
        {
            if (dir != SEEK_SET || !src || boundary != NONE) return false;
            xSemaphoreTake(io, portMAX_DELAY);
            bool ok = src->seek(pos, SEEK_SET);
            base = src->getPos();
            head = tail = 0;
            eof = false;
            refilling = true;
            xSemaphoreGive(io);
            return ok;
        }

        bool isOpen() override { return src != nullptr; }
        bool close() override { return true; }   // o AudioEngine fecha o arquivo
        uint32_t getSize() override { return curSize; }
        uint32_t getPos() override { return base + tail; }

    private:
        static constexpr uint32_t READ_CHUNK = 32 * 1024;
        // Anel vazio por mais que isto (~3 s de musica ja se foram): SD parado, a musica
        // termina e o Player pula. Menor = comandos que precisam do mutex esperam menos.
        static constexpr uint32_t READ_TIMEOUT_MS = 300;
        static constexpr uint32_t NONE = 0xFFFFFFFF;

        SemaphoreHandle_t io = xSemaphoreCreateMutex();
        AudioFileSource *volatile src = nullptr;
        AudioFileSource *volatile nextSrc = nullptr;
        volatile uint32_t boundary = NONE;   // head onde o proximo arquivo comeca
        uint32_t nextBase = 0;
        uint32_t curSize = 0;                // tamanho do arquivo que o decodificador le
        uint8_t *buf = nullptr;
        uint32_t size = 0;
        uint32_t base = 0;                 // posicao no arquivo do byte tail = 0
        volatile uint32_t head = 0;        // bytes escritos (contador, nao indice)
        volatile uint32_t tail = 0;        // bytes lidos
        volatile bool eof = false;
        bool refilling = true;
};

static RingSource ring;

// FLAC com salto por amostra (a biblioteca nao expoe; 'flac' e protegido).
class KiFlac : public AudioGeneratorFLAC
{
    public:
        bool seekSample(uint64_t sample) { return flac && FLAC__stream_decoder_seek_absolute(flac, sample); }
};

// Memoria do decodificador e do buffer alocada uma vez (sem fragmentar a RAM).
static uint8_t mp3Memory[AudioGeneratorMP3::preAllocSize()];
#ifdef BOARD_HAS_PSRAM
static uint8_t *bufferMemory = nullptr;   // ps_malloc em begin()
#else
static uint8_t bufferMemory[16 * 1024];   // sem PSRAM: anel pequeno (= BUFFER_BYTES)
#endif

AudioEngine::AudioEngine(fs::FS &f, uint8_t bck, uint8_t lrck, uint8_t dout, uint8_t muteP)
    : fs(f), pinBck(bck), pinLrck(lrck), pinDout(dout), pinMute(muteP) {}

void AudioEngine::begin()
{
#ifdef BOARD_HAS_PSRAM
    if (!bufferMemory) {
        bufferMemory = (uint8_t *)ps_malloc(BUFFER_BYTES);
        if (!bufferMemory) log_e("Audio: PSRAM sem espaco para o buffer");
    }
#endif
    ring.setMemory(bufferMemory, BUFFER_BYTES);

    pinMode(pinMute, OUTPUT);
    output = new KiAudioOutput(pinBck, pinLrck, pinDout, pinMute);
    output->mute(true);   // DAC mudo ate o primeiro buffer de som (holdMute em start)
    output->SetGain(0.0f);
    mp3 = new AudioGeneratorMP3(mp3Memory, sizeof(mp3Memory));
    flac = new KiFlac();

    lock = xSemaphoreCreateMutex();
    xTaskCreatePinnedToCore(taskEntry, "audio", TASK_STACK, this, TASK_PRIORITY, &task, TASK_CORE);
    xTaskCreatePinnedToCore(readerEntry, "sdread", READER_STACK, this, READER_PRIORITY, nullptr, TASK_CORE);
}

// Tarefa de leitura do SD: le em blocos enquanto houver espaco; senao descansa.
void AudioEngine::readerEntry(void *)
{
    for (;;) {
        if (!ring.fillStep()) {
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }
}

uint32_t AudioEngine::underruns() const
{
    return ring.underruns;
}

uint64_t AudioEngine::busyUs() const
{
    return busyMicros;
}

// -----------------------------------------------------------------------------
//  Tarefa de decodificacao (nucleo 0)
// -----------------------------------------------------------------------------

void AudioEngine::taskEntry(void *self)
{
    static_cast<AudioEngine *>(self)->taskLoop();
}

void AudioEngine::taskLoop()
{
    esp_task_wdt_add(nullptr);   // travou (SD pendurado, decodificador em laco): reinicia a placa
    for (;;) {
        esp_task_wdt_reset();
        bool busy = false;

        xSemaphoreTake(lock, portMAX_DELAY);
        finishPauseLocked();
        int64_t start = esp_timer_get_time();
        if (state == State::Playing && gen->isRunning()) {
            if (!gen->loop()) {            // fim do arquivo (ou erro de leitura)
                if (ring.getPos() + 8192 < ring.getSize()) {   // parou longe do fim
                    log_e("Audio: arquivo com erro ou SD falhou em %u de %u bytes; pulando",
                          (unsigned)ring.getPos(), (unsigned)ring.getSize());
                }
                if (!(nextFile && ring.spliced() && handoffLocked())) {
                    closeLocked();
                    isFinished = true;
                }
            }
            busy = true;
            busyMicros += (uint64_t)(esp_timer_get_time() - start);
        }
        xSemaphoreGive(lock);

        // Libera o nucleo (para a leitura do SD): os 16 buffers DMA guardam ~46 ms de som.
        vTaskDelay(busy ? 1 : pdMS_TO_TICKS(10));
    }
}

// -----------------------------------------------------------------------------
//  Comandos (chamados do loop principal)
// -----------------------------------------------------------------------------

bool AudioEngine::start(const std::string &path, const Mp3Info &info, uint32_t startSeconds)
{
    xSemaphoreTake(lock, portMAX_DELAY);
    fadeOutLocked();
    closeLocked();
    isFinished = false;

    // MP3: salta direto para o byte do segundo pedido. FLAC: comeca do inicio
    // (o decodificador precisa dos metadados) e salta por amostra depois.
    file = openAt(path, info.flac ? 0 : info.offsetForSecond(startSeconds));
    bool ok = file && bufferMemory;   // sem buffer (PSRAM cheia) nao toca
    if (ok) {
        ring.attach(file);
        output->samples = 0;
        startOffsetSeconds = startSeconds;
        trackGain = replayGainFor(info);
        applyGain();
        gen = info.flac ? (AudioGenerator *)flac : (AudioGenerator *)mp3;
        ok = gen->begin(&ring, output);
        decoderOpen = true;   // mesmo se falhar, stop() precisa limpar o que o begin() abriu
        if (ok && info.flac && startSeconds > 0 &&
            !flac->seekSample((uint64_t)startSeconds * info.sampleRate)) {
            startOffsetSeconds = 0;   // sem salto: toca do inicio
        }
        if (ok && info.flac) {
            log_i("Audio: FLAC %u Hz, %u bits (sai em 16 bits)",
                          (unsigned)info.sampleRate, (unsigned)info.bitsPerSample);
        }
    }

    if (ok) {
        state = State::Playing;
        output->holdMute();
        output->setOpen(true);   // fade-in a partir do silencio
    } else {
        // Sem conseguir ler a pasta de musicas, o cartao saiu (ou parou de responder).
        cardMissing = !file && !fs.exists(Config::MUSIC_FOLDER);
        log_e("Audio: nao foi possivel tocar %s%s", path.c_str(), cardMissing ? " (SD removido?)" : "");
        closeLocked();
    }
    xSemaphoreGive(lock);
    return ok;
}

// Pause sem o mutex: so comeca o fade-out e pede a pausa. A tarefa de audio
// termina (finishPauseLocked) quando o silencio ja tocou. Assim o Pause nunca
// fica preso atras do decodificador esperando o SD.
void AudioEngine::pause()
{
    if (state != State::Playing || pausePending) {
        return;
    }
    output->setOpen(false);
    pausePending = true;
}

// Tarefa de audio (com o mutex): fim do pause pedido.
void AudioEngine::finishPauseLocked()
{
    if (!pausePending || state != State::Playing) {
        return;
    }
    if (!output->silent()) {
        silentAt = 0;
        return;
    }
    if (silentAt == 0) {
        silentAt = millis() | 1;
    }
    if (millis() - silentAt < output->dmaMs()) {
        return;   // o fim da rampa ainda esta no DMA
    }
    output->flush();
    bool paused = false;
    portENTER_CRITICAL(&pauseMux);   // resume() pode ter cancelado agora
    if (pausePending) {
        pausePending = false;
        state = State::Paused;
        paused = true;
    }
    portEXIT_CRITICAL(&pauseMux);
    if (paused) {
        output->mute(true);
    }
    silentAt = 0;
}

void AudioEngine::resume()
{
    bool canceled = false;
    portENTER_CRITICAL(&pauseMux);
    if (pausePending) {          // pausa ainda nao terminou: so desfaz o fade
        pausePending = false;
        canceled = true;
    }
    portEXIT_CRITICAL(&pauseMux);
    if (canceled) {
        output->setOpen(true);
        return;
    }
    // Pausado o decodificador esta parado: o mutex esta livre.
    xSemaphoreTake(lock, portMAX_DELAY);
    if (state == State::Paused) {
        output->mute(false);     // o DMA so tem silencio (fade-out do pause)
        output->setOpen(true);   // fade-in
        state = State::Playing;
    }
    xSemaphoreGive(lock);
}

void AudioEngine::stop()
{
    xSemaphoreTake(lock, portMAX_DELAY);
    fadeOutLocked();
    closeLocked();
    isFinished = false;
    xSemaphoreGive(lock);
}

// Fade-out tocando: solta o mutex para a tarefa de audio continuar enviando
// amostras ate o ganho chegar a zero e o DMA tocar o silencio (~55 ms no total).
void AudioEngine::fadeOutLocked()
{
    output->setOpen(false);
    if (state != State::Playing) {
        return;
    }
    xSemaphoreGive(lock);
    uint32_t since = millis();
    while (!output->silent() && millis() - since < 50) {
        vTaskDelay(1);
    }
    vTaskDelay(pdMS_TO_TICKS(output->dmaMs()));
    xSemaphoreTake(lock, portMAX_DELAY);
    output->flush();   // o resto do bloco (silencio do fim da rampa) vai para o DMA
}

void AudioEngine::closeLocked()
{
    if (decoderOpen) {
        gen->stop();          // libera o decodificador e zera o DMA (KiAudioOutput::stop)
        decoderOpen = false;
    }
    ring.attach(nullptr);   // a tarefa de leitura solta os arquivos antes de fechar
    closeFile(file);
    closeFile(nextFile);
    nextPath.clear();
    state = State::Idle;
    pausePending = false;
    output->mute(true);
}

void AudioEngine::setVolume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;

    // Curva em dB: 1 = -60 dB ... 100 = 0 dB (0,6 dB por passo da roda); 0 = mudo.
    float gain = 0.0f;
    if (volume > 0) {
        float db = VOLUME_MIN_DB * (100 - volume) / 99.0f;
        gain = powf(10.0f, db / 20.0f);
    }

    if (!output) {
        return;   // begin() ainda nao foi chamado
    }
    // Sem o mutex: so muda o alvo da rampa (um float). A roda nunca espera o SD.
    // shortcut: corre com a troca de ReplayGain na emenda gapless; o proximo passo da roda corrige.
    volumeGain = gain;
    applyGain();
}

// Modo Album sem tag de album usa a de faixa (e vice-versa). Sem tag: sem ajuste.
float AudioEngine::replayGainFor(const Mp3Info &info) const
{
    if (rgMode == ReplayGainMode::Off) return 1.0f;
    float db = rgMode == ReplayGainMode::Album ? info.albumGainDb : info.trackGainDb;
    if (isnan(db)) db = rgMode == ReplayGainMode::Album ? info.trackGainDb : info.albumGainDb;
    if (isnan(db)) return 1.0f;
    return powf(10.0f, (db - RG_HEADROOM_DB) / 20.0f);
}

void AudioEngine::applyGain()
{
    output->SetGain(volumeGain * trackGain);   // SetGain limita a 1.0 (sem passar do fundo de escala)
}

AudioFileSourceFS *AudioEngine::openAt(const std::string &path, uint32_t offset)
{
    AudioFileSourceFS *f = new AudioFileSourceFS(fs);
    if (f->open(path.c_str()) && f->seek((int32_t)offset, SEEK_SET)) {
        return f;
    }
    closeFile(f);
    return nullptr;
}

void AudioEngine::closeFile(AudioFileSourceFS *&f)
{
    if (f) {
        f->close();
        delete f;
        f = nullptr;
    }
}

// Proxima faixa (gapless): abre ja e deixa na fila do anel. "" = nenhuma.
void AudioEngine::setNext(const std::string &path, const Mp3Info &info)
{
    xSemaphoreTake(lock, portMAX_DELAY);
    if (path != nextPath && (!nextFile || ring.unqueue())) {
        closeFile(nextFile);
        nextPath.clear();
        if (!path.empty() && state != State::Idle) {
            nextFile = openAt(path, info.flac ? 0 : info.offsetForSecond(0));
            if (nextFile) {
                nextPath = path;
                nextFlac = info.flac;
                nextGain = replayGainFor(info);
                ring.queue(nextFile);
            }
        }
    }
    xSemaphoreGive(lock);
}

// Fim do arquivo com o proximo ja emendado no anel: troca de decodificador sem
// fade, sem mudo e sem zerar o DMA (o fim da faixa anterior ainda esta tocando).
bool AudioEngine::handoffLocked()
{
    if (pausePending) {
        return false;   // pausando: termina aqui (o Player segue para a proxima no Play)
    }
    output->keepDma = true;
    output->flush();   // o fim da faixa que ainda esta no bloco nao pode se perder
    gen->stop();
    ring.advance();
    closeFile(file);
    file = nextFile;
    nextFile = nullptr;
    nextPath.clear();
    gen = nextFlac ? (AudioGenerator *)flac : (AudioGenerator *)mp3;
    bool ok = gen->begin(&ring, output);
    output->keepDma = false;
    if (!ok) {
        return false;   // o chamador fecha e avisa o fim
    }
    output->samples = 0;
    startOffsetSeconds = 0;
    trackGain = nextGain;
    applyGain();   // rampa de 8 ms, ~46 ms antes da emenda (latencia do DMA)
    advanced = true;
    return true;
}

uint32_t AudioEngine::position() const
{
    uint32_t rate = output ? output->rate() : 0;
    if (rate == 0) {
        return startOffsetSeconds;
    }
    return startOffsetSeconds + output->samples / rate;
}
