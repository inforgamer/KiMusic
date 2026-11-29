# Mapeamento de Pinos - ESP32-S3

## 📺 1. Tela ILI9341 (Display)

| Pino da Tela | Pino no ESP32-S3 |
| :--- | :--- |
| **CS** | 10 |
| **RST** | 14 |
| **D/C** | 9 |
| **MOSI** | 11 |
| **SCK** | 12 |
| **MISO** | **não ligar** (ver nota) |
| **LED** (luz de fundo) | 21 (PWM 25 kHz = brilho) |
| **VCC** | 3V3 |
| **GND** | GND |

> **Brilho:** o pino LED agora vai no GPIO 21, controlado por PWM (antes ia direto no 3V3 e não dava para ajustar). Os módulos ILI9341 comuns (placa vermelha) já têm um transistor no pino LED, então o GPIO só fornece o sinal. Se o seu módulo não tiver (o LED puxaria mais de 20 mA do pino), use um transistor NPN (ex.: BC547 + resistor de 1 kΩ na base) entre o GPIO 21 e o LED.

---

> **MISO da tela solto:** a TFT_eSPI só escreve na tela. Em muitos módulos ILI9341 o MISO não solta o barramento quando a tela está desselecionada e atrapalha as leituras do SD, que usa o mesmo GPIO 13.

---

## 💾 2. Leitor MicroSD Card

> **Nota Técnica:** O barramento SPI (MOSI e SCK) é compartilhado com a tela para otimizar o uso do microcontrolador. O pino CS é o que define quem está "falando" no momento.

| Pino do Leitor SD | Pino no ESP32-S3 |
| :--- | :--- |
| **CS** | 15 |
| **SCK** | 12 |
| **DI (MOSI)** | 11 |
| **DO (MISO)** | 13 |
| **VCC** | 3V3 |
| **GND** | GND |

---

## 🔄 3. Roda (encoder KY-040 ou roda de volume com clique)

| Pino da Roda | Pino no ESP32-S3 |
| :--- | :--- |
| **CLK** (A) | 6 |
| **DT** (B) | 7 |
| **SW** (clique) | 16 |
| **VCC** | 3V3 |
| **GND** | GND |

> **Filtro:** um capacitor de 10 a 100 nF do CLK ao GND e outro do DT ao GND reduz o repique dos contatos (o firmware já filtra pela tabela de estados, mas ajuda).

---

## 🎛️ 4. Botões, FN e LED (layout Walkman)

Todos os botões ligam o pino ao GND (o firmware usa o pull-up interno).

| Botão | Pino no ESP32-S3 |
| :--- | :--- |
| **Energia** (chave/botão lateral) | 5 (também acorda do deep sleep) |
| **Anterior** | 18 |
| **Play/Pause** | 17 |
| **Próxima** | 8 |
| **FN** | 4 |
| **LED do FN** (com resistor de 330 Ω para o GND) | 38 (aceso = toque ligado) |

> O 48 também serve para o LED do FN (é o LED RGB da DevKitC); mude `Config::PIN_FN_LED`.

---

## 👆 4b. I2C: toque e medidor de bateria

| Ligação | Pino no ESP32-S3 |
| :--- | :--- |
| **SDA** | 47 |
| **SCL** | 2 |
| Toque capacitivo **FT6206/FT6336** | endereço 0x38 (RST junto com o da tela, GPIO 14) |
| Medidor de bateria **MAX17048** | endereço 0x36 |

> Resistores de pull-up de 4,7 kΩ no SDA e no SCL para o 3V3 (muitos módulos já têm). Sem o chip de toque o player funciona só pelos botões; sem o MAX17048 a bateria não aparece.

---

## 🎧 5. DAC PCM5102A (saída de áudio I2S → P2)

| Pino do PCM5102A | Ligação |
| :--- | :--- |
| **VIN** | 3V3 (ou 5V, o módulo tem regulador) |
| **GND** | GND |
| **BCK** | GPIO 40 |
| **LCK** (LRCK / WS) | GPIO 41 |
| **DIN** | GPIO 42 |
| **XSMT** (mudo) | GPIO 39 (HIGH = som, LOW = mudo) |
| **SCK** | GND (usa o PLL interno do DAC) |
| **FMT** | GND (formato I2S) |
| **FLT** | GND (filtro normal) |
| **DEMP** | GND (sem de-ênfase) |
| **L / G / R** (saída) | conector P2 (esquerdo / terra / direito) |

