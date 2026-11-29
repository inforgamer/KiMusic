// =============================================================================
//  system/AudioEngine.cpp  -  Implementacao (ver AudioEngine.hpp)
// =============================================================================
#include "system/AudioEngine.hpp"

#include <AudioFileSourceFS.h>
#include <AudioFileSourceBuffer.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutput.h>
#include <driver/i2s.h>

// -----------------------------------------------------------------------------
//  Saida I2S de 32 bits que conta as amostras tocadas
// -----------------------------------------------------------------------------
//  O MP3 sai em 16 bits. Aplicar o volume em 16 bits joga fora resolucao (no
//  volume 25 o ganho e 1/16 e sobram ~12 bits). Aqui a amostra vira 32 bits
//  multiplicada pelo ganho, e o PCM5102A recebe os 16 bits inteiros atenuados.
//  O driver fica instalado entre musicas; stop() so zera o DMA.
class CountingI2S : public AudioOutput
{
    public:
        CountingI2S(uint8_t bck, uint8_t lrck, uint8_t dout) : bck(bck), lrck(lrck), dout(dout)
        {
            hertz = 44100;
            bps = 16;
            channels = 2;
        }

        volatile uint32_t samples = 0;

        bool SetGain(float f) override
        {
            if (f < 0.0f) f = 0.0f;
            if (f > 1.0f) f = 1.0f;
            gainQ16 = (int32_t)(f * 65536.0f);   // 65536 = ganho 1.0
            return true;
        }

        bool SetRate(int hz) override
        {
            hertz = hz;
            if (installed) i2s_set_sample_rates(PORT, hz);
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
                cfg.dma_buf_count = 16;
                cfg.dma_buf_len = 128;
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
            return SetRate(hertz);
        }

        bool ConsumeSample(int16_t sample[2]) override
        {
            MakeSampleStereo16(sample);
            int32_t frame[2] = {
                sample[RIGHTCHANNEL] * gainQ16,   // RIGHT_LEFT: direito no 1o slot (como a biblioteca)
                sample[LEFTCHANNEL] * gainQ16
            };
            size_t written = 0;
            i2s_write(PORT, frame, sizeof(frame), &written, 0);
            if (written == 0) {
                return false;   // DMA cheio: a amostra sera reenviada depois
            }
            samples++;
            return true;
        }

        bool stop() override
        {
            if (installed) i2s_zero_dma_buffer(PORT);
            return true;
        }

        uint32_t rate() const { return hertz; }

    private:
        static constexpr i2s_port_t PORT = I2S_NUM_0;
        uint8_t bck, lrck, dout;
        bool installed = false;
        volatile int32_t gainQ16 = 0;
};

// Memoria do decodificador e do buffer alocada uma vez (sem fragmentar a RAM).
static uint8_t mp3Memory[AudioGeneratorMP3::preAllocSize()];
#ifdef BOARD_HAS_PSRAM
static uint8_t *bufferMemory = nullptr;   // ps_malloc em begin()
#else
static uint8_t bufferMemory[16 * 1024];   // = BUFFER_BYTES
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

    pinMode(pinMute, OUTPUT);
    mute(true);

    output = new CountingI2S(pinBck, pinLrck, pinDout);
    output->SetGain(0.0f);
    mp3 = new AudioGeneratorMP3(mp3Memory, sizeof(mp3Memory));

    lock = xSemaphoreCreateMutex();
    xTaskCreatePinnedToCore(taskEntry, "audio", TASK_STACK, this, TASK_PRIORITY, &task, TASK_CORE);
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
            buffered->loop();              // completa o buffer com o que puder ler do SD
            if (!mp3->loop()) {            // fim do arquivo (ou erro de leitura)
                closeLocked();
                isFinished = true;
            }
            busy = true;
        }
        xSemaphoreGive(lock);

        // Libera o nucleo um pouco: os 16 buffers DMA guardam ~40 ms de som.
        vTaskDelay(busy ? 1 : pdMS_TO_TICKS(10));
    }
}

// -----------------------------------------------------------------------------
//  Comandos (chamados do loop principal)
// -----------------------------------------------------------------------------

bool AudioEngine::start(const std::string &path, const Mp3Info &info, uint32_t startSeconds)
{
    xSemaphoreTake(lock, portMAX_DELAY);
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
        buffered = new AudioFileSourceBuffer(file, bufferMemory, BUFFER_BYTES);
        output->samples = 0;
        startOffsetSeconds = startSeconds;
        ok = mp3->begin(buffered, output);
        decoderOpen = true;   // mesmo se falhar, stop() precisa limpar o que o begin() abriu
    }

    if (ok) {
        state = State::Playing;
        mute(false);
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
        state = State::Paused;
        mute(true);
        i2s_zero_dma_buffer(I2S_NUM_0);   // nao repete o ultimo pedaco
    }
    xSemaphoreGive(lock);
}

void AudioEngine::resume()
{
    xSemaphoreTake(lock, portMAX_DELAY);
    if (state == State::Paused) {
        state = State::Playing;
        mute(false);
    }
    xSemaphoreGive(lock);
}

void AudioEngine::stop()
{
    xSemaphoreTake(lock, portMAX_DELAY);
    closeLocked();
    isFinished = false;
    xSemaphoreGive(lock);
}

void AudioEngine::closeLocked()
{
    if (decoderOpen) {
        mp3->stop();          // libera o libmad e zera o DMA (CountingI2S::stop)
        decoderOpen = false;
    }
    delete buffered;
    buffered = nullptr;
    if (file) {
        file->close();
        delete file;
        file = nullptr;
    }
    state = State::Idle;
    mute(true);
}

void AudioEngine::setVolume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;

    // Curva quadratica: o ouvido percebe volume de forma logaritmica.
    // Ganho maximo 1.0 (sem distorcer); o minimo audivel e 1/64 (o I2S de 32 bits nao perde resolucao).
    float v = volume / 100.0f;
    float gain = v * v;
    if (volume > 0 && gain < 1.0f / 64) gain = 1.0f / 64;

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

void AudioEngine::mute(bool silent)
{
    digitalWrite(pinMute, silent ? LOW : HIGH);
}
