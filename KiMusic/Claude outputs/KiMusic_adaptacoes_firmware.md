# KiMusic — Mudanças de firmware para o redesenho "Walkman"

> Especificação para aplicar numa branch nova (sugestão: `feature/walkman-layout`).
> Base: código de 24/11/2026 (`src/main.cpp`, `App`, `core/`, `input/`, `storage/`, `system/`, `view/`).
> Escrito em 29/11/2026. Só programação e eletrônica ligada a pinos; design visual da carcaça fica fora.
> Itens marcados **[DECISÃO]** ainda não foram decididos: implemente de forma que trocar seja uma linha em `Config.hpp`.

---

## 1. Resumo do que muda

| Área | Hoje | Novo |
|---|---|---|
| Orientação | Paisagem 320×240 (`setRotation(1)`) | Continua paisagem como padrão; retrato vira opção (ver §8) |
| Volume | Encoder KY-040 + "modo Volume" (botão Vol) | Roda (encoder) **com clique**; girar = sempre volume |
| Avançar dentro da faixa | "Modo Posição" + encoder | **Segurar** Anterior/Próxima (repete a cada 300 ms) |
| Menu | Segurar botão central 3 s | **Clique da roda** abre/seleciona |
| Energia | Segurar central 2 s para ligar; desligar só pelo menu | **Chave deslizante com mola**: segurar 2 s liga/desliga; toque curto apaga/acende a tela |
| FN | Não existe | **Chave/tecla FN momentânea** = tecla modificadora (como o Fn do PC) + liga o toque |
| Toque | Não existe | **Tela capacitiva (I2C)**, desligada por padrão; FN liga por 10 s |
| LED | — | **LED do FN**: aceso = toque ativo |
| Tela de música | Layout SquareLine (`ui_Screen1`) | **Fita cassete** ocupando a tela, duas variantes para comparar (§7) |
| Bateria | Texto fixo "100%" | Medidor de bateria no I2C (§6) |
| Desligar de verdade | Periféricos continuam no 3V3 | **Chave MOSFET** nos periféricos (§6) |

Os modos `PlayerMode::Volume` e `PlayerMode::Position` deixam de existir.

---

## 2. Pinos (novo `Config.hpp`)

Placa assumida: ESP32-S3-DevKitC-1 **N16R8** (PSRAM octal ocupa GPIO 33–37).

| Função | GPIO | Antes | Observação |
|---|---|---|---|
| Roda A / B | 6 / 7 | Encoder CLK / DT | Igual |
| Roda — clique | 16 | Botão Volume | Novo uso |
| Chave de energia (momentânea, para GND) | 5 | Clique central | **Tem que ser o 5**: é o pino RTC que acorda do deep sleep (`Power::handleWakeup`) |
| Anterior | 18 | Anterior | Igual |
| Play/Pause | 17 | Botão Posição | Novo uso |
| Próxima | 8 | Próxima | Igual |
| FN (momentânea, para GND) | 4 | Livre | — |
| LED do FN | 38 **ou** 48 | Livre | Use o que **não** for o LED RGB da sua revisão da DevKitC (v1.0 = 48, v1.1 = 38) |
| I2C SDA / SCL | 47 / 2 | Livres | Compartilhado: toque + medidor de bateria (+ acelerômetro opcional) |
| Toque INT | — | — | Sem pino: o toque é lido por consulta (a LVGL já consulta a cada 30 ms) |
| Toque RST | — | — | Ligar no RST da tela (GPIO 14) no hardware |
| Chave MOSFET dos periféricos | 1 | Reservado p/ ADC da bateria | Liberado porque a bateria passa a ser medida no I2C |
| Tela CS / DC / RST | 10 / 9 / 14 | Igual | `platformio.ini` |
| SPI MOSI / SCK / MISO | 11 / 12 / 13 | Igual | **Desconectar fisicamente o SDO/MISO do display** (o SD continua usando o 13; manter `TFT_MISO=13` no ini) |
| SD CS | 15 | Igual | |
| Luz de fundo (PWM) | 21 | Igual | Subir PWM para 20 kHz (§9) |
| I2S BCK / LRCK / DIN | 40 / 41 / 42 | Igual | |
| DAC XSMT (mudo) | 39 | Igual | |

