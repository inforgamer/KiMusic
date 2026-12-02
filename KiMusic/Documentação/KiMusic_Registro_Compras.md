# KiMusic — Registro de compras

Atualizado em 01/12/2026. Preços do AliExpress na Cyber Monday, com cupom aplicado. Os impostos são a estimativa mostrada no carrinho.

---

## Pedido 1 — Protótipo de mesa (protoboard ligada no USB)

Data: 01/12/2026 · Status: **no carrinho / a fechar**

| # | Item | Variante | Qtd | Preço | Imposto est. | Loja |
|---|------|----------|-----|-------|--------------|------|
| 1 | ESP32-S3-DevKitC-1 N16R8 | With USB Welded | 1 | R$ 65,19 | R$ 16,32 | keyestudio STEM education Store |
| 2 | Tela Elecrow 3,5" SPI IPS ST7796 touch capacitivo | — | 1 | R$ 120,59 (+ R$ 17,70 frete) | R$ 30,18 | ELECROW Official Store |
| 3 | DAC GY-PCM5102 (PCM5102A) | 1PCS | 1 | R$ 13,62 | ≈ R$ 3,42 | Nextronics Store |
| 4 | Encoder EC11 (coroa) | 15mm Half handle / 2pcs | 1 | R$ 14,21 | R$ 3,60 | Loja oficial ZANHDZBF |
| 5 | Kit botões tácteis 6×6 mm, 10 valores | 100pcs | 1 | R$ 26,49 | R$ 6,66 | Chip Horizon Store |
| 6 | Chave deslizante SS12D00 (FN) | C / 20 peças | 1 | R$ 7,93 | R$ 2,04 | Repair-parts Store |
| 7 | Cartão microSD | **16 ou 32 GB** (a confirmar) | 1 | ≈ R$ 12–20 | ≈ R$ 2,50 | Somnambulist (Flash Memory Store) ou SanDisk/Kingston no ML |
| 8 | Protoboard 830 pontos | — | 2 | ≈ R$ 15–25 | — | **a adicionar** (`breadboard 830 points`) |
| 9 | Kit jumpers Dupont M-M / M-F / F-F | 40 de cada | 1 | ≈ R$ 8–12 | — | **a adicionar** (`dupont jumper wire 40pcs male female kit`) |

**Total estimado do pedido 1: ≈ R$ 395–400** (itens ≈ R$ 305 + frete da tela R$ 17,70 + impostos ≈ R$ 70–75).
A planilha previa R$ 312,82 para "Agora", mas sem impostos nem frete.

**Antes de fechar o pedido:**
- [ ] O cupom de R$ 29 off acima de R$ 170 continua aplicado.
- [ ] O frete grátis dos itens Choice continua (mínimo de R$ 99).
- [ ] Protoboards e jumpers foram adicionados.
- [ ] Cartão microSD: escolher 16 ou 32 GB.

**Quando chegar:**
- [ ] Testar o microSD no **H2testw**, para ver se a capacidade é real, e formatar em FAT32.
- [ ] Soldar a barra de pinos do DAC com o estanho de 1 mm.
- [ ] Medir a espessura da tela no slot SD (TELA_PROF) e o deslocamento da área ativa (TELA_AA_POS) para o CAD.
- [ ] Ver se há um jumper **J1** atrás da tela. Testar a tela alimentada em **3,3 V**: imagem e brilho da luz de fundo. O fabricante especifica 5 V.
- [ ] Medir o EC11: altura da bucha e comprimento do eixo.
- [ ] Medir a alavanca e o corpo do SS12D00.
- [ ] Fotografar o verso do DAC para conferir os jumpers XSMT e H1L–H4L.

---

## Pedido 2 — Energia, áudio e portátil (depois que a protoboard funcionar)

Status: **planejado**. Itens já escolhidos e verificados (01/12/2026):

