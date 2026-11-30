// =============================================================================
//  core/Player.cpp  -  Implementacao (ver Player.hpp)
// =============================================================================
#include "core/Player.hpp"

Player::Player(PlayerView &v) : view(v) {}

void Player::begin(const TrackSource &src, uint32_t nowMs)
{
    source = &src;
    now = nowMs;
    playing = false;

    buildOrder(0);
    loadAt(0);
    if (audio) audio->setVolume(currentVolume);
    view.volumeChanged(currentVolume);
    notifyStatus();
    notifyModes();
}

// -----------------------------------------------------------------------------
//  Ordem de reproducao
// -----------------------------------------------------------------------------

uint32_t Player::nextRandom()
{
    // xorshift32: simples, rapido e reproduzivel nos testes.
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

void Player::buildOrder(size_t first)
{
    const size_t count = source->count();
    order.resize(count);
    for (size_t i = 0; i < count; i++) {
        order[i] = i;
    }
    position = 0;
    if (count == 0) {
        return;
    }
    first %= count;

    if (shuffleMode == ShuffleMode::Off) {
        position = first;
        return;
    }

    // Embaralhado: a musica 'first' fica na frente e o resto e sorteado
    // (Fisher-Yates nas posicoes 1..count-1).
    order[0] = first;
    order[first] = 0;
    for (size_t i = count - 1; i > 1; i--) {
        size_t j = 1 + nextRandom() % i;   // j em [1, i]
        size_t tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
    }
}

void Player::setShuffle(ShuffleMode mode, const TrackSource *all)
{
    if (mode == ShuffleMode::All && all && all != source && all->count() > 0) {
        // Troca para todas as musicas, mantendo a que esta tocando se ela existir la.
        size_t keep = 0;
        bool found = false;
        for (size_t i = 0; i < all->count() && !currentPath.empty(); i++) {
            if (all->path(i) == currentPath) {
                keep = i;
                found = true;
                break;
            }
        }
        source = all;
        shuffleMode = mode;
        buildOrder(keep);
        if (!found) {
            loadAt(0);     // a musica atual nao esta na lista geral: comeca outra
        }
        notifyModes();
        return;
    }

    shuffleMode = mode;
    buildOrder(trackIndex());   // a musica atual continua tocando, so a ordem muda
    notifyModes();
}

bool Player::resume(const std::string &path, uint32_t seconds)
{
    for (size_t i = 0; source && !path.empty() && i < source->count(); i++) {
        if (source->path(i) != path) {
            continue;
        }
        playing = false;
        buildOrder(i);
        loadAt(position);
        elapsedSeconds = seconds < info.duration ? seconds : 0;   // o Play abre o audio nessa posicao
        notifyProgress();
        notifyStatus();
        return true;
    }
    return false;
}

void Player::setSource(const TrackSource &src, size_t startIndex, bool play)
{
    if (src.count() == 0) {
        return;
    }
    source = &src;
    failStreak = 0;   // falhas da lista anterior nao contam nesta
    if (shuffleMode == ShuffleMode::All) {
        shuffleMode = ShuffleMode::Playlist;   // escolher uma lista sai do "geral"
    }
    buildOrder(startIndex);
    playing = play;
    loadAt(position);
    notifyStatus();
    notifyModes();
}

// -----------------------------------------------------------------------------
//  Tempo
// -----------------------------------------------------------------------------

void Player::update(uint32_t nowMs)
{
    now = nowMs;

    // Salto de posicao adiado: so reabre o audio quando o avanco parou.
    if (seekPending && now - seekRequestedAt >= SEEK_DELAY_MS) {
        seekPending = false;
        if (playing) {
            audioPlayFrom(elapsedSeconds);
        }
    }

    if (!playing) {
        return;
    }

    if (usesAudio()) {
        if (audioError) {               // arquivo nao abriu: pula
            audioError = false;
            if (audio->mediaMissing()) {
                failStreak = 0;
                playing = false;
                notifyStatus();
                view.notice("Cartão SD removido");
                return;
            }
            if (failStreak >= source->count()) {
                // Nenhuma musica da lista abriu (ex.: SD removido): pausa em vez
                // de girar a lista para sempre.
                failStreak = 0;
                playing = false;
                notifyStatus();
                return;
            }
            finishTrack();
            return;
        }
        if (!audioLoaded || seekPending) {
            return;
        }
        if (audio->takeAdvanced()) {    // o backend ja esta tocando a proxima (sem silencio)
            handoff = true;
            finishTrack();
            handoff = false;
            return;
        }
        if (audio->finished()) {
            finishTrack();
            return;
        }
        queueNext();
        uint32_t pos = audio->position();
        if (pos > info.duration && info.duration > 0) pos = info.duration;
        if (pos != elapsedSeconds) {
            elapsedSeconds = pos;
            notifyProgress();
        }
        return;
    }

    // Relogio simulado: conta todos os segundos inteiros que passaram.
    while (playing && now - lastSecond >= 1000) {
        lastSecond += 1000;
        tickSecond();
    }
}

void Player::tickSecond()
{
    if (elapsedSeconds < info.duration) {
        elapsedSeconds++;
        notifyProgress();
    }
    if (elapsedSeconds >= info.duration) {
        finishTrack();
    }
}

void Player::finishTrack()
{
    if (repeatMode == RepeatMode::One) {
        restartTrack();
        return;
    }

    bool wasLast = position + 1 >= order.size();
    if (wasLast && shuffleMode != ShuffleMode::Off) {
        buildOrder(nextRandom() % order.size());   // nova volta embaralhada
        if (repeatMode == RepeatMode::Off) {
            playing = false;
        }
        loadAt(0);
    } else {
        if (wasLast && repeatMode == RepeatMode::Off) {
            playing = false;   // fim da lista: volta para a primeira e pausa
        }
        loadAt(position + 1);
    }

    if (!playing) {
        notifyStatus();
    }
}

// -----------------------------------------------------------------------------
//  Troca de musica
// -----------------------------------------------------------------------------

void Player::loadAt(size_t orderPosition)
{
    position = order.empty() ? 0 : orderPosition % order.size();
    size_t index = trackIndex();

    source->load(index, info);
    currentPath = source->path(index);
    elapsedSeconds = 0;
    lastSecond = now;
    seekPending = false;

    view.trackChanged(*source, index, info);
    notifyProgress();

    if (playing) {
        audioStartLoaded();
    } else {
        audioHalt();
    }
}

void Player::restartTrack()
{
    elapsedSeconds = 0;
    lastSecond = now;
    seekPending = false;
    notifyProgress();
    if (playing) {
        audioStartLoaded();
    } else {
        audioHalt();
    }
}

void Player::next()
{
    if (position + 1 >= order.size() && shuffleMode != ShuffleMode::Off) {
        buildOrder(nextRandom() % order.size());
        loadAt(0);
    } else {
        loadAt(position + 1);
    }
}

void Player::previous()
{
    // Ja tocou um pouco: volta ao inicio. Acabou de comecar: musica anterior.
    if (elapsedSeconds > RESTART_THRESHOLD) {
        restartTrack();
    } else {
        loadAt(position == 0 ? order.size() - 1 : position - 1);
    }
}

void Player::playTrack(size_t index)
{
    playing = true;
    failStreak = 0;   // escolha do usuario: tenta a lista toda de novo
    if (shuffleMode != ShuffleMode::Off) {
        buildOrder(index);        // a escolhida vira a primeira da nova ordem
        loadAt(0);
    } else {
        loadAt(index);
    }
    notifyStatus();
}

void Player::togglePlay()
{
    playing = !playing;
    lastSecond = now;   // relogio simulado: o proximo segundo comeca a contar agora

    if (usesAudio()) {
        if (playing) {
            if (audioLoaded && !seekPending) {
                audio->resume();
            } else {
                seekPending = false;              // ja abre na posicao atual
                audioPlayFrom(elapsedSeconds);
            }
        } else if (audioLoaded) {
            audio->pause();
        }
    }
    notifyStatus();
}

// -----------------------------------------------------------------------------
//  Audio
// -----------------------------------------------------------------------------

void Player::audioStartLoaded()
{
    if (handoff && usesAudio() && currentPath == queuedPath) {
        audioLoaded = true;   // ja esta tocando: so a tela e o tempo mudam
        audioError = false;
        queuedPath.clear();
        return;
    }
    audioPlayFrom(0);
}

// A musica que toca depois desta se nada for apertado (mesma regra de finishTrack).
// Fim da lista embaralhada: a nova ordem so e sorteada no fim, entao nao ha gapless.
void Player::queueNext()
{
    size_t next = order.size();   // nenhuma
    if (repeatMode == RepeatMode::One) {
        next = position;
    } else if (position + 1 < order.size()) {
        next = position + 1;
    } else if (repeatMode == RepeatMode::All && shuffleMode == ShuffleMode::Off) {
        next = 0;
    }
    std::string path = next < order.size() ? source->path(order[next]) : std::string();
    if (path == queuedPath) {
        return;
    }
    queuedPath = path;
    Mp3Info nextInfo;
    if (!path.empty()) {
        source->load(order[next], nextInfo);
    }
    audio->setNext(path, nextInfo);
}

void Player::audioPlayFrom(uint32_t seconds)
{
    queuedPath.clear();   // o backend esquece a proxima a cada start()/stop()
    if (!usesAudio()) {
        audioLoaded = false;
        return;
    }
    audioLoaded = audio->start(currentPath, info, seconds);
    audioError = !audioLoaded;
    failStreak = audioLoaded ? 0 : failStreak + 1;
}

void Player::audioHalt()
{
    queuedPath.clear();
    if (audio) {
        audio->stop();
    }
    audioLoaded = false;
    audioError = false;
}

// -----------------------------------------------------------------------------
//  Volume e posicao
// -----------------------------------------------------------------------------

void Player::setVolume(int value)
{
    if (value < VOLUME_MIN) value = VOLUME_MIN;
    if (value > VOLUME_MAX) value = VOLUME_MAX;
    currentVolume = value;
    if (audio) audio->setVolume(currentVolume);
    view.volumeChanged(currentVolume);
}

void Player::seekBy(int steps)
{
    int64_t target = (int64_t)elapsedSeconds + (int64_t)steps * POSITION_STEP;
    if (target < 0) target = 0;
    if (target > info.duration) target = info.duration;
    elapsedSeconds = (uint32_t)target;
    lastSecond = now;
    notifyProgress();

    // O audio so salta depois que o avanco parar (ver update()).
    if (usesAudio()) {
        seekPending = true;
        seekRequestedAt = now;
        if (!playing) {
            audioHalt();   // pausado: na volta do Play o audio abre ja na nova posicao
        }
    }
}

void Player::cycleReplayGain()
{
    setReplayGain(rgMode == ReplayGainMode::Off ? ReplayGainMode::Track :
                  rgMode == ReplayGainMode::Track ? ReplayGainMode::Album : ReplayGainMode::Off);
}

void Player::cycleRepeat()
{
    repeatMode = (repeatMode == RepeatMode::Off) ? RepeatMode::All :
                 (repeatMode == RepeatMode::All) ? RepeatMode::One : RepeatMode::Off;
    notifyModes();
}
