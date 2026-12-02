# 🎵 KiMusic

> Um MP3 Player *bare-metal* desenvolvido do zero utilizando ESP32-S3 e C++.

O **KiMusic** é um projeto pessoal focado na construção de um MP3 Player portátil 100% offline. O projeto une engenharia de hardware e desenvolvimento de software para entregar uma experiência de áudio customizada, servindo como um laboratório prático para o estudo de sistemas embarcados.

---

## 🔗 Central do Projeto (Notion)

Para manter este repositório focado no código-fonte, todo o gerenciamento de tarefas, arquitetura e documentação técnica estão hospedados publicamente no Notion. 

Acesse os links abaixo para entender os bastidores do projeto:

* 📊 **[Roadmap e Kanban](https://lavender-net-1b7.notion.site/3c1461dfd75280fab027f1dc8ac1a591?v=3c1461dfd75280969407000c7bf4fc61&source=copy_link)**: Acompanhe em tempo real o status das tarefas, o que está em desenvolvimento e os próximos passos.
* 📖 **[Documentação Oficial](https://lavender-net-1b7.notion.site/3c1461dfd752801bbebfe8c226dcdbdd?v=3c1461dfd752803693c8000c37c181f4&source=copy_link)**: Acesse o PRD (Visão Geral), decisões de arquitetura, lista completa de hardware e guias de compilação.

---

## 💻 Tecnologias e Hardware Base

O coração do projeto roda em **C++**, focando em controle de baixo nível e performance.

**Stack e Ferramentas:**
* C++ / Arduino framework
* PlatformIO
* LVGL 8.3 (Interface; a tela cassete é desenhada em código, em `view/Cassette`)
* TFT_eSPI (Driver do display)
* ESP8266Audio (Decodificadores MP3 e FLAC + saída I2S)
* JPEGDEC e PNGdec (Capas do álbum)
* VS Code & Wokwi (Simulação)
* Git / GitHub

**Hardware Principal:**
* Microcontrolador: **ESP32-S3 (DevKitC-1 N16R8, 16 MB de flash e 8 MB de PSRAM)**
* Interface Visual: **Display ILI9341 2,8" (320x240)** ou **ST7796 3,5" IPS (480x320, Elecrow / LCDwiki MSP3525)**, ver [Tela de 3,5"](#tela-de-35-st7796); a tela não tem toque
* Navegação: **coroa (EC11) com clique + Próxima, Play, Anterior, Energia (tecla de apertar) e FN (deslizante com trava)**, na ordem da HiBy M500
* Armazenamento: **módulo microSD na lateral da carcaça** (o slot atrás da tela fica sem uso)
* Áudio: **DAC PCM5102A (I2S)** → **amplificador de fone MAX97220** → **jack P2**
* Energia: **bateria 18650** → **carregador TP4056 USB-C com proteção** → **buck-boost TPS63020 (3,3 V)**; medidor de bateria **MAX17048** (I2C)
* Chave dos módulos: **MOSFETs AO3401/AO3400** no GPIO 1 (corta tela, SD, DAC e amplificador com o aparelho desligado)

A pinagem completa está em [`KiMusic/Documentação/Pinagem.md`](KiMusic/Documentação/Pinagem.md) e a lista de compras com preços em [`KiMusic/Documentação/KiMusic_Registro_Compras.md`](KiMusic/Documentação/KiMusic_Registro_Compras.md).

---

## 🧩 Carcaça (impressão 3D)

<p align="center">
  <img src="KiMusic/midia/carcaca_v2.5/KiMusic_v2.5_1_obliqua.png" width="49%" alt="KiMusic v2.5, frente" />
  <img src="KiMusic/midia/carcaca_v2.5/KiMusic_v2.5_6_obliqua_tras.png" width="49%" alt="KiMusic v2.5, tampa com a arte gravada" />
</p>

<p align="center">
  <img src="KiMusic/midia/carcaca_v2.5/KiMusic_v2.5_3_botoes_borda.png" width="90%" alt="Borda de cima: FN, Próxima, Play, Anterior, Energia e coroa" />
</p>

* **Modelada por código:** um script Python para o Fusion 360 (`KiMusic/cad/KiMusicCarcaca/KiMusicCarcaca.py`) gera todas as peças a partir de parâmetros e exporta os STL em `KiMusic/cad/stl_<versão>`. Versão atual: **v2.5**.
* **Medidas:** 120 × 78 × 28 mm, em duas metades (frente e tampa) presas por parafusos, com uma bandeja interna para as placas.
* **Controles no estilo HiBy M500:** a coroa aparece de frente num recorte no canto; Próxima, Play e Anterior são teclas em bloco; FN e Energia ficam separadas, em capas rasas, para não serem confundidas com as teclas de música.
* **Tela de 3,5" centralizada** e **arte gravada em baixo relevo** na tampa (desenho autoral + assinatura).
* **Sem LED:** tudo o que o LED mostrava fica na barra de estado da tela.
* **A ajustar com as peças em mãos:** espessura da tela no slot do SD, altura do EC11, alavanca do SS12D00 e o módulo microSD lateral. As imagens de cada versão ficam em `KiMusic/midia/`.

---

## 🎮 Controles (layout Walkman)

| Controle | Tela de música | Menu aberto |
| :--- | :--- | :--- |
| **Coroa (girar)** | Volume (a barra aparece por 1 s) | Move a seleção (no brilho: ajusta) |
| **Coroa (clique)** | Abre o menu (segurar 1 s e soltar: lista de músicas) | Escolhe o item |
| **Anterior** | Volta ao início da música; se ela acabou de começar, vai para a anterior (segurar: −5 s a cada 300 ms) | Volta uma página |
| **Próxima** | Próxima música (segurar: +5 s a cada 300 ms) | — |
| **Play/Pause** | Toca / pausa | Fecha o menu |
| **Energia** (tecla) | Toque: apaga/acende a tela. Segurar 2 s e soltar: desliga. Desligado, segurar 2 s: liga (toque curto não liga) | Igual |
| **FN** (deslizante com trava) | Ligada: trava os controles (cadeado "HOLD"; só Energia e FN funcionam). Desligada: livre. Vale também ao ligar o aparelho. Travado com a tela apagada, um botão acende a tela por 1,5 s com "Travado" | Igual |
| **Coroa segurada + Play** | Aleatório liga/desliga | — |
| **Coroa segurada + Próxima** | Repetir: Desligado → Todas → Uma | — |
| **Coroa segurada + Anterior** | Favorita a música atual | — |
| **Coroa segurada + girar** | Brilho ±5% (salvo ao soltar a coroa) | — |

* **Tela apagada:** a coroa (volume) e o Play continuam funcionando, como num Walkman; os outros botões só acendem a tela.
* **Coroa como modificador:** se a coroa segurada foi usada num atalho, soltá-la não abre o menu nem a lista.
* **Barra de estado:** cadeado com a FN travada; bateria em % (vermelha piscando em 15% ou menos, e o aviso "Bateria fraca" ao acender a tela); raio carregando (CHRG do TP4056 no GPIO 48, opcional).
* **Tela cassete:** duas variantes. A (padrão): fita na tela inteira com a capa na etiqueta. B: fita em cima e faixa de informações embaixo (`pio run -e variant-b`, ou `KIMUSIC_UI_VARIANT` no `Config.hpp`). Para comparar, o botão **BOOT** da placa (GPIO 0; no Wokwi, o botão "UI (BOOT)") troca A ↔ B com a música tocando. Os carretéis giram tocando e o rolo de fita diminui de um lado e cresce do outro conforme a música anda.

### Menu

```
Menu
 ├─ Músicas ................. músicas da lista atual; escolher uma começa a tocá-la (+ Voltar)
 ├─ Playlists ............... Favoritas, Todas as músicas, playlists .m3u do SD, Voltar
 ├─ Aleatório: <modo> ....... Desligado → Playlist → Geral
 ├─ Repetir: <modo> ......... Desligado → Todas → Uma
 ├─ Favoritar música ........ adiciona a música atual na playlist "Favoritas"
 ├─ Configurações
 │   ├─ Brilho: NN% ......... clique, a coroa ajusta (10% a 100%), clique para salvar
 │   ├─ ReplayGain: <modo> .. Desligado → Faixa → Álbum (padrão); iguala o volume pelas tags, vale na próxima música
 │   ├─ Desligar tela ....... apaga só a tela; a música continua (Energia acende)
 │   ├─ Modo USB (PC) ....... o cartão vira pendrive no PC; ejete no PC (ou aperte Anterior) para voltar
 │   ├─ Desligar ............ desliga o aparelho (para ligar: segurar Energia 2 s)
 │   └─ Voltar
 └─ Voltar .................. fecha o menu
```

* **Modo USB:** ligue o USB-C no PC e escolha Configurações → Modo USB. A música para e o cartão aparece no Windows como unidade: copie as músicas e rode `python tools/fetch_covers.py E:\`. Ejete a unidade no Windows; o player lê o cartão de novo e volta para a tela de músicas. Apertar Anterior também sai, mas sem ejetar pode corromper o cartão.
* **Bateria:** a porcentagem aparece na tela (medidor MAX17048, lido a cada 30 s). Abaixo de 5% o player avisa e desliga sozinho. No Wokwi não há medidor: a bateria não aparece.
* **Aleatório Playlist:** embaralha a lista atual. **Geral:** passa para todas as músicas do SD e embaralha.
* **Repetir Desligado:** no fim da lista volta para a primeira música e pausa. **Todas:** continua tocando. **Uma:** repete a atual.
* Brilho, volume, Repetir, Aleatório e ReplayGain ficam salvos e voltam iguais ao ligar; o player volta pausado na mesma música e posição.
* **Economia:** sem mexer, a tela escurece em 10 s e apaga em 30 s (a música continua; `Config::SCREEN_DIM_MS` / `SCREEN_OFF_MS`). Com a tela apagada a CPU cai para 80 MHz e a tela para de ser desenhada.
* **Capas:** JPEG (comum ou progressivo) e PNG, embutidas no MP3 ou em `/cover/<nome da música>.jpg|.jpeg|.png`. JPEG progressivo aparece mais quadriculado; PNG entrelaçado, de 16 bits ou com mais de 1500 px de largura não aparece.
* **Baixar capas que faltam:** na pasta `KiMusic`, rode `python tools/fetch_covers.py` (ou passe a pasta do cartão: `python tools/fetch_covers.py E:\`). Para cada MP3 sem capa, ele busca artista + título no iTunes e salva `cover/<nome>.jpg` em 140×140, o tamanho da tela. O primeiro resultado da busca pode ser a capa errada: apague o `.jpg` e ajuste a tag ou o nome para tentar de novo.
* **Limite:** até 500 músicas por lista e 50 playlists.

### Tela de 3,5" (ST7796)

* **Firmware:** `pio run -e n16r8-tela35 -t upload`. A flag `KIMUSIC_TELA_35` liga o driver ST7796 (480x320, SPI a 40 MHz, leitura a 16 MHz); os outros envs continuam com a ILI9341 2,8". O Wokwi fica na ILI9341 porque não simula o ST7796.
* **Ligação:** mesmos pinos da 2,8" (CS, RST, DC, MOSI, SCK, MISO, LED, SD_CS). O módulo não tem toque.
* **Alimentação:** a LCDwiki dá 5,0 V de trabalho para este módulo. Antes de ligar, confira no módulo se o VCC aceita 3,3 V. Se não aceitar, ligue o VCC no 5 V/bateria; os sinais continuam em 3,3 V. Nesse caso a chave dos módulos (MOSFET no GPIO 1) não corta mais a tela: o controlador fica em sono (SLPIN), mas ainda consome um pouco com o aparelho desligado.
* **Luz de fundo:** até ~95 mA (a 2,8" ~80 mA). Brilho padrão 60% (vale até o primeiro ajuste salvo) e apagada com a tela apagada.
* **Se a imagem sair errada:** cores invertidas → `-D TFT_INVERSION_ON` (ou `_OFF`) no `[tela] st7796` do `platformio.ini`; vermelho e azul trocados → `-D TFT_RGB_ORDER=TFT_BGR`; de cabeça para baixo → `Config::SCREEN_ROTATION = 3`.
* **Interface:** as medidas foram desenhadas em 320x240 e escalam pela resolução real (`view/Ui.hpp`); fontes um degrau acima (14→18, 16→22, 18→24) e capa na etiqueta de 94 px (decodificada em 188).

### Cartão SD

```
/music/**/*.mp3 e *.flac         músicas, também em subpastas (ordem alfabética, até 500; 1000 na N16R8); FLAC sai em 16 bits
/cover/<nome da música>.jpg     capa (.jpg, .jpeg ou .png), se o MP3 não tiver uma embutida
/playlists/<nome>.m3u           playlists (uma música por linha)
/playlists/Favoritas.m3u        criada pelo "Favoritar música"
```

Exemplo de playlist (`/playlists/Treino.m3u`):

```
#EXTM3U
/music/SoundHelix-Song-1.mp3
SoundHelix-Song-3.mp3
```

Linhas com `#` são ignoradas; um nome sem pasta é procurado em `/music`.

---

## 🗂️ Estrutura do Código

```
KiMusic/
├─ src/
│  ├─ main.cpp      setup()/loop(): cria e liga os módulos
│  ├─ App           lê a coroa e os botões (tarefa própria) e entrega ao InputRouter
│  ├─ Config.hpp    pinagem e constantes
│  ├─ core/         Player, Menu e InputRouter (o que cada botão faz); sem Arduino, testados no PC
│  ├─ input/        Encoder, Button (clique, segurar e repetir)
│  ├─ storage/      TrackList, SdCatalog (músicas e playlists do SD), DemoSource
│  ├─ system/       AudioEngine (MP3/FLAC → PCM5102A, sem silêncio entre faixas), Device (brilho/ajustes/bateria), Power,
│  │                FuelGauge (MAX17048)
│  └─ view/         Screen (LVGL), Cassette (tela Walkman) e ScreenView
├─ lib/
│  ├─ media/        Mp3Info (tags/duração de MP3 e FLAC), CoverDecoder (capa JPEG) e TitleText (título limpo)
├─ test/host/       testes no PC
├─ cad/             carcaça: script do Fusion 360, arte da tampa e STL de cada versão
├─ midia/           imagens da carcaça
└─ Documentação/    pinagem, escopo e registro de compras
```

Fluxo: **botões → App → InputRouter → Player/Menu → ScreenView → Screen** e **Player → AudioEngine → DAC**

### Simulação no Wokwi

O `wokwi.toml` copia a pasta `KiMusic/wokwi-sd/` para o cartão SD simulado. Ela é gerada a cada build (`tools/wokwi_sd.py`) a partir do `SD/`: cada MP3 fica com a tag inteira (título e capa) e só os primeiros 300 KB de áudio, porque o Wokwi não toca som e o `SD/` inteiro estoura a memória do simulador. Para testar uma música nova no Wokwi, ponha no `SD/` e compile. Músicas sem cabeçalho Xing/TLEN aparecem com duração curta por causa do corte.

### Testes no PC

Precisa do `g++` (MinGW-w64). Na pasta `KiMusic`:

```powershell
powershell -File test/host/run_tests.ps1
```

### ⚠️ Só dá para validar no hardware

O Wokwi não simula estas partes. Elas compilam e a lógica foi revisada, mas só dá para confirmar de verdade com a placa montada:

| O que | Por que o simulador não mostra | Como testar na placa |
| :--- | :--- | :--- |
| **Som (saída I2S de 32 bits com volume)** | O Wokwi não tem I2S no ESP32-S3; o firmware do Wokwi é compilado sem áudio (`KIMUSIC_NO_AUDIO`) | Tocar no volume 5, 25 e 100: sem chiado nem distorção, e o volume baixo sem "degraus" |
| **Luz de fundo em PWM de 25 kHz** | O Wokwi ignora a luz de fundo | Fone ligado, música pausada, brilho em 50%: não pode apitar |
| **Chave dos módulos (MOSFET no GPIO 1)** | Não há MOSFET no `diagram.json` | Desligar pelo menu e medir o consumo com multímetro; ao religar, o SD e a tela voltam |
| **Desligar / apagar a tela** | O Wokwi ignora o sono do display e a luz de fundo (o log mostra "Tela apagada") | Toque na Energia apaga; segurar 2 s desliga |
| **Modo USB (pendrive)** | Não há USB no simulador | Cabo no PC: o cartão aparece como disco; ejetar volta para o player |
| **Medidor de bateria (MAX17048, I2C)** | Não existe no Wokwi | A % aparece em até 30 s; conferir com multímetro (3,3 V ≈ 0%, 4,2 V = 100%) |
| **Atalhos com a coroa segurada (+ Play/Próxima/Anterior/girar)** | No Wokwi o mouse só aperta um botão por vez | Cobertos pelos testes no PC; na placa, conferir Aleatório, Repetir, Favoritar e brilho |
| **FN deslizante e cadeado** | No Wokwi a FN é uma chave deslizante | Ligar com a FN travada: cadeado "HOLD"; com a tela apagada, Play/Próxima/Anterior mostram "Travado" por 1,5 s; destravar volta ao normal |
| **Mudo do DAC + MAX97220 (GPIO 39)** | Sem áudio no Wokwi | Ligar, trocar de música e desligar com o fone: sem estalo |
| **Placa N16R8 (PSRAM)** | O diagrama usa a DevKitC N8 | `pio run -e n16r8 -t upload`; tocar uma música inteira sem engasgo |
| **Ligar segurando Energia** | O Wokwi não acorda do deep sleep | Desligado, segurar Energia 2 s e soltar: a tela tem que continuar acesa (o aperto que ligou não conta como toque) |
| **Tela 3,5" ST7796** | O Wokwi não simula o ST7796 | `pio run -e n16r8-tela35 -t upload`; conferir cores, rotação (conector à esquerda), menu e capa; deixar 30 min tocando mexendo na tela e ver "underruns" na linha "Saude:" do log |
| **Clique da roda** | No Wokwi o clique no botão do KY-040 nem sempre chega ao firmware (igual nas versões anteriores) | Clique = menu, segurar 1 s = lista de músicas |
| **Subpastas com muitas músicas** | O cartão do Wokwi tem só 3 músicas | Pôr `/music/Artista/Álbum/*.mp3` e conferir a ordem e o tempo de inicialização |

---

## 📌 Status Atual

* ✅ **Firmware:** player completo (MP3/FLAC, playlists, menu, tela cassete, trava, bateria na tela, modo USB). Testes no PC e builds `n16r8`, `n16r8-tela35` e `wokwi` passando.
* ✅ **Carcaça v2.5** modelada (Fusion 360), com arte na tampa.
* 🛒 **Peças a caminho** para o protótipo de mesa (protoboard ligada no USB): ESP32-S3 N16R8, tela 3,5", DAC, coroa, botões e chave da FN.
* ⏭️ **Próximos passos:**
  1. Montar o protótipo de mesa e validar na placa o que o Wokwi não simula (tabela acima).
  2. Medir as peças e ajustar a carcaça; imprimir um teste do canto dos botões.
  3. Montar a parte de energia e áudio (bateria, TP4056, TPS63020, MAX97220, MAX17048) e decidir se a tela vai em 3,3 V ou na bateria.
  4. Desenhar uma PCB que substitua a protoboard.

---

## 👤 Autor

**Hugo "Infor" Marcondes**
[GitHub](https://github.com/inforgamer)