**[DECISÃO] Ordem física dos botões na borda de cima (aparelho deitado).** Duas opções:
- Opção 1, ordem natural deitado (esq.→dir.): FN, Anterior, Play, Próxima, Energia, Roda.
- Opção 2, ordem do HiBy M500 quando em pé (esq.→dir. deitado): FN, Próxima, Play, Anterior, Energia, Roda.

Como os botões são só pinos, deixe a atribuição **função → pino** numa tabela em `Config.hpp` (ex.: `constexpr uint8_t PIN_PREVIOUS = 18;`), para trocar sem mexer em lógica.

---

## 3. Entradas (`input/`)

### 3.1 Encoder (roda)
- Trocar a leitura por polling (`input/Encoder.cpp`) por **interrupção nos dois pinos com tabela de estados de quadratura** (ou contador PCNT via biblioteca `madhephaestus/ESP32Encoder`). Hoje ele perde passos quando o loop demora (capa, NVS, `lv_refr_now`).
- O ISR só acumula um contador `volatile int32_t`; `readRotate()` devolve e zera o acumulado (com seção crítica `portENTER_CRITICAL`).
- Um passo lógico = um clique (detent) da roda.

### 3.2 Botões
`input/Button` já tem debounce sem `delay()` e `LongPress`. Acrescentar:
- **`Repeat`**: depois de `holdMs`, dispara a cada `repeatMs` enquanto apertado (para Anterior/Próxima avançarem na faixa). Quando houve `LongPress`/`Repeat`, soltar **não** gera `Click`.
- Para Anterior e Próxima o `Click` passa a ser **ao soltar** (senão não dá para distinguir de segurar).
- Clique da roda: `Click` ao soltar e `LongPress` a 1 s.

### 3.3 Roteamento testável
Hoje o roteamento está em `App.cpp` (Arduino, não testado). Proposta:
- Criar `core/InputRouter.{hpp,cpp}` sem Arduino: recebe eventos (`InputEvent { Control, Kind }`), o estado do FN, se o menu está aberto, se a tela está apagada e se está travado; decide a ação.
- `App` só lê o hardware, converte para `InputEvent` e chama o router.
- Cobrir o router em `test/host/core_test.cpp` (incluir no `run_tests.ps1`).

---

## 4. Mapa de controles (lógica)

### 4.1 Uso normal (tela de música)
| Controle | Toque curto | Segurar |
|---|---|---|
| Roda (girar) | Volume ±1 por clique | — |
| Roda (clique) | Abre o menu | 1 s: **[DECISÃO]** abrir a biblioteca direto |
| Anterior | Faixa anterior (reinicia se já tocou > 3 s — `RESTART_THRESHOLD` atual) | Retrocede `POSITION_STEP` (5 s) a cada 300 ms |
| Play/Pause | Toca/pausa | — |
| Próxima | Próxima faixa | Avança 5 s a cada 300 ms |
| Energia (para cima) | Apaga/acende a tela | 2 s: desliga (`Device::powerOff()`) |
| FN sozinho (empurra e solta, < 500 ms, sem outro controle no meio) | Liga o toque por 10 s (LED aceso) | 3 s: **[DECISÃO]** travar/destravar todos os controles (HOLD por software) |

### 4.2 FN como tecla modificadora (segurar FN + outro controle)
| Combinação | Ação |
|---|---|
| FN + Play | Aleatório liga/desliga (`Player::setShuffle`) |
| FN + Próxima | Repetir: Desligado → Todas → Uma (`Player::cycleRepeat`) |
| FN + Anterior | Favoritar a faixa (`SdCatalog::addToFavorites`) |
| FN + girar roda | Brilho ±5 % (`Device::setBrightness`; gravar na NVS só ao soltar o FN) |
| FN + clique da roda | **[DECISÃO]** girar a interface (paisagem ↔ retrato), ver §8 |

Regras: se outro controle foi usado enquanto o FN estava segurado, soltar o FN **não** liga o toque. O LED pisca 2× rápido para confirmar uma combinação. Mostrar um aviso curto na tela ("Aleatório: ligado") — `Menu` já tem `notice`, dá para reaproveitar a ideia num toast global.

### 4.3 Menu aberto
| Controle | Ação |
|---|---|
| Girar roda | Move a seleção |
| Clique da roda | Seleciona |
| Anterior | Volta uma página / fecha |
| Play/Pause | Fecha o menu |
| Toque | **Fica ligado enquanto o menu estiver aberto** (LED aceso); toca no item para selecionar |

