# KiMusic — ajustes do firmware para a carcaça v2.1 (tela 3,5", barra estilo HiBy M500)

Branch: `fix/hardware-v2`. A troca para o ST7796 já está feita (env `n16r8-tela35`); isto é o que ainda falta.

## 1. FN agora é chave deslizante com trava (não é mais botão)
Na carcaça v2.1 a FN é um deslizante que fica parado na posição (como o "control lock" da M500).
Hoje `InputRouter` trata a FN como botão momentâneo (toque < 500 ms liga o toque por 10 s,
segurar 3 s trava, FN + botão = atalhos). Com chave travante isso não funciona.
- FN ligada (LOW) = **controles travados** (só Energia e a própria FN funcionam); desligada = livre.
  Ler o estado no boot e a cada mudança, com debounce de 30 ms.
- Atalhos que usavam FN + botão passam para **clique da coroa segurado** + botão
  (Play = aleatório, Próxima = repetir, Anterior = favoritar, girar = brilho).
- Ligar o toque: clique curto da coroa com a tela já acesa (ou deixar o toque sempre ligado com a tela acesa).
- Atualizar a tabela de comandos no topo de `InputRouter.hpp` e os testes de host.
Se preferirmos manter a FN como botão, me avise que eu troco a peça na carcaça.

## 2. Energia: deslizante com mola
Continua momentânea (desliza e volta), então `POWER_HOLD_MS` segue valendo. Só atualizar o comentário.

## 3. Ordem física e LED
- `[DECISAO]` da ordem: fica a **Opção 2 (HiBy M500)**, da esquerda: FN, Próxima, Play, Anterior, Energia, coroa.
  Os pinos não mudam; só tirar o `[DECISAO]`.
- O "LED do FN" agora fica na faixa de luz da **Energia**, ao lado da coroa. Renomear `PIN_FN_LED` para
  `PIN_LED` e definir o que ele mostra (sugestão: aceso = ligado/tocando, pisca = bateria baixa,
  aceso fraco = controles travados). Confirmar 38 ou 48 na sua DevKitC e tirar o `[DECISAO]`.

## 4. Toque na tela de 3,5"
`Touch.cpp` tem `PANEL_W = 240` fixo (painel do 2,8"). O MSP3526 (FT6336U) é 320 x 480.
- Com `KIMUSIC_TELA_35`: `PANEL_W = 320` e conferir a conversão retrato -> paisagem para `SCREEN_ROTATION`.
- Se for comprar o MSP3525 (sem toque), `begin()` já detecta a ausência: só garantir que nada da interface dependa do toque.

## 5. Alimentação da tela
A LCDwiki dá 5,0 V de trabalho para o módulo de 3,5", e hoje o VCC da tela sai do 3V3 chaveado pelo
MOSFET (`PIN_MODULES_POWER`). Medir se o módulo funciona em 3,3 V; se não, o VCC vai para a bateria/5 V
com um segundo MOSFET (ou o mesmo, se chavear a bateria). Atualizar `Documentação/Pinagem.md`.

## 6. Coroa (EC11)
O clique da coroa é usado (segurar, atalhos): **não** cortar os pinos do botão. Na carcaça eles batem
perto da tela; cortar a uns 2 mm e soldar fios. Nada muda no código, só documentar.

## 7. Pendentes antigos
- `FN + clique da roda` (girar para retrato) ainda não feito: com a FN virando trava, decidir se fica ou sai.
- Testes: rodar `test/host/run_tests.ps1` e os builds `n16r8`, `n16r8-tela35` e `wokwi` sem avisos.

## Entregar
Diff por item, tabela de comandos nova, resultado dos testes e o que ficou pendente.
