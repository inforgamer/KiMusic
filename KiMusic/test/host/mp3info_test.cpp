// Teste do leitor de MP3 no PC (fora da placa).
//
// Compilar e rodar todos os testes (na pasta KiMusic):
//   powershell -File test/host/run_tests.ps1

#include "test_util.hpp"

#include <cmath>
#include <string>

// ---------- testes ----------

static void testRealFile(const char *path)
{
    std::printf("Arquivo real: %s\n", path);
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::printf("  (nao encontrado, pulando)\n"); return; }
    FileReader r(f);
    Mp3Info info;
    bool ok = readMp3Info(r, info);
    std::fclose(f);

    std::printf("  titulo:  %s\n  artista: %s\n  album:   %s\n  duracao: %u s (%u:%02u)\n",
                info.title.c_str(), info.artist.c_str(), info.album.c_str(),
                (unsigned)info.duration, (unsigned)info.duration / 60, (unsigned)info.duration % 60);
    CHECK_EQ(ok, true);
    if (std::strstr(path, "music.mp3")) {
        CHECK_EQ(info.title, std::string("Full Moon Full Life"));
        CHECK_EQ(info.artist, std::string("Azumi Takahashi"));
        CHECK_EQ(info.album, std::string("Persona 3 Reload Original Soundtrack"));
        CHECK_EQ(info.duration, 294u);   // 293,52 s calculados em Python
        CHECK_EQ(info.audioOffset, 185u); // logo depois da tag ID3v2 de 175 bytes
        CHECK_EQ(info.offsetForSecond(0), 185u);
        CHECK_EQ(info.offsetForSecond(info.duration), info.audioOffset + info.audioBytes);
        // Metade do tempo cai na metade do audio.
        CHECK_EQ(info.offsetForSecond(147), 185u + (uint32_t)((uint64_t)info.audioBytes * 147 / 294));
    }
}

static void testId3v23Utf16AndCbr()
{
    std::printf("ID3v2.3 UTF-16 + CBR\n");
    std::vector<uint8_t> frames;
    addFrame(frames, 3, "TIT2", textBody(1, utf16le(u"Canção", true)));
    addFrame(frames, 3, "TPE1", textBody(0, {'J', 'o', 0xE3, 'o'}));   // Latin-1 "João"
    addFrame(frames, 3, "TALB", textBody(3, ascii("Álbum UTF-8")));
    MemoryReader r;
    r.data = id3v2(3, frames, 64);
    addAudioFrames(r.data, 100);

    Mp3Info info;
    CHECK_EQ(readMp3Info(r, info), true);
    CHECK_EQ(info.title, std::string("Canção"));
    CHECK_EQ(info.artist, std::string("João"));
    CHECK_EQ(info.album, std::string("Álbum UTF-8"));
    CHECK_EQ(info.duration, 3u);   // 100 * 417 * 8 / 128000 = 2,6 s, arredonda para 3
}

static void testXing()
{
    std::printf("Xing VBR\n");
    MemoryReader r;
    addAudioFrames(r.data, 3);
    // Xing apos 4 (cabecalho) + 32 (side info) bytes do primeiro frame.
    const uint8_t xing[] = {'X', 'i', 'n', 'g', 0, 0, 0, 1, 0, 0, 0x2B, 0x11};   // 11025 frames
    std::memcpy(r.data.data() + 36, xing, sizeof(xing));

    Mp3Info info;
    CHECK_EQ(readMp3Info(r, info), true);
    CHECK_EQ(info.duration, 288u);   // 11025 * 1152 / 44100 = 288
}

static void testTlenAndV24()
{
    std::printf("ID3v2.4 + TLEN\n");
    std::vector<uint8_t> frames;
    addFrame(frames, 4, "TIT2", textBody(3, ascii("Faixa")));
    addFrame(frames, 4, "TLEN", textBody(0, ascii("185400")));
    MemoryReader r;
    r.data = id3v2(4, frames, 0);
    addAudioFrames(r.data, 5);

    Mp3Info info;
    CHECK_EQ(readMp3Info(r, info), true);
    CHECK_EQ(info.title, std::string("Faixa"));
    CHECK_EQ(info.duration, 185u);
}

static void testId3v1()
{
    std::printf("ID3v1\n");
    MemoryReader r;
    addAudioFrames(r.data, 10);
    std::vector<uint8_t> tag(128, 0);
    std::memcpy(tag.data(), "TAG", 3);
    std::memcpy(tag.data() + 3, "Velha Tag   ", 12);
    std::memcpy(tag.data() + 33, "Artista", 7);
    std::memcpy(tag.data() + 63, "Disco", 5);
    r.data.insert(r.data.end(), tag.begin(), tag.end());

    Mp3Info info;
    CHECK_EQ(readMp3Info(r, info), true);
    CHECK_EQ(info.title, std::string("Velha Tag"));
    CHECK_EQ(info.artist, std::string("Artista"));
    CHECK_EQ(info.album, std::string("Disco"));
}

static void testInvalid()
{
    std::printf("Arquivo sem audio\n");
    MemoryReader r;
    r.data = ascii("isto nao e um mp3, so texto qualquer....");
    Mp3Info info;
    CHECK_EQ(readMp3Info(r, info), false);
    CHECK_EQ(info.duration, 0u);
}

