# Product

<!-- impeccable:product-schema 1 -->

## Platform

embedded

## Users

O próprio autor (projeto pessoal). Ouve a coleção de músicas no fone, no dia a dia e com o aparelho no bolso, sem celular e sem internet. Nenhum outro público confirmado.

## Product Purpose

KiMusic é um MP3 player portátil, 100% offline, construído do zero com ESP32-S3 e C++. Toca MP3 e FLAC do cartão SD com boa qualidade de som e boa autonomia de bateria. Também é um laboratório prático de sistemas embarcados, de hardware e de software. Sucesso: um aparelho usado de verdade no lugar do celular para ouvir música.

## Positioning

Um player dedicado, com identidade de Walkman: a tela de música é uma fita cassete desenhada em código (carretéis girando, fita passando de um lado para o outro) e os controles físicos seguem o layout da HiBy M500. Não depende de rede, conta nem aplicativo.

## Operating Context

- Uso com fone, no bolso. A música continua com a tela apagada; a coroa (volume) e o Play funcionam sem acender a tela.
- As músicas são copiadas para o cartão SD pelo modo USB (o cartão vira pendrive no PC) ou direto no cartão, que fica num módulo microSD na lateral.
- Capas: `/cover/<nome>.jpg|.png` no cartão, ou embutidas na tag; `tools/fetch_covers.py` baixa as que faltam.
- Desenvolvimento em PlatformIO, simulação no Wokwi (só com a tela ILI9341) e testes da lógica no PC (`test/host`).

## Capabilities and Constraints

- Hardware: ESP32-S3 (DevKitC-1, N16R8 com PSRAM), DAC PCM5102A, amplificador de fone MAX97220, medidor de bateria MAX17048.
- Tela: ILI9341 2,8" (320x240) ou ST7796 3,5" (480x320, LCDwiki MSP3525), em paisagem, sem toque. Interface em LVGL 8.3, desenhada em código (não no SquareLine).
- Controles: coroa (EC11) com clique, Próxima, Play, Anterior, Energia (tecla de apertar) e FN (deslizante com trava = controles travados). Atalhos com a coroa segurada.
- Tela de música em duas variantes (A: fita na tela toda; B: fita em cima e faixa de informações embaixo). Menu sobreposto com músicas, playlists (.m3u), Aleatório, Repetir, Favoritar e Configurações.
- Barra de estado: Play/Pause, Aleatório, Repetir, cadeado (travado), bateria em % (vermelha piscando quando fraca) e raio carregando.
- Energia: a tela escurece e apaga sozinha; com a tela apagada o firmware não desenha e a CPU cai para 80 MHz.
- Fontes com acentos (Latin-1) e ícones FontAwesome geradas com `lv_font_conv`; um ícone novo exige gerar a fonte de novo.
- Em aberto: se a tela de 3,5" funciona em 3,3 V ou precisa da bateria; o volume máximo com o MAX97220.

## Brand Commitments

- Identidade Walkman/cassete na tela de música.
- 100% offline: sem Wi-Fi, Bluetooth ou nuvem; só o cartão SD.
- Só controles físicos: sem toque na tela.
- Interface em português (PT-BR), com acentos.
- Nome: KiMusic.

## Evidence on Hand

- `readme.md`: visão geral, controles, menu e o que só dá para validar no hardware.
- `KiMusic/Documentação/Pinagem.md`: pinagem e ligações.
- `KiMusic/Documentação/Escopo_KiMusic.pdf` e `Escopo_KiMusic_v2.pdf`: escopo do projeto.
- `KiMusic/cad/` e `KiMusic/midia/`: carcaça e imagens dela.
- Músicas e capas de exemplo em `KiMusic/SD/`.
- Não há fotos da tela de 3,5" funcionando, medições de bateria ou de consumo, nem depoimentos de usuários.

## Product Principles

- A música vem primeiro: nada na interface pode fazer o áudio engasgar.
- Tudo funciona pelos controles físicos, inclusive de tela apagada e no bolso.
- A fita cassete é a identidade, não enfeite.
- Bateria importa: a tela só gasta energia quando alguém está olhando.
- Offline e simples: sem conta, sem rede, sem aplicativo.
