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
| **VCC** | chave dos módulos (GPIO 1): 3V3 ou bateria, ver seção 6 |
| **GND** | GND |

> **Tela de 3,5" (LCDwiki MSP3525, ST7796, sem toque):** a LCDwiki dá 5,0 V de trabalho para o módulo. **Medir antes:** ligar o VCC em 3,3 V e ver se a imagem e a luz de fundo ficam normais. Se funcionar, fica como está (3V3 chaveado pelo MOSFET do GPIO 1). Se não (a luz de fundo deve ficar fraca em 3,3 V), o VCC vai para a bateria pelo circuito "tela na bateria" da seção 6. Os sinais continuam em 3,3 V.
>
> **Brilho:** o pino LED agora vai no GPIO 21, controlado por PWM (antes ia direto no 3V3 e não dava para ajustar). Os módulos ILI9341 comuns (placa vermelha) já têm um transistor no pino LED, então o GPIO só fornece o sinal. Se o seu módulo não tiver (o LED puxaria mais de 20 mA do pino), use um transistor NPN (ex.: BC547 + resistor de 1 kΩ na base) entre o GPIO 21 e o LED.

---

> **MISO da tela solto:** a TFT_eSPI só escreve na tela. Em muitos módulos ILI9341 o MISO não solta o barramento quando a tela está desselecionada e atrapalha as leituras do SD, que usa o mesmo GPIO 13.

---

## 💾 2. Leitor MicroSD Card (módulo na lateral da carcaça)

> Na carcaça v2.5 o cartão sai do slot atrás da tela (difícil de alcançar) para um **módulo microSD na lateral**. Os pinos são os mesmos: nada muda no firmware. Use fios curtos no SPI (o barramento é dividido com a tela).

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

## 🎛️ 4. Botões e FN (carcaça v2.5, como a HiBy M500)

Todos ligam o pino ao GND (o firmware usa o pull-up interno). Ordem na borda de cima, da esquerda: **FN, Próxima, Play, Anterior, Energia, coroa**.

| Controle | Pino no ESP32-S3 |
| :--- | :--- |
| **FN** (deslizante com trava: ligada = GND = controles travados) | 4 |
| **Próxima** | 8 |
| **Play/Pause** | 17 |
| **Anterior** | 18 |
| **Energia** (tecla de apertar: chave táctil 6×6, visual igual ao da FN; pode ser uma de 260 gf) | 5 (também acorda do deep sleep) |
| **Carregando** (opcional: pino CHRG do TP4056, dreno aberto) | 48 (LOW = carregando: raio na bateria; sem o fio fica em HIGH pelo pull-up interno) |

> **Sem LED:** o que ele mostrava agora aparece na barra de estado da tela: cadeado com a FN travada, bateria com a porcentagem (vermelha piscando em 15% ou menos, com o aviso "Bateria fraca" ao acender a tela) e raio carregando.

---

## 🔋 4b. I2C: medidor de bateria

| Ligação | Pino no ESP32-S3 |
| :--- | :--- |
| **SDA** | 47 |
| **SCL** | 2 |
| Medidor de bateria **MAX17048** | endereço 0x36 |

> Resistores de pull-up de 4,7 kΩ no SDA e no SCL para o 3V3 (muitos módulos já têm). Sem o MAX17048 a bateria não aparece. A tela não tem toque.

---

## 🎧 5. DAC PCM5102A + amplificador de fone MAX97220 (I2S → P2)

| Pino do PCM5102A | Ligação |
| :--- | :--- |
| **VIN** | 3V3 (ou 5V, o módulo tem regulador) |
| **GND** | GND |
| **BCK** | GPIO 40 |
| **LCK** (LRCK / WS) | GPIO 41 |
| **DIN** | GPIO 42 |
| **XSMT** (mudo) | GPIO 39 (HIGH = som, LOW = mudo), junto com o SHDN do MAX97220 |
| **SCK** | GND (usa o PLL interno do DAC) |
| **FMT** | GND (formato I2S) |
| **FLT** | GND (filtro normal) |
| **DEMP** | GND (sem de-ênfase) |
| **L / R** (saída) | entradas positivas do MAX97220 (a negativa de cada canal no GND do áudio) |

| Pino do MAX97220 | Ligação |
| :--- | :--- |
| **IN+ L / IN+ R** | L / R do PCM5102A |
| **IN− L / IN− R** | GND do áudio |
| **SHDN** (se a placa tiver) | GPIO 39, junto com o XSMT (os dois HIGH = som) |
| **OUT L / G / OUT R** | conector P2 (esquerdo / terra / direito) |
| **Ganho** | no mínimo |

> **Módulo roxo com jumpers:** em muitos módulos SCK, FMT, FLT e DEMP já são configurados pelos jumpers de solda da parte de trás (H1L, H2L, H3L, H4L). Nesse caso, feche-os para o lado "L" (baixo) e ligue só VIN, GND, BCK, LCK, DIN e XSMT.
>
> O Wokwi não tem o PCM5102A: na simulação o firmware funciona normalmente, mas sem som.
>
> **Fone:** o P2 sai do MAX97220, não mais direto do DAC (2,1 Vrms é forte demais para fone). O GPIO 39 desliga o amplificador junto com o mudo do DAC: o firmware o põe em LOW logo no início do boot (antes de ligar os módulos), em toda troca de música e antes do deep sleep (preso em LOW durante o sono). Um resistor de 100 kΩ do GPIO 39 para o GND segura o mudo também nos primeiros milissegundos depois de ligar a alimentação. Se mesmo no ganho mínimo o volume máximo ficar alto demais, dá para limitar o volume no firmware.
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

> **Chave dos módulos (GPIO 1):** no deep sleep o ESP32-S3 gasta poucos microampères, mas a tela, o SD, o DAC e o amplificador gastariam bem mais. O nível que liga é `Config::MODULES_POWER_ON`; o firmware o aplica ao ligar e prende o nível contrário (hold) antes de dormir. Sem chave montada, o GPIO 1 só fica solto e nada muda.
>
> **Tela em 3,3 V** (`MODULES_POWER_ON = 0`, LOW = ligado, como hoje): um AO3401 (canal P) com source no 3V3, drain no VCC dos módulos e gate no GPIO 1, com 100 kΩ do gate para o 3V3.
>
> **Tela na bateria** (`MODULES_POWER_ON = 1`, HIGH = ligado): um AO3401 com source no B+ (saída OUT+ do TP4056), drain no VCC da tela e gate com 100 kΩ para o B+. O gate é puxado para o GND por um AO3400 (canal N): drain no gate do AO3401, source no GND, gate no GPIO 1 com 100 kΩ para o GND (desligado enquanto o ESP dorme ou reinicia). Um segundo AO3400 no mesmo GPIO 1 pode comandar o AO3401 do 3V3 dos outros módulos (SD, DAC, amplificador), já com a mesma lógica HIGH = ligado.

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

Nenhum sobrando na DevKitC (o 48 virou `PIN_CHARGING`, opcional; sem o fio, fica livre). Evite 3, 45 e 46 (pinos de boot).

> **GPIO 0 = botão BOOT** (já vem na DevKitC): com o player ligado, troca a fita entre as variantes A e B (depuração). Não segure ao ligar a placa, senão ela entra no modo de gravação.