static void testFlac()
{
    std::printf("FLAC (STREAMINFO + Vorbis + PICTURE)\n");
    MemoryReader r;
    auto &d = r.data;
    auto be = [&d](uint32_t v) { for (int s = 24; s >= 0; s -= 8) d.push_back((uint8_t)(v >> s)); };
    auto le = [&d](uint32_t v) { for (int s = 0; s <= 24; s += 8) d.push_back((uint8_t)(v >> s)); };
    auto str = [&d](const char *t) { d.insert(d.end(), t, t + std::strlen(t)); };

    str("fLaC");
    d.insert(d.end(), {0x00, 0, 0, 34});                       // STREAMINFO
    d.insert(d.end(), 10, 0);
    d.insert(d.end(), {0x0A, 0xC4, 0x42, 0xF0});               // 44100 Hz, 2 canais, 16 bits
    be(44100 * 10);                                            // 10 s
    d.insert(d.end(), 16, 0);                                  // MD5
    d.insert(d.end(), {0x04, 0, 0, 4 + 1 + 4 + 4 + 11 + 4 + 12});   // VORBIS_COMMENT
    le(1); str("x"); le(2);
    le(11); str("title=Faixa");
    le(12); str("ARTIST=Banda");
    d.insert(d.end(), {0x86, 0, 0, 4 + 4 + 10 + 4 + 16 + 4 + 4});   // PICTURE (ultimo)
    be(3); be(10); str("image/jpeg"); be(0); d.insert(d.end(), 16, 0); be(4);
    uint32_t cover = (uint32_t)d.size();
    d.insert(d.end(), {0xFF, 0xD8, 0xFF, 0xE0});
    d.insert(d.end(), 100, 0);                                 // "audio"

    Mp3Info info;
    CHECK_EQ(readMp3Info(r, info), true);
    CHECK_EQ(info.flac, true);
    CHECK_EQ(info.sampleRate, 44100u);
    CHECK_EQ((int)info.bitsPerSample, 16);
    CHECK_EQ(info.duration, 10u);
    CHECK_EQ(info.title, std::string("Faixa"));
    CHECK_EQ(info.artist, std::string("Banda"));
    CHECK_EQ(info.coverFormat == CoverFormat::Jpeg, true);
    CHECK_EQ(info.coverOffset, cover);
    CHECK_EQ(info.coverSize, 4u);
    CHECK_EQ(std::isnan(info.trackGainDb), true);   // sem tag
}

static void testReplayGain()
{
    std::printf("ReplayGain (ID3 TXXX Latin-1 e UTF-16)\n");
    // TXXX Latin-1: 0, "REPLAYGAIN_TRACK_GAIN\0", "-6.54 dB"
    std::vector<uint8_t> f1 = {0};
    const char *k1 = "REPLAYGAIN_TRACK_GAIN", *v1 = "-6.54 dB";
    f1.insert(f1.end(), k1, k1 + std::strlen(k1) + 1);
    f1.insert(f1.end(), v1, v1 + std::strlen(v1));
    // TXXX UTF-16 LE com BOM: 1, FFFE "replaygain_album_gain" 0000, FFFE "+2.00 dB"
    std::vector<uint8_t> f2 = {1, 0xFF, 0xFE};
    for (const char *c = "replaygain_album_gain"; *c; c++) { f2.push_back((uint8_t)*c); f2.push_back(0); }
    f2.insert(f2.end(), {0, 0, 0xFF, 0xFE});
    for (const char *c = "+2.00 dB"; *c; c++) { f2.push_back((uint8_t)*c); f2.push_back(0); }

    std::vector<uint8_t> frames;
    for (auto *f : {&f1, &f2}) {
        uint32_t n = (uint32_t)f->size();
        frames.insert(frames.end(), {'T', 'X', 'X', 'X', (uint8_t)(n >> 24), (uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n, 0, 0});
        frames.insert(frames.end(), f->begin(), f->end());
    }
    MemoryReader r;
    uint32_t size = (uint32_t)frames.size();
    r.data = {'I', 'D', '3', 3, 0, 0, (uint8_t)((size >> 21) & 0x7F), (uint8_t)((size >> 14) & 0x7F),
              (uint8_t)((size >> 7) & 0x7F), (uint8_t)(size & 0x7F)};
    r.data.insert(r.data.end(), frames.begin(), frames.end());

    Mp3Info info;
    readMp3Info(r, info);
    CHECK_EQ(std::fabs(info.trackGainDb + 6.54f) < 0.001f, true);
    CHECK_EQ(std::fabs(info.albumGainDb - 2.0f) < 0.001f, true);
}

int main(int argc, char **argv)
{
    testFlac();
    testReplayGain();
    testId3v23Utf16AndCbr();
    testXing();
    testTlenAndV24();
    testId3v1();
    testInvalid();
    testRealFile(argc > 1 ? argv[1] : "SD/music/music.mp3");

    std::printf(testFailures() ? "\n%d FALHA(S)\n" : "\nTodos os testes passaram.\n", testFailures());
    return testFailures() ? 1 : 0;
}