### 4.4 Tela apagada
Qualquer controle só acende a tela (comportamento atual), **exceto** roda (volume continua funcionando com a tela apagada, como no Walkman) e Play/Pause. **[DECISÃO]**

### 4.5 Travado (se o HOLD por software for aprovado)
Ignorar tudo, menos a chave de energia e o próprio FN de 3 s. Mostrar cadeado por 1 s ao apertar algo.

---

## 5. Toque capacitivo

- Módulo alvo: ILI9341 2,8" com toque capacitivo (controlador FT6206/FT6336, I2C, endereço 0x38). Confirmar o chip no módulo comprado.
- Driver mínimo próprio em `system/Touch.{hpp,cpp}` (ler registradores 0x02 = número de toques, 0x03–0x06 = X/Y), sem depender de biblioteca grande. `Wire.begin(47, 2)`, 400 kHz.
- Registrar na LVGL como `LV_INDEV_TYPE_POINTER`. Na `read_cb`: se `touchEnabled == false`, devolver sempre `LV_INDEV_STATE_REL` (assim nada é clicado sem querer).
- Converter coordenadas conforme a rotação ativa (o painel lê em retrato; com `setRotation(1)` é preciso trocar X/Y e espelhar um eixo — calibrar com 4 cantos).
- `touchEnabled` liga por: FN sozinho (10 s desde o último toque), menu aberto. Desliga ao estourar o tempo, ao fechar o menu ou ao apagar a tela.
- LED do FN = `touchEnabled`.
- Na tela de música, áreas tocáveis (só quando o toque estiver ligado): aleatório, repetir, favoritar, capa. O desenho fica para a fase de interface.

---

## 6. Energia

### 6.1 Chave com mola (GPIO 5)
- O fluxo atual já serve: `Power::handleWakeup(PIN_POWER, 2000)` acorda e exige 2 s apertado.
- Novo: ligado, segurar 2 s chama `Device::powerOff()` (hoje só existe pelo menu — manter o item do menu também). Mostrar "Solte para desligar" quando faltar 0,5 s.
- Toque curto (< 500 ms): `screenOff()` / `screenOn()`.

### 6.2 Chave MOSFET dos periféricos (GPIO 1)
- Hardware: P-MOSFET (ex.: AO3401) no 3V3 de tela, SD, DAC, amp e toque; **resistor de pull-up no gate** (desligado por padrão se o pino flutuar).
- Firmware: no início do `setup()`, antes de `screen.init()`: `pinMode(1, OUTPUT); digitalWrite(1, LOW)` (liga, P-MOS) e esperar ~50 ms.
- Em `Power::sleep()`: fechar arquivos, `digitalWrite(1, HIGH)` (desliga) e `gpio_hold_en(GPIO_NUM_1)` + `gpio_deep_sleep_hold_en()` para manter o nível no deep sleep. No wakeup, `gpio_hold_dis` antes de religar.
- Depois de religar, reinicializar o SD (`SD.end()`/`SD.begin()`), porque o cartão perdeu energia.

### 6.3 Medidor de bateria (I2C)
- MAX17048 (endereço 0x36) no mesmo I2C do toque; biblioteca `sparkfun/SparkFun MAX1704x Fuel Gauge Arduino Library`.
- Ler a cada 30 s; mostrar % na barra de estado; abaixo de 5 %: aviso e `powerOff()` automático (salvando ajustes).

### 6.4 Bateria
Célula maior (18650 ou 21700, já que o aparelho fica mais "gordinho"). Nada muda no firmware além do §6.3.

---

## 7. Tela de música: a fita cassete

Objetivo: a **tela inteira é uma fita**; as informações ficam dentro dela.

- **Etiqueta da fita**: título (grande), artista e álbum.
- **Carretéis**: giram só tocando; o "volume de fita" de cada carretel mostra o progresso (o da esquerda esvazia, o da direita enche).
- **Janela transparente entre os carretéis**: tempo decorrido / restante e a porcentagem.
- **Barra de estado** discreta: bateria, aleatório/repetir, cadeado, ícone de toque ligado.

