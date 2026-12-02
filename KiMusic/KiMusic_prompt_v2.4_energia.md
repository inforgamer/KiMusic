# KiMusic — ajustes do firmware para a carcaça v2.4 (Energia rebaixada, sem LED)

Branch: `fix/hardware-v2` (a mesma da revisão v2, que já está feita: FN como trava, `PIN_LED`, ordem M500).

## O que mudou no hardware
- **Energia** deixou de ser o deslizante com mola e virou uma **tecla de apertar** (chave táctil 6×6 por baixo).
  Para não ser confundida com Próxima, Play e Anterior, ela fica **rebaixada** (0,8 mm abaixo da borda e da frente),
  é mais curta, fica mais afastada da Anterior e tem um **friso** no topo, como o botão de ligar de notebook.
  Continua no **GPIO 5** (acorda do deep sleep). Pode ganhar uma chave táctil mais dura (260 gf) só nela.
- **Sem LED.** A faixa de luz da Energia saiu da carcaça. Tudo o que o LED mostrava passa para a tela.
- **FN** continua sendo o deslizante com trava (GPIO 4, LOW = controles travados). Nada muda nela.

## 1. Energia: tecla de apertar
- Os tempos de `POWER_HOLD_MS` (2 s) continuam valendo. Só atualizar os comentários ("deslizante com mola" → "tecla rebaixada").
- Comportamento (mantém o atual):
  - toque curto: apaga/acende a tela, a música continua;
  - segurar 2 s: "Solte para desligar", salva e entra em deep sleep;
  - desligado, segurar 2 s: liga. Toque curto no deep sleep **não** liga (o `Power::handleWakeup` já faz isso: só conferir).
- A Energia funciona mesmo com a FN travada (já é assim).

## 2. Tirar o LED e mostrar tudo na tela
- Remover `Config::PIN_LED`, `LED_LEDC_CHANNEL` e o código que acende, apaga, deixa fraco ou pisca o LED.
- O que o LED mostrava vira indicação na tela (barra de status da fita):
  - **cadeado** enquanto a FN estiver travada;
  - **bateria** com a porcentagem do MAX17048 (já lido pelo `FuelGauge`);
  - **bateria fraca** (≤ `BATTERY_LOW_PERCENT`): ícone vermelho piscando e aviso de 2 s ao acender a tela.
- Com a FN travada e a tela apagada, apertar Próxima, Play ou Anterior acende a tela por 1,5 s mostrando "Travado" e o cadeado (sem executar o botão).
- **GPIO 48** fica livre. Usar como entrada `PIN_CHARGING` (opcional): o pino CHRG do TP4056 (dreno aberto, LOW = carregando), com pull-up interno. Carregando = ícone de raio na bateria. Sem o fio, o pino fica em HIGH e nada aparece.

## 3. Chave dos módulos (GPIO 1): polaridade configurável
A tela de 3,5" provavelmente precisa ser ligada na bateria (o fabricante dá 5 V; em 3,3 V a luz de fundo deve ficar fraca).
Nesse caso a chave vira um AO3401 (canal P) comandado por um AO3400 (canal N), e a lógica do GPIO 1 inverte.
- Criar `constexpr uint8_t MODULES_POWER_ON = LOW;` em `Config.hpp` (HIGH quando o circuito com o AO3400 for montado),
  e usar ele em `Power::modulesOn()` e `Power::modulesOff()` (hoje LOW e HIGH fixos), inclusive no hold antes do deep sleep.
- Atualizar `Documentação/Pinagem.md` seção 6 com os dois circuitos:
  - **tela em 3,3 V**: AO3401 no 3V3, gate no GPIO 1 com 100 kΩ para o 3V3, LOW = ligado (como hoje);
  - **tela na bateria**: AO3401 no B+ (saída OUT+ do TP4056), gate com 100 kΩ para o B+ e puxado para o GND por um AO3400;
    gate do AO3400 no GPIO 1 com 100 kΩ para o GND. HIGH = ligado. Um segundo AO3400 no mesmo GPIO 1 pode comandar o AO3401 do 3V3 dos outros módulos.

## 4. Áudio: amplificador de fone MAX97220
- O fone sai do **MAX97220**, não mais direto do DAC. Ligação: L/R do PCM5102A nas entradas do MAX97220
  (entrada negativa de cada canal no GND do áudio), saída L/G/R no jack P2.
- Se a placa tiver o pino **SHDN**, ligar no **GPIO 39** junto com o XSMT do DAC (os dois HIGH = som).
  Assim o firmware já desliga o amplificador quando muta. Conferir que o GPIO 39 fica em LOW no boot, na troca de música e antes do deep sleep (evita estalo).
- Ganho do MAX97220 no mínimo. Se mesmo assim ficar alto no fone, criar `VOLUME_MAX_PERCENT` em `Config.hpp` (começar em 70) e limitar o volume nele.
- Atualizar a seção 5 do `Pinagem.md` (hoje diz para ligar o P2 direto no DAC).

## 5. microSD lateral
O cartão sai do slot atrás da tela (difícil de acessar) para um **módulo microSD** na lateral da carcaça.
Usa os mesmos pinos (SPI 11/12/13, CS 15): nada muda no código. Só documentar no `Pinagem.md` seção 2.

## 6. Documentação e comentários
- `Config.hpp` e `Pinagem.md` seção 4: Energia = "tecla de apertar rebaixada (chave táctil 6×6)", tirar a linha do LED.
- `Pinagem.md` "GPIOs livres": tirar o 48 (vira `PIN_CHARGING`, opcional).
- Tabela de comandos no topo do `InputRouter.hpp` atualizada.

## 7. Testes
- `test/host/run_tests.ps1`: casos da Energia (toque curto, segurar 2 s, despertar com toque curto volta a dormir), cadeado na tela com FN travada.
- Builds `n16r8`, `n16r8-tela35` e `wokwi` sem avisos. No Wokwi, trocar o LED do `diagram.json` por nada (ou deixar e ignorar).

## Entregar
Diff por item, tabela de comandos nova, resultado dos testes e o que ficou pendente.
