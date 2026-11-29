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
* LVGL 8.3 + SquareLine Studio (Interface)
* TFT_eSPI (Driver do display)
* ESP8266Audio (Decodificador MP3 + saída I2S)
* JPEGDEC e PNGdec (Capas do álbum)
* VS Code & Wokwi (Simulação)
* Git / GitHub

**Hardware Principal:**
* Microcontrolador: **ESP32-S3 (DevKitC-1)**
* Interface Visual: **Display ILI9341 (320x240)**
* Navegação: **Rotary Encoder + 4 botões**
* Armazenamento: **Módulo de Cartão SD**
* Saída: **DAC PCM5102A (I2S) e conexão P2**

A pinagem completa está em [`KiMusic/Documentação/Pinagem.md`](KiMusic/Documentação/Pinagem.md).

---

## 🎮 Controles

| Botão | Menu fechado | Menu aberto |
| :--- | :--- | :--- |
| **Encoder (girar)** | Volume ou posição, conforme o modo | — (no menu só os botões navegam) |
| **Central (clique)** | Play / Pause | Escolhe o item |
| **Central (toque duplo)** | Abre o menu (não pausa nem dá Play) | Fecha o menu |
| **Central (segurar 2 s, desligado)** | Liga | — |
| **Vol** (cima) | Liga/desliga o modo Volume (mostra a barra) | Sobe (no brilho: aumenta) |
| **Pos** (baixo) | Liga/desliga o modo Posição (5 s por passo) | Desce (no brilho: diminui) |
| **Prev** (esquerda) | Volta ao início da música; se ela acabou de começar, vai para a anterior | Volta uma página |
| **Next** (direita) | Próxima música | Escolhe o item (como o central) |

### Menu

```
Menu
 ├─ Músicas ................. músicas da lista atual; escolher uma começa a tocá-la (+ Voltar)
 ├─ Playlists ............... Favoritas, Todas as músicas, playlists .m3u do SD, Voltar
 ├─ Aleatório: <modo> ....... Desligado → Playlist → Geral
 ├─ Repetir: <modo> ......... Desligado → Todas → Uma
 ├─ Favoritar música ........ adiciona a música atual na playlist "Favoritas"
 ├─ Configurações
 │   ├─ Brilho: NN% ......... clique, Vol/Pos ajustam (10% a 100%), clique para salvar
 │   ├─ Desligar tela ....... apaga só a tela; a música continua (qualquer botão acende)
 │   ├─ Modo USB (PC) ....... o cartão vira pendrive no PC; ejete no PC (ou aperte Prev) para voltar
 │   ├─ Desligar ............ desliga o aparelho (para ligar: segurar o central 2 s)
 │   └─ Voltar
 └─ Voltar .................. fecha o menu
```

* **Modo USB:** ligue o USB-C no PC e escolha Configurações → Modo USB. A música para e o cartão aparece no Windows como unidade: copie as músicas e rode `python tools/fetch_covers.py E:\`. Ejete a unidade no Windows; o player lê o cartão de novo e volta para a tela de músicas. Apertar Prev (ou tirar o cabo) também sai, mas sem ejetar pode corromper o cartão.
* **Bateria:** a porcentagem aparece no canto superior direito (raio = cabo ligado). No Wokwi, o potenciômetro "Bateria" e a chave "Cabo USB" fazem esse papel.
* **Aleatório Playlist:** embaralha a lista atual. **Geral:** passa para todas as músicas do SD e embaralha.
* **Repetir Desligado:** no fim da lista volta para a primeira música e pausa. **Todas:** continua tocando. **Uma:** repete a atual.
* Brilho, volume e Repetir ficam salvos e voltam iguais ao ligar.
* **Capas:** JPEG (comum ou progressivo) e PNG, embutidas no MP3 ou em `/cover/<nome da música>.jpg|.jpeg|.png`. JPEG progressivo aparece mais quadriculado; PNG entrelaçado, de 16 bits ou com mais de 1500 px de largura não aparece.
* **Baixar capas que faltam:** na pasta `KiMusic`, rode `python tools/fetch_covers.py` (ou passe a pasta do cartão: `python tools/fetch_covers.py E:\`). Para cada MP3 sem capa, ele busca artista + título no iTunes e salva `cover/<nome>.jpg` em 140×140, o tamanho da tela. O primeiro resultado da busca pode ser a capa errada: apague o `.jpg` e ajuste a tag ou o nome para tentar de novo.
* **Limite:** até 500 músicas por lista e 50 playlists.

### Cartão SD

```
/music/**/*.mp3                 músicas, também em subpastas (ordem alfabética, até 500)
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
│  ├─ App           lê os botões e chama Player/Menu/Device
│  ├─ Config.hpp    pinagem e constantes
│  ├─ core/         regras do player e do menu (sem Arduino, testadas no PC)
│  ├─ input/        Encoder, Button (clique e pressão longa)
│  ├─ storage/      TrackList, SdCatalog (músicas e playlists do SD), DemoSource
│  ├─ system/       AudioEngine (MP3 → PCM5102A), Device (brilho/ajustes), Power
│  ├─ view/         Screen (LVGL) e ScreenView (liga o núcleo à tela)
│  └─ UI/           gerado pelo SquareLine Studio — não editar à mão
├─ lib/
│  ├─ media/        Mp3Info (tags/duração) e CoverDecoder (capa JPEG)
└─ test/host/       testes no PC
```

Fluxo: **botões → App → Player/Menu → ScreenView → Screen** e **Player → AudioEngine → DAC**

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
| **Chave dos módulos (MOSFET no GPIO 4)** | Não há MOSFET no `diagram.json` | Desligar pelo menu e medir o consumo com multímetro; ao religar, o SD e a tela voltam |
| **Desligar / apagar a tela** | O Wokwi ignora o sono do display e a luz de fundo | Menu → Configurações → Desligar tela / Desligar |
| **Modo USB (pendrive)** | Não há USB no simulador | Cabo no PC: o cartão aparece como disco; ejetar volta para o player |
| **Bateria e cabo USB-C** | O potenciômetro do Wokwi só imita a tensão | Conferir a % com um multímetro na bateria (3,3 V = 0%, 4,2 V = 100%) |
| **Clique central do encoder** | No Wokwi o clique no botão do KY-040 nem sempre chega ao firmware (igual no commit anterior) | Toque = Play/Pause, toque duplo = menu |
| **Subpastas com muitas músicas** | O cartão do Wokwi tem só 3 músicas | Pôr `/music/Artista/Álbum/*.mp3` e conferir a ordem e o tempo de inicialização |

---

## 📌 Foco Atual de Desenvolvimento

> **Objetivo da Sprint:** Fazer o display funcionar perfeitamente e implementar a lógica matemática de navegação do menu principal e avanço de tempo utilizando o Rotary Encoder em C++. 

---

## 👤 Autor

**Hugo "Infor" Marcondes**
[GitHub](https://github.com/inforgamer)