Implementação:
- Nova view `view/CassetteView` implementando `PlayerView` (o `Player` não muda; só a view). Pode conviver com a `ScreenView` atual durante a transição.
- Construir a tela em código LVGL (não no SquareLine): o SquareLine não faz bem animação personalizada. O SquareLine pode continuar para telas estáticas, se quiser.
- Fundo da fita: imagem RGB565 pré-desenhada (arte própria) **ou** primitivas LVGL. Se for imagem de tela cheia: 320×240×2 = 150 KB em flash, ok.
- Carretéis: `lv_animimg` (LVGL 8.3) com **6 quadros de ~48×48 px** (carretel de 3 raios: 6 quadros de 20° fecham 120°), a 10–12 qps. Só a área dos carretéis é redesenhada.
- Fita enrolada: um círculo (`lv_obj` com `radius = LV_RADIUS_CIRCLE`) por carretel, com diâmetro entre `R_MIN` e `R_MAX` proporcional a `elapsed/duration`; atualizar 1×/s (já vem de `progressChanged`).
- Parar a animação em pausa e com a tela apagada (`statusChanged`).
- Textos: fontes com acentos (gerar Montserrat ou outra com faixa Latin-1 no conversor da LVGL) e remover a troca de acentos em `Screen::toDisplayText`.
- **Duas variantes para comparar**, escolhidas por `#define KIMUSIC_UI_VARIANT`:
  - `A` — fita ocupando a tela toda (como o HiBy M500 usa a tela inteira).
  - `B` — fita ocupando ~metade de cima + faixa de informações embaixo (como o Snowsky Echo Mini).
- Volume: barra sobreposta que some 1 s depois de parar de girar a roda.

---

## 8. Orientação

- Padrão: paisagem, como hoje (`tft.setRotation(1)`, LVGL 320×240).
- **[DECISÃO]** Retrato como opção (aparelho em pé, botões na lateral **esquerda** = girar 90° anti-horário → `setRotation(0)` ou `(2)`, conferir qual). Precisa de layouts próprios em 240×320 para a fita e o menu, e da conversão de coordenadas do toque.
- Troca manual por item de menu (e FN + clique da roda), salva na NVS. Automática só se entrar um acelerômetro no I2C (ex.: LIS3DH) — opcional.

---

## 9. Pendências da revisão anterior que continuam valendo

1. `Device::setBrightness` grava na NVS a cada passo: gravar só ao sair do ajuste.
2. Volume e Repetir só são salvos ao desligar pelo menu: salvar ~5 s após a última mudança.
3. PWM da luz de fundo em 5 kHz (`Screen::initBacklight`) → 20–25 kHz (fora da faixa audível).
4. Saída I2S em 32 bits aplicando o volume antes de cortar a resolução (hoje: 16 bits + ganho digital, perde bits no volume baixo).
5. `platformio.ini`: `monitor_speed = 115200`; remover `LOAD_GLCD`, `LOAD_FONT2`, `LOAD_FONT4` (a LVGL não usa); com placa N16R8 acrescentar `board_build.arduino.memory_type = qio_opi`, flash 16 MB e `-DBOARD_HAS_PSRAM`, e aumentar o buffer de áudio (hoje 16 KB) para 64–128 KB na PSRAM.
6. Ícone `ui_fila` (imagem 382×342, 482 KB) — some com a tela nova; apagar do `src/UI` se não for mais usado.
7. `TrackList::scanFolder`: subpastas, ordenação sem diferenciar maiúsculas.

---

## 10. Wokwi

- Atualizar `diagram.json`: botões novos nos pinos da §2; chave de energia e FN como `wokwi-pushbutton` (o `wokwi-slide-switch` trava, não volta sozinho); LED do FN com resistor.
- Verificar se o Wokwi simula o toque capacitivo do ILI9341; se não, testar o toque só no hardware.
- Atualizar `documentação/Pinagem.md` com a tabela da §2.

---

## 11. Critérios de aceite

- [ ] 100 voltas rápidas na roda sem perder nem inverter passo.
- [ ] Segurar Anterior/Próxima avança/retrocede na faixa; soltar não troca de faixa.
- [ ] Toque desligado por padrão: tocar na tela não faz nada; FN liga por 10 s com LED aceso.
- [ ] Todas as combinações FN + controle da §4.2 funcionam e não ligam o toque ao soltar o FN.
- [ ] Chave de energia: 2 s liga e desliga; toque curto apaga/acende a tela.
- [ ] Desligado, o consumo cai (medir com multímetro) e, ao religar, o SD volta a funcionar.
- [ ] Fita: carretéis giram só tocando, a fita muda de lado com o progresso, tempo e % na janela.
- [ ] Variantes A e B compilam e rodam para comparação.
- [ ] `test/host/run_tests.ps1` passa, incluindo os testes novos do `InputRouter`.