> **Módulo roxo com jumpers:** em muitos módulos SCK, FMT, FLT e DEMP já são configurados pelos jumpers de solda da parte de trás (H1L, H2L, H3L, H4L). Nesse caso, feche-os para o lado "L" (baixo) e ligue só VIN, GND, BCK, LCK, DIN e XSMT.
>
> O Wokwi não tem o PCM5102A: na simulação o firmware funciona normalmente, mas sem som.
>
> **Fone:** o PCM5102A entrega nível de linha (2,1 Vrms), forte demais para fone. Ligar o P2 direto serve para testar; na versão final ponha um amplificador de fone (ex.: TPA6132A2 ou MAX97220) no ganho mínimo entre o L/R e o P2.
>
> **Ruído:** alimente o DAC (e o amplificador) por um LDO separado e silencioso, mantenha curtos os fios do I2S, junte os terras num ponto só e afaste o DAC dos fios da luz de fundo.

---

## ⏻ 6. Ligar / Desligar

| Ação | Resultado |
| :--- | :--- |
| **Energia** (toque) | Apaga/acende a tela; a música continua |
| **Energia** (segurar 2 s e soltar) | Mostra "Solte para desligar", salva os ajustes e desliga (deep sleep) |
| Segurar **Energia 2 s** com o aparelho desligado | Liga |
| Ligar a alimentação ou apertar RESET | Liga direto |

> **Chave dos módulos (GPIO 1):** no deep sleep o ESP32-S3 gasta poucos microampères, mas o display, o SD e o DAC gastariam bem mais. Ligue o 3V3 desses três através de um MOSFET canal P (ex.: AO3401): source no 3V3, drain no VCC dos módulos, gate no GPIO 1 com um resistor de 100 kΩ do gate para o 3V3 (mantém desligado enquanto o ESP dorme). O firmware põe o GPIO 1 em LOW ao ligar e em HIGH (com hold) antes de dormir. Sem o MOSFET montado, o GPIO 1 só fica solto e nada muda.

---

## 🔋 7. Bateria e USB-C (carga + dados)

| Ligação | Pino no ESP32-S3 |
| :--- | :--- |
| **USB-C D−** | GPIO 19 (USB nativa, fixo) |
| **USB-C D+** | GPIO 20 (USB nativa, fixo) |
| **Bateria** | medidor MAX17048 no I2C (ver 4b), lido a cada 30 s; abaixo de 5% o player desliga sozinho |
| **USB-C CC1 e CC2** | 5,1 kΩ cada para o GND (sem isso, carregador USB-C não libera os 5 V) |
| **USB-C VBUS** | entrada do carregador da bateria |

> **Carregador:** o TP4056 carrega, mas o player não roda direito ligado na carga ao mesmo tempo. Um CI com caminho de energia (power-path, ex.: IP5306 ou BQ24074) deixa tocar música com o cabo ligado.
>
> **Regulador:** use um buck-boost de 3,3 V (a célula vai de 4,2 V a 3 V) ligado direto no pino 3V3 da placa.
>
> **Proteção:** use uma bateria com placa de proteção (corta em ~3 V) e, de preferência, um ESD nas linhas de dados (ex.: USBLC6-2).
>
> **Modo USB:** sai ao ejetar no PC ou apertando **Anterior**.

---

## 🧠 8. Placa N16R8 (opcional)

Com a ESP32-S3 N16R8 (16 MB de flash, 8 MB de PSRAM) use `pio run -e n16r8`: o buffer de áudio vai para a PSRAM e cresce de 16 KB para 128 KB (menos engasgo com SD lento). Nessa placa os GPIO 35, 36 e 37 são da PSRAM: não use.

---

## 📌 GPIOs livres

48 (LED RGB da DevKitC). Evite 3, 45 e 46 (pinos de boot).

> **GPIO 0 = botão BOOT** (já vem na DevKitC): com o player ligado, troca a fita entre as variantes A e B (depuração). Não segure ao ligar a placa, senão ela entra no modo de gravação.
