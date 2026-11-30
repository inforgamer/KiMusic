// =============================================================================
//  system/AudioEngine.cpp  -  Implementacao (ver AudioEngine.hpp)
// =============================================================================
#include "system/AudioEngine.hpp"

#include <AudioFileSourceFS.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutput.h>
#include <driver/i2s.h>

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
class KiAudioOutput : public AudioOutput
{
    public:
        static constexpr float RAMP_MS = 8.0f;
        static constexpr int DMA_BUFS = 16, DMA_LEN = 128;   // 2048 quadros = ~46 ms a 44,1 kHz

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
                i2s_zero_dma_buffer(PORT);
                i2s_set_sample_rates(PORT, hz);
                gain = 0.0f;
                Serial.printf("Audio: taxa %d Hz\r\n", hz);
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
            i2s_zero_dma_buffer(PORT);
            return true;   // taxa: a da instalacao ou a ultima de SetRate
        }

        bool ConsumeSample(int16_t sample[2]) override
        {
            MakeSampleStereo16(sample);
            float g = gain;
            float tgt = open ? target : 0.0f;
            if (g != tgt) {   // rampa: alcanca o alvo em RAMP_MS
                float step = 65536.0f * 1000.0f / (RAMP_MS * hertz);
                float diff = tgt - g;
                g = (diff > step) ? g + step : (diff < -step) ? g - step : tgt;
            }
            int32_t frame[2] = {
                (int32_t)(sample[RIGHTCHANNEL] * g),   // RIGHT_LEFT: direito no 1o slot (como a biblioteca)
                (int32_t)(sample[LEFTCHANNEL] * g)
            };
            size_t written = 0;
            i2s_write(PORT, frame, sizeof(frame), &written, 0);
            if (written == 0) {
                return false;   // DMA cheio: a amostra sera reenviada depois (sem avancar a rampa)
            }
            gain = g;
            samples++;
            if (unmuteIn && --unmuteIn == 0) {
                digitalWrite(mutePin, HIGH);   // DMA cheio de som novo: tira o mudo
            }
            return true;
        }

        bool stop() override
        {
            if (installed) i2s_zero_dma_buffer(PORT);
            return true;
        }

        uint32_t rate() const { return hertz; }

        // Fade: false = rampa ate o silencio; true = rampa ate o volume.
        void setOpen(bool o) { open = o; }
        bool silent() const { return !open && gain == 0.0f; }

        // Tempo para o que ja esta no DMA tocar (ms).
        uint32_t dmaMs() const { return 1000u * DMA_BUFS * DMA_LEN / (hertz ? hertz : 44100) + 1; }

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

        // Passa a ler 'f' (ja aberto e posicionado). nullptr = solta o arquivo.
        void attach(AudioFileSource *f)
        {
            xSemaphoreTake(io, portMAX_DELAY);
            src = f;
            base = f ? f->getPos() : 0;
            head = tail = 0;
            eof = false;
            refilling = true;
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
            if (src && !eof && refilling) {
                uint32_t at = head % size;
                uint32_t len = chunk < size - at ? chunk : size - at;   // ate o fim do anel
                n = src->read(buf + at, len);
                if (n == 0) eof = true;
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
                uint32_t avail = head - tail;
                if (avail == 0) {
                    if (eof || !src) break;
                    if (!counted) {
                        counted = true;
                        waitedSince = millis();
                        if (tail == 0) continue;   // comeco da musica: o anel ainda esta enchendo
                        underruns++;               // tocando e o SD nao acompanhou
                        Serial.printf("Audio: underrun #%u (buffer do SD vazio)\r\n", (unsigned)underruns);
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
            if (dir != SEEK_SET || !src) return false;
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
        uint32_t getSize() override { return src ? src->getSize() : 0; }
        uint32_t getPos() override { return base + tail; }

    private:
        static constexpr uint32_t READ_CHUNK = 32 * 1024;
        static constexpr uint32_t READ_TIMEOUT_MS = 2000;

        SemaphoreHandle_t io = xSemaphoreCreateMutex();
        AudioFileSource *volatile src = nullptr;
        uint8_t *buf = nullptr;
        uint32_t size = 0;
        uint32_t base = 0;                 // posicao no arquivo do byte tail = 0
        volatile uint32_t head = 0;        // bytes escritos (contador, nao indice)
        volatile uint32_t tail = 0;        // bytes lidos
        volatile bool eof = false;
        bool refilling = true;
};

static RingSource ring;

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
        if (!bufferMemory) Serial.println("Audio: PSRAM sem espaco para o buffer");
    }
#endif
    ring.setMemory(bufferMemory, BUFFER_BYTES);

    pinMode(pinMute, OUTPUT);
    output = new KiAudioOutput(pinBck, pinLrck, pinDout, pinMute);
    output->mute(true);   // DAC mudo ate o primeiro buffer de som (holdMute em start)
    output->SetGain(0.0f);
    mp3 = new AudioGeneratorMP3(mp3Memory, sizeof(mp3Memory));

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

// -----------------------------------------------------------------------------
//  Tarefa de decodificacao (nucleo 0)
// -----------------------------------------------------------------------------

void AudioEngine::taskEntry(void *self)
{
    static_cast<AudioEngine *>(self)->taskLoop();
}

void AudioEngine::taskLoop()
{
    for (;;) {
        bool busy = false;

        xSemaphoreTake(lock, portMAX_DELAY);
        if (state == State::Playing && mp3->isRunning()) {
            if (!mp3->loop()) {            // fim do arquivo (ou erro de leitura)
                closeLocked();
                isFinished = true;
            }
            busy = true;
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

    file = new AudioFileSourceFS(fs);
    bool ok = file->open(path.c_str());
    if (ok) {
        // Salta direto para o byte correspondente ao segundo pedido.
        ok = file->seek((int32_t)info.offsetForSecond(startSeconds), SEEK_SET);
    }
    ok = ok && bufferMemory;   // sem buffer (PSRAM cheia) nao toca
    if (ok) {
        ring.attach(file);
        output->samples = 0;
        startOffsetSeconds = startSeconds;
        ok = mp3->begin(&ring, output);
        decoderOpen = true;   // mesmo se falhar, stop() precisa limpar o que o begin() abriu
    }

    if (ok) {
        state = State::Playing;
        output->holdMute();
        output->setOpen(true);   // fade-in a partir do silencio
    } else {
        Serial.printf("Audio: nao foi possivel tocar %s\r\n", path.c_str());
        closeLocked();
    }
    xSemaphoreGive(lock);
    return ok;
}

void AudioEngine::pause()
{
    xSemaphoreTake(lock, portMAX_DELAY);
    if (state == State::Playing) {
        fadeOutLocked();
        state = State::Paused;
        output->mute(true);
    }
    xSemaphoreGive(lock);
}

void AudioEngine::resume()
{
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
}

void AudioEngine::closeLocked()
{
    if (decoderOpen) {
        mp3->stop();          // libera o libmad e zera o DMA (KiAudioOutput::stop)
        decoderOpen = false;
    }
    ring.attach(nullptr);   // a tarefa de leitura solta o arquivo antes de fechar
    if (file) {
        file->close();
        delete file;
        file = nullptr;
    }
    state = State::Idle;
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

    if (!lock) {
        return;   // begin() ainda nao foi chamado
    }
    xSemaphoreTake(lock, portMAX_DELAY);
    output->SetGain(gain);
    xSemaphoreGive(lock);
}

uint32_t AudioEngine::position() const
{
    uint32_t rate = output ? output->rate() : 0;
    if (rate == 0) {
        return startOffsetSeconds;
    }
    return startOffsetSeconds + output->samples / rate;
}