| # | Item | Variante | Qtd | Preço ref. | Busca / loja |
|---|------|----------|-----|------------|--------------|
| 1 | Carregador TP4056 Type-C com proteção | 18650 Type-c / 2PCS | 1 | R$ 7,58 | Cohai Store |
| 2 | Conversor buck-boost TPS63020 | **3.3V** / 1 PCS | 1 | R$ 35,39 | Loja FLW Loja de Tecnologia · **medir a saída antes de ligar** |
| 3 | Amplificador de fone MAX97220 | 1 PCS | 1 | R$ 42,99 | Loja FLW Loja de Tecnologia |
| 4 | Jack P2 3,5 mm de painel | PJ-320F / 10PCS | 1 | R$ 11,90 | LQIH Official Store (pode reduzir a quantidade) |
| 5 | Medidor de bateria MAX17048 (opcional) | — | 1 | R$ 31,39 + R$ 31,02 frete | Shenzhen icstation · procurar uma opção Choice sem frete |
| 6 | MOSFET AO3400 (canal N) | AO3400 | 1 pacote | R$ 11,34 | Shop Hui Li Long Store |
| 7 | MOSFET AO3401 (canal P) | AO3401 | 1 pacote | R$ 11,34 | Shop Hui Li Long Store |
| 8 | Adaptador SOT23-3 → DIP SIP3 | Green / 10 pcs | 1 | R$ 13,69 | Have a Good Day Store |
| 9 | Fluxo em gel RMA-223 | 10cc set | 1 | R$ 13,75 | Lucky Clover Store |
| 10 | Estanho JCD 60/40 com fluxo | 20g 0.6mm | 1 | R$ 12,69 | JCD Official Store |
| 11 | Kit de resistores filme metálico 1% 1/4W | 300PCS with box | 1 | R$ 19,14 | LXQY Store |
| 12 | Módulo microSD lateral (SPI, 3,3 V) | 1pcs Micro SD module | 1–3 | R$ 7,85 | Shop1105208782 Store |
| 13 | 2º DAC GY-PCM5102 (reserva, opcional) | 1PCS | 1 | R$ 13,62 | Nextronics Store |

**Fora do AliExpress (Brasil):**
- Bateria 18650 **com terminais soldados**: Samsung 30Q ou 35E, de loja confiável. Busca: `bateria 18650 Samsung 30Q com terminal`.

**Para que serve cada item:**
- **TP4056 → TPS63020 (3,3 V):** carga e alimentação pela bateria.
- **AO3400 + AO3401 + resistores de 10 kΩ e 100 kΩ:** chave para desligar a tela e os módulos. Só são necessários se a tela não funcionar em 3,3 V, o que é provável.
- **Adaptador, fluxo e estanho fino:** para soldar os MOSFETs SOT-23.
- **MAX97220 + jack:** som melhor e mais volume no fone.
- **MAX17048:** porcentagem de bateria na tela. Avisar o chat do firmware.
- **Módulo microSD lateral:** permite trocar o cartão sem abrir a carcaça. Medir o módulo para o CAD.

**Bateria (estimativa):** 18650 com terminal. Genérica 2600 mAh no Mercado Livre ≈ R$ 23–26; Samsung 30Q/35E original ≈ R$ 35–60 em loja especializada.

---

## Carcaça (impressão 3D) — estimativa a partir dos STL v2.2

Volume sólido de todas as peças: **≈ 59 cm³** (Tampa 27,3 · Frente 22,6 · Bandeja 6,1 · coroa, teclas e deslizantes ≈ 3,3).

| Caminho | Material | Custo estimado |
|---|---|---|
| Impressora própria | ≈ 70–90 g de PLA, com suportes e sobras | ≈ R$ 10–15 de filamento |
| Serviço de impressão FDM | mesma quantidade + mão de obra | ≈ R$ 60–150 (pedir orçamento enviando os STL) |
| Teclas e coroa em resina (opcional) | ≈ 3 cm³ | ≈ R$ 20–50 à parte |
| Acabamento (primer + tinta spray, opcional) | — | ≈ R$ 40–70 |

A carcaça só faz sentido depois de medir as peças (ver "Quando chegar"). Imprimir primeiro uma peça de teste do canto da coroa e das teclas.

---

## Histórico

| Data | O que mudou |
|------|-------------|
| 01/12/2026 | Pedido 1 reduzido para a versão de mesa. Energia, amplificador, jacks, MOSFETs, adaptador, fluxo, estanho fino, resistores, 2º DAC e módulo microSD passaram para o pedido 2 (economia ≈ R$ 320 com impostos). Protoboards e jumpers adicionados ao pedido 1. |
