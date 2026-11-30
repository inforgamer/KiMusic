# Mapeamento de Pinos - ESP32-S3

## 📺 1. Tela ILI9341 2,8" ou ST7796 3,5" (mesmos pinos)

| Pino da Tela | Pino no ESP32-S3 |
| :--- | :--- |
| **CS** | 10 |
| **RST** | 14 |
| **D/C** | 9 |
| **MOSI** | 11 |
| **SCK** | 12 |
| **MISO** | **não ligar** (ver nota) |
| **LED** (luz de fundo) | 21 (PWM 25 kHz = brilho) |
| **VCC** | 3V3 pelo MOSFET do GPIO 1 (ver nota da 3,5") |
| **GND** | GND |

> **Tela de 3,5" (LCDwiki MSP3525, ST7796, sem toque):** a LCDwiki dá 5,0 V de trabalho para o módulo. **Medir antes:** ligar o VCC em 3,3 V e ver se a imagem e a luz de fundo ficam normais. Se funcionar, fica como está (3V3 chaveado pelo MOSFET do GPIO 1). Se não, o VCC vai para a bateria/5 V por uma segunda chave (ou pelo mesmo MOSFET, se ele passar a chavear a bateria), comandada pelo GPIO 1 (LOW = ligado). Atenção: para desligar, o gate de um MOSFET canal P na bateria tem que subir até a tensão da bateria (até 4,2 V), e o GPIO só chega a 3,3 V. Por isso o gate não pode ir direto no GPIO: use um transistor que puxe o gate para o GND, ou um load switch com pino de enable. O circuito fica para depois da medição. Os sinais continuam em 3,3 V. Sem chave nenhuma, a tela fica ligada na bateria mesmo com o aparelho desligado.
>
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

## 🔄 3. Coroa (encoder EC11 com clique)

| Pino da Coroa | Pino no ESP32-S3 |
| :--- | :--- |
| **CLK** (A) | 6 |
| **DT** (B) | 7 |
| **SW** (clique) | 16 |
| **VCC** | 3V3 |
| **GND** | GND |

> **Filtro:** um capacitor de 10 a 100 nF do CLK ao GND e outro do DT ao GND reduz o repique dos contatos (o firmware já filtra pela tabela de estados, mas ajuda).
>
> **Montagem na carcaça v2.1:** o clique da coroa é usado (menu, lista de músicas e atalhos com a coroa segurada): **não corte os pinos do botão**. Como eles batem perto da tela, corte-os a uns 2 mm do corpo e solde fios.

---

## 🎛️ 4. Botões, FN e LED (carcaça v2.1, como a HiBy M500)

Todos ligam o pino ao GND (o firmware usa o pull-up interno). Ordem na borda de cima, da esquerda: **FN, Próxima, Play, Anterior, Energia, coroa**.

| Controle | Pino no ESP32-S3 |
| :--- | :--- |
| **FN** (deslizante com trava: ligada = GND = controles travados) | 4 |
| **Próxima** | 8 |
| **Play/Pause** | 17 |
| **Anterior** | 18 |
| **Energia** (deslizante com mola: desliza e volta) | 5 (também acorda do deep sleep) |
| **LED** (faixa de luz da Energia, com resistor de 330 Ω para o GND) | 48 (aceso = ligado, fraco = travado, pisca = bateria ≤ 15%) |

> O LED fica no 48 porque na DevKitC-1 v1.1 o LED RGB da placa está no 38. Na v1.0 é o contrário: mude `Config::PIN_LED` para 38.

---

## 🔋 4b. I2C: medidor de bateria

| Ligação | Pino no ESP32-S3 |
| :--- | :--- |
| **SDA** | 47 |
| **SCL** | 2 |
| Medidor de bateria **MAX17048** | endereço 0x36 |

> Resistores de pull-up de 4,7 kΩ no SDA e no SCL para o 3V3 (muitos módulos já têm). Sem o MAX17048 a bateria não aparece e o LED não pisca. A tela não tem toque.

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
| **Energia** (deslizar e soltar) | Apaga/acende a tela; a música continua |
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
