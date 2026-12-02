# =============================================================================
#  KiMusic - carcaca v2.3 (script da API do Fusion)
# -----------------------------------------------------------------------------
#  Cria um componente novo com 3 corpos: Frente, Tampa e Bandeja, com as cotas
#  do desenho "KiMusic, carcaca v1.1". Para mudar uma medida: edite a secao
#  PARAMETROS, salve e rode de novo (cada execucao cria um componente novo).
#
#  Coordenadas em mm, como no desenho:
#    x = largura (0 a W, da esquerda para a direita, visto de frente)
#    y = altura  (0 a H, de baixo para cima)
#    d = profundidade a partir da face da tela (0 = frente, 28 = fundo)
#  No Fusion a face da tela fica virada para +Z (vista Frontal).
# =============================================================================
import adsk.core
import adsk.fusion
import traceback
import os

# ============================== PARAMETROS (mm) ==============================
VERSAO = "v2.5"
W, H, T = 120.0, 78.0, 28.0          # corpo: largura, altura, espessura (v2.0: tela de 3,5")
BARRA_DX = (W - 114.0) / 2          # desloca a barra de controles (desenhada para 114) para o meio
R_CANTO = 6.0                        # raio dos cantos vistos de frente
ARESTA = 2.0                         # raio das arestas da frente e do fundo (0 = sem)
PAREDE, FRENTE, FUNDO = 2.0, 1.6, 2.0
DIVISAO = 17.0                       # d da divisao frente | tampa

# Tela 3,5" ST7796 480x320 (LCDwiki MSP3525 sem toque / MSP3526 com toque), deitada, conector a esquerda.
TELA_PLACA = (98.0, 55.5)               # placa do modulo (comprimento x altura)
TELA_AA = (73.44, 48.96)                # area ativa (imagem)
TELA_AA_POS = (21.5, 3.27)              # canto da area ativa medido do canto da placa (MEDIR no modulo; o x e estimado)
TELA_FOLGA = 0.3
# placa posicionada para a area ativa ficar no meio da largura (limitada pela parede esquerda);
# as colunas que caem atras da placa comecam atras da tela e se apoiam na parede
TELA_XY = (max(W / 2 - TELA_AA_POS[0] - TELA_AA[0] / 2, PAREDE + TELA_FOLGA), 4.5)
TELA_PROF = 5.0                          # espessura do modulo sem o conector de pinos (MEDIR); tire o conector e solde fios
TELA = (TELA_XY[0] - TELA_FOLGA, TELA_XY[1] - TELA_FOLGA, TELA_PLACA[0] + 2 * TELA_FOLGA, TELA_PLACA[1] + 2 * TELA_FOLGA)
JANELA = (TELA_XY[0] + TELA_AA_POS[0] - 0.5, TELA_XY[1] + TELA_AA_POS[1] - 0.5, TELA_AA[0] + 1.0, TELA_AA[1] + 1.0, 1.0)
MOLDURA = 1.0                            # parede da moldura que posiciona a tela
MOLDURA_VAO = 20.0                       # vao no lado esquerdo da moldura (cabo da tela)

COLUNAS = [(6, 6), (W - 6, 6), (6, H - 6), (W - 6, 54)]   # fechamento (M2x8); a de cima a direita fica abaixo do giratorio
COLUNA_D = 6.0
INSERTO_D, INSERTO_PROF = 3.2, 4.0                  # inserto M2x3, furo no topo da coluna
PASSANTE_D, REBAIXO_D, REBAIXO_PROF = 2.4, 4.2, 5.5  # na tampa

PLACA_COL = [(28 + BARRA_DX, H - 8.5), (88.0 + BARRA_DX, H - 9.5)]   # placa dos controles (PT 2x5); a da direita saiu de baixo da chave do Power
PLACA_COL_FIM = 8.6                          # d do topo dessas colunas (placa atras das teclas)
BANDEJA_COL = [(5, 28), (5, 50.5), (W - 5, 28), (W - 5, 50.5)]
BANDEJA_COL_FIM = 8.4
COL5_D, FURO_PT = 5.0, 1.6                   # colunas de 5 mm com furo para PT 2x5

# Barra de controles na quina (frente + borda de cima), copiando a HiBy M500 (fotos da Moonstar,
# Kajet e o render do manual): blocos colados na quina, com a face da frente rente a tela e
# saindo 1,2 mm da borda. Da coroa para a esquerda: Power (deslizante, com faixa de luz do lado
# da coroa), Anterior, Play, Proxima (botoes colados, vao de 0,4) e, separado, FN (deslizante
# com o rasgo aparecendo do lado das teclas, como na M500).
TECLAS = [(n, x + BARRA_DX) for n, x in [("Anterior", 66.5), ("Play", 54.1), ("Proxima", 41.7)]]   # x do centro
TECLA_L, TECLA_VAO = 12.0, 0.4       # passo de cada botao e vao entre eles (canal unico)
# deslizantes: nome, x do centro em repouso, comprimento, curso para -x, curso para +x
# v2.5: a Energia volta ao desenho da v2.2 (capa rasa no rebaixo, igual a FN), mas sem curso lateral:
# ela nao desliza, so e apertada (a haste desce pelo rasgo ate a chave tactil 6x6).
DESLIZANTES = [(n, x + BARRA_DX, L, a, b) for n, x, L, a, b in [("FN", 20.0, 10.0, 0.0, 2.0),
                                                                ("Energia", 81.0, 11.0, 0.0, 0.0)]]
# v2.3: a Energia e um botao de apertar (chave tactil 6x6 por baixo), separado das outras teclas, como na M500
# v2.4: para nao confundir com as teclas de musica, a Energia fica mais curta, mais afastada da Anterior,
# REBAIXADA (abaixo da borda e da frente, como o botao de ligar de notebook) e com um friso no topo.
TECLAS_SOLTAS = []                   # v2.4 tinha a Energia rebaixada aqui: [("Energia", 82.5 + BARRA_DX, 9.0)]
ENERGIA_REBAIXO = 0.8                # quanto a capa da Energia fica abaixo da borda e da frente (mm)
ENERGIA_FRISO = (1.6, 3.0, 0.45)     # friso no topo da Energia: largura (x), comprimento (d), altura; None = sem
LUZ = None                           # v2.4: sem LED (era ("Energia", 1.2): faixa de luz na ponta da Energia)
# O deslizante corre num rebaixo raso; so um rasgo estreito, sempre coberto pela capa,
# passa a haste ate a chave (SS12D00 ou parecida).
REBAIXO_TOPO, REBAIXO_FRENTE = 1.0, 0.8   # profundidade do rebaixo na borda e na frente
HASTE_L, HASTE_D0, HASTE_D1 = 2.4, 5.0, 7.4   # haste: largura (x) e faixa em d
RASGO_FOLGA = 0.2
QUINA_A, QUINA_B = 5.0, 9.0          # quanto a barra ocupa na frente (para baixo) e na borda (para tras)
RELEVO_LADO, RELEVO_FRENTE = 1.2, 0.0   # quanto as capas saem da borda e da frente (M500: rente a frente)
TECLA_FOLGA = 0.25                   # folga da capa no recorte (cada lado)
TECLA_R = 0.5                        # raio da aresta da capa

# Botao giratorio: "coroa" = como na M500 (eixo perpendicular a borda, na quina, aparece de frente
# e de lado, ponta preta) | "disco" = roda da v1.7 (eixo para a frente)
BOTAO = "coroa"
COROA_X, COROA_D, COROA_R = 99.5 + BARRA_DX, 7.0, 7.5   # x e d do eixo, raio (15 mm): a frente da coroa fica em d = -0,5
COROA_SAI, COROA_ENTRA = 1.5, 6.5    # quanto sai da borda e quanto entra no recorte da quina
EC11_CORPO, PELE = 12.0, 0.8         # corpo do EC11 (lado) e parede da frente que sobra atras dele (rebaixo interno)
COROA_FOLGA, COROA_PISO = 0.4, 1.6   # folga em volta e espessura do piso/berco onde o EC11 e preso
COROA_SERRILHA, COROA_ANEIS = 36, 1.0   # sulcos ao longo do eixo e passo dos aneis (efeito diamante)
BUCHA_FURO, BUCHA_ALT = 7.4, 5.0     # bucha M7 do EC11 e altura dela acima do corpo
PORCA_R, PORCA_ALT = 5.6, 2.0        # porca M7 (alivio dentro da coroa)
# Disco giratorio (BOTAO = "disco", EC11 com o eixo apontando para a frente)
DISCO = (W - 8.0, H - 10.5, 9.5)         # x, y do centro, raio (19 mm; passa 1,5 mm da lateral direita)
DISCO_D0, DISCO_D1 = -1.5, 5.0       # d da frente e de tras do disco (6,5 mm; sai 1,5 da face)
DISCO_FOLGA = 0.5
DISCO_SERRILHA = 30                  # numero de sulcos na borda do disco
EIXO_D, EIXO_CHATO = 6.1, 4.6        # eixo D do EC11 (6 mm com chato a 4,5)
SUPORTE = (W - 15.0, W - PAREDE + 0.05, H - 17.0, 5.5, 7.0, 7.4)  # x0, x1, y0, d0, d1, furo da bucha M7

USBC = (90.0, 22.8, 9.4, 3.6)        # x, d, largura, altura (borda de baixo)
JACK = (42.0, 22.0, 6.2)             # y, d, diametro (lateral direita)

LABIO_L, LABIO_A, LABIO_FOLGA = 1.0, 1.5, 0.2   # labio da tampa que entra na frente

BANDEJA = (2.5, 24.0, W - 5.0, 30.5, 1.5)  # x, y, largura, altura, raio
BANDEJA_D, BANDEJA_ESP = 8.4, 1.6          # 8,4: fica atras da tela de 3,5" (frente + 5 + folga)
BERCO_ESP = (15.8, 26.9, 63.2, 25.8)     # interno do berco da ESP32 (placa + 0,4; MEDIR)
BERCO_PAREDE, BERCO_ALT = 1.2, 3.0

PINOS = [(70, 33), (70, 47)]             # pinos da tampa que seguram o WROOM
PINO_D, PINO_FIM = 4.0, 16.0             # acompanha a bandeja (+1 mm)
SELAS_X = [23, 65]                       # selas da 18650
BATERIA = (13.5, 16.7, 9.4)              # y, d do centro, raio da sela
# ============================================================================

MM = 0.1   # a API do Fusion trabalha em cm
_tbm = None


def P(x, y, d):
    return adsk.core.Point3D.create(x * MM, y * MM, (T - d) * MM)


def box(x0, x1, y0, y1, d0, d1):
    c = P((x0 + x1) / 2, (y0 + y1) / 2, (d0 + d1) / 2)
    obb = adsk.core.OrientedBoundingBox3D.create(
        c, adsk.core.Vector3D.create(1, 0, 0), adsk.core.Vector3D.create(0, 1, 0),
        abs(x1 - x0) * MM, abs(y1 - y0) * MM, abs(d1 - d0) * MM)
    return _tbm.createBox(obb)


def cyl(a, b, r):
    return _tbm.createCylinderOrCone(P(*a), r * MM, P(*b), r * MM)


def union(a, b):
    if b is not None:
        _tbm.booleanOperation(a, b, adsk.fusion.BooleanTypes.UnionBooleanType)
    return a


def cut(a, b):
    _tbm.booleanOperation(a, b, adsk.fusion.BooleanTypes.DifferenceBooleanType)
    return a


def rbox(x0, x1, y0, y1, d0, d1, r, axis="d"):
    """Caixa com as arestas paralelas a 'axis' arredondadas com raio r."""
    if r <= 0.001:
        return box(x0, x1, y0, y1, d0, d1)
    e = 1e-3
    if axis == "d":
        u0, u1, v0, v1 = x0, x1, y0, y1
        mk = lambda a0, a1, b0, b1: box(a0, a1, b0, b1, d0, d1)
        mc = lambda u, v: cyl((u, v, d0), (u, v, d1), r)
    elif axis == "y":
        u0, u1, v0, v1 = x0, x1, d0, d1
        mk = lambda a0, a1, b0, b1: box(a0, a1, y0, y1, b0, b1)
        mc = lambda u, v: cyl((u, y0, v), (u, y1, v), r)
    else:  # "x"
        u0, u1, v0, v1 = y0, y1, d0, d1
        mk = lambda a0, a1, b0, b1: box(x0, x1, a0, a1, b0, b1)
        mc = lambda u, v: cyl((x0, u, v), (x1, u, v), r)
    r = min(r, (u1 - u0) / 2, (v1 - v0) / 2)
    body = None
    if (u1 - u0) - 2 * r > e:
        body = mk(u0 + r, u1 - r, v0, v1)
    if (v1 - v0) - 2 * r > e:
        b = mk(u0, u1, v0 + r, v1 - r)
        body = b if body is None else union(body, b)
    for u in (u0 + r, u1 - r):
        for v in (v0 + r, v1 - r):
            c = mc(u, v)
            body = c if body is None else union(body, c)
    return body


def ring(o0, o1, p0, p1, d0, d1, r, wall):
    """Moldura retangular: externo (o0..o1, p0..p1), parede 'wall'."""
    outer = rbox(o0, o1, p0, p1, d0, d1, r)
    inner = rbox(o0 + wall, o1 - wall, p0 + wall, p1 - wall, d0 - 0.1, d1 + 0.1, max(r - wall, 0))
    return cut(outer, inner)


# --------------------------------------------------------------------------- frente
def atras_da_tela(cx, cy, r):
    x, y, w, h = TELA
    m = MOLDURA + 0.2
    return cx + r > x - m and cx - r < x + w + m and cy + r > y - m and cy - r < y + h + m


def coluna(b, cx, cy, r, d1):
    """Coluna da frente ate d1; se cair atras da tela, comeca atras dela e ganha nervuras ate a parede."""
    if not atras_da_tela(cx, cy, r):
        union(b, cyl((cx, cy, FRENTE - 0.05), (cx, cy, d1), r))
        return
    d0 = FRENTE + TELA_PROF + 0.3
    union(b, cyl((cx, cy, d0), (cx, cy, d1), r))
    t = 1.2
    d1 = min(d1, DIVISAO - LABIO_A - 0.2)     # nervuras param antes do labio da tampa
    if cx < W / 2:
        union(b, box(PAREDE - 0.05, cx, cy - t, cy + t, d0, d1))
    else:
        union(b, box(cx, W - PAREDE + 0.05, cy - t, cy + t, d0, d1))
    if cy < 12:
        union(b, box(cx - t, cx + t, PAREDE - 0.05, cy, d0, d1))
    elif cy > H - 12:
        union(b, box(cx - t, cx + t, cy, H - PAREDE + 0.05, d0, d1))


def make_front():
    b = rbox(0, W, 0, H, 0, DIVISAO, R_CANTO)
    cut(b, rbox(PAREDE, W - PAREDE, PAREDE, H - PAREDE, FRENTE, DIVISAO + 1, R_CANTO - PAREDE))
    x, y, w, h, r = JANELA
    cut(b, rbox(x, x + w, y, y + h, -1, FRENTE + 0.5, r))

    # moldura da tela, com vao para o cabo do lado esquerdo
    x, y, w, h = TELA
    m = ring(x - MOLDURA, x + w + MOLDURA, y - MOLDURA, y + h + MOLDURA,
             FRENTE - 0.05, FRENTE + TELA_PROF, 0.5, MOLDURA)
    cut(m, box(x - MOLDURA - 0.1, x + 0.1, y + h / 2 - MOLDURA_VAO / 2, y + h / 2 + MOLDURA_VAO / 2,
               FRENTE - 0.2, FRENTE + TELA_PROF + 0.2))
    union(b, m)

    for (cx, cy) in COLUNAS:
        coluna(b, cx, cy, COLUNA_D / 2, DIVISAO)
    for (cx, cy) in PLACA_COL:
        coluna(b, cx, cy, COL5_D / 2, PLACA_COL_FIM)
    for (cx, cy) in BANDEJA_COL:
        coluna(b, cx, cy, COL5_D / 2, BANDEJA_COL_FIM)

    # bolsao da tela livre (no canto de baixo a esquerda a placa entra um pouco no arredondado da parede)
    x, y, w, h = TELA
    cut(b, box(x, x + w, y, y + h, FRENTE - 0.01, FRENTE + TELA_PROF))
    for (cx, cy) in COLUNAS:
        cut(b, cyl((cx, cy, DIVISAO - INSERTO_PROF), (cx, cy, DIVISAO + 0.5), INSERTO_D / 2))
    for (cx, cy) in PLACA_COL:
        cut(b, cyl((cx, cy, PLACA_COL_FIM - 5), (cx, cy, PLACA_COL_FIM + 0.5), FURO_PT / 2))
    for (cx, cy) in BANDEJA_COL:
        if not atras_da_tela(cx, cy, COL5_D / 2):     # as de tras da tela sao so apoio (curtas demais para parafuso)
            cut(b, cyl((cx, cy, BANDEJA_COL_FIM - 5), (cx, cy, BANDEJA_COL_FIM + 0.5), FURO_PT / 2))

    # recortes da borda de cima: canal unico das teclas e rebaixos dos deslizantes
    xa, xb = canal_teclas()
    cut(b, box(xa, xb, H - QUINA_A, H + 1, -1, QUINA_B))
    for (_, cx, L) in TECLAS_SOLTAS:
        cut(b, box(cx - L / 2, cx + L / 2, H - QUINA_A, H + 1, -1, QUINA_B))
    for (_, cx, L, lo, hi) in DESLIZANTES:
        x0, x1 = cx - L / 2 - lo, cx + L / 2 + hi
        cut(b, box(x0, x1, H - REBAIXO_TOPO, H + 1, -1, QUINA_B))          # rebaixo na borda
        cut(b, box(x0, x1, H - QUINA_A, H + 1, -1, REBAIXO_FRENTE))         # rebaixo na frente
        cut(b, box(cx - HASTE_L / 2 - lo - RASGO_FOLGA, cx + HASTE_L / 2 + hi + RASGO_FOLGA,
                   H - PAREDE - 0.5, H, HASTE_D0 - RASGO_FOLGA, HASTE_D1 + RASGO_FOLGA))

    if BOTAO == "coroa":
        # recorte na quina (aberto para a frente e para a borda) + berco com piso para o EC11
        nx0, nx1, ny0, nd1 = coroa_recorte()
        t = COROA_PISO
        fundo = min(nd1 + t, DIVISAO - 0.3)          # o labio da tampa tem um vao nesse trecho
        union(b, box(nx0 - t, nx1 + t, ny0 - t, H, FRENTE - 0.05, fundo))
        cut(b, box(nx0, nx1, ny0, H + 1, -1, nd1))
        cut(b, cyl((COROA_X, ny0 - t - 0.5, COROA_D), (COROA_X, ny0 + 0.5, COROA_D), BUCHA_FURO / 2))
        # rebaixo por dentro da parede da frente para o corpo do EC11 (deixa a coroa ir para frente)
        e = EC11_CORPO / 2 + 0.2
        cut(b, box(COROA_X - e, COROA_X + e, ny0 - t - 7.0, ny0 - t + 0.01, PELE, FRENTE + 0.1))
    else:
        # disco: furo na frente e suporte da bucha do EC11 logo atras
        kx, ky, kr = DISCO
        cut(b, cyl((kx, ky, -1), (kx, ky, DISCO_D1 + 0.5), kr + DISCO_FOLGA))
        sx0, sx1, sy0, sd0, sd1, sfuro = SUPORTE
        sup = box(sx0, sx1, sy0, H - PAREDE + 0.05, sd0, sd1)
        cut(sup, cyl((kx, ky, sd0 - 0.5), (kx, ky, sd1 + 0.5), sfuro / 2))
        union(b, sup)
    return b


# --------------------------------------------------------------------------- tampa
def make_back():
    b = rbox(0, W, 0, H, DIVISAO, T, R_CANTO)
    cut(b, rbox(PAREDE, W - PAREDE, PAREDE, H - PAREDE, DIVISAO - 1, T - FUNDO, R_CANTO - PAREDE))

    # labio: encostado na parede dentro da tampa, recuado da folga onde entra na frente
    rin = R_CANTO - PAREDE - LABIO_FOLGA - LABIO_L
    o = PAREDE + LABIO_FOLGA
    lab_in = ring(PAREDE - 0.05, W - PAREDE + 0.05, PAREDE - 0.05, H - PAREDE + 0.05,
                  DIVISAO, DIVISAO + LABIO_A, R_CANTO - PAREDE, LABIO_FOLGA + LABIO_L + 0.05)
    lab_out = ring(o, W - o, o, H - o, DIVISAO - LABIO_A, DIVISAO + 0.05, max(rin + LABIO_L, 0.5), LABIO_L)
    union(lab_out, lab_in)
    for (cx, cy) in COLUNAS:
        cut(lab_out, cyl((cx, cy, DIVISAO - LABIO_A - 1), (cx, cy, DIVISAO + LABIO_A + 1), COLUNA_D / 2 + 0.3))
    if BOTAO == "coroa":   # vao no labio atras do berco da coroa
        nx0, nx1, ny0, _ = coroa_recorte()
        t = COROA_PISO + 0.3
        cut(lab_out, box(nx0 - t, nx1 + t, ny0 - t, H + 1, DIVISAO - LABIO_A - 1, DIVISAO + LABIO_A + 1))
    union(b, lab_out)

    for (cx, cy) in COLUNAS:
        union(b, cyl((cx, cy, DIVISAO), (cx, cy, T - FUNDO + 0.05), COLUNA_D / 2))
    for (cx, cy) in PINOS:
        union(b, cyl((cx, cy, PINO_FIM), (cx, cy, T - FUNDO + 0.05), PINO_D / 2))

    # selas da 18650 e parede da ponta esquerda
    by, bd, br = BATERIA
    for sx in SELAS_X:
        s = box(sx, sx + 2, 4, 23, bd, T - FUNDO + 0.05)
        cut(s, cyl((sx - 1, by, bd), (sx + 3, by, bd), br))
        union(b, s)
    union(b, box(8, 9.5, 9.5, 17.5, DIVISAO, T - FUNDO + 0.05))

    # bolsao do TP4056 (parede direita encurtada por causa da coluna)
    dz = T - FUNDO
    union(b, box(80.1, 81.3, PAREDE - 0.05, 31.6, dz - 3, dz + 0.05))
    union(b, box(80.1, 99.9, 30.4, 31.6, dz - 3, dz + 0.05))
    union(b, box(98.7, 99.9, 12, 30.4, dz - 3, dz + 0.05))

    # berco do jack
    union(b, box(90, W - PAREDE + 0.05, 37.6, 38.8, 19, dz + 0.05))
    union(b, box(90, W - PAREDE + 0.05, 45.2, 46.4, 19, dz + 0.05))
    union(b, box(90, 91.2, 38.8, 45.2, 19, dz + 0.05))

    # furos: parafusos, USB-C e fone
    for (cx, cy) in COLUNAS:
        cut(b, cyl((cx, cy, DIVISAO - 1), (cx, cy, T + 1), PASSANTE_D / 2))
        cut(b, cyl((cx, cy, T - REBAIXO_PROF), (cx, cy, T + 1), REBAIXO_D / 2))
    ux, ud, uw, uh = USBC
    cut(b, rbox(ux - uw / 2, ux + uw / 2, -0.5, PAREDE + 0.5, ud - uh / 2, ud + uh / 2, uh / 2, "y"))
    jy, jd, jdia = JACK
    cut(b, cyl((W - PAREDE - 0.5, jy, jd), (W + 0.5, jy, jd), jdia / 2))
    return b


# --------------------------------------------------------------------------- bandeja
def make_tray():
    x, y, w, h, r = BANDEJA
    d0, d1 = BANDEJA_D, BANDEJA_D + BANDEJA_ESP
    b = rbox(x, x + w, y, y + h, d0, d1, r)
    for (cx, cy) in BANDEJA_COL:
        cut(b, cyl((cx, cy, d0 - 0.5), (cx, cy, d1 + 0.5), 1.1))
    for (cx, cy) in COLUNAS:      # folga em volta das colunas dos parafusos (a de cima a direita cruzava a bandeja)
        cut(b, cyl((cx, cy, d0 - 0.5), (cx, cy, d1 + 0.5), COLUNA_D / 2 + 0.3))
    cut(b, rbox(8, 12, 33, 45, d0 - 0.5, d1 + 0.5, 1.0))          # fios da tela
    cut(b, box(42, 58, y + h - 2.5, y + h + 0.5, d0 - 0.5, d1 + 0.5))  # fios dos botoes
    ex, ey, ew, eh = BERCO_ESP
    t = BERCO_PAREDE
    union(b, ring(ex - t, ex + ew + t, ey - t, ey + eh + t, d1 - 0.05, d1 + BERCO_ALT, 1.0, t))
    return b


# --------------------------------------------------------------------------- barra da quina
def canal_teclas():
    xs = [cx for (_, cx) in TECLAS]
    return min(xs) - TECLA_L / 2, max(xs) + TECLA_L / 2


def coroa_recorte():
    """x0, x1, y0 e d1 do recorte da coroa na quina."""
    r = COROA_R + COROA_FOLGA
    return COROA_X - r, COROA_X + r, H - COROA_ENTRA - COROA_FOLGA, COROA_D + r


def recortes_quina():
    r = [canal_teclas()]
    r += [(cx - L / 2 - lo, cx + L / 2 + hi) for (_, cx, L, lo, hi) in DESLIZANTES]
    r += [(cx - L / 2, cx + L / 2) for (_, cx, L) in TECLAS_SOLTAS]
    if BOTAO == "coroa":
        nx0, nx1, _, _ = coroa_recorte()
        r.append((nx0 - COROA_PISO, nx1 + COROA_PISO))
    return r


def make_cap(x0, x1, slider, cx=None, rebaixo=0.0):
    """Capa em bloco na quina: face da frente (nome) e face da borda (icone).
    rebaixo > 0: a capa fica abaixo da borda e da frente (botao de ligar, dificil de apertar sem querer)."""
    f = TECLA_FOLGA
    x0, x1 = x0 + f, x1 - f
    d0 = rebaixo if rebaixo > 0 else -RELEVO_FRENTE
    topo = H - rebaixo if rebaixo > 0 else H + RELEVO_LADO
    if slider:
        # capa rasa no rebaixo; a haste desce pelo rasgo ate a alavanca da chave
        y0 = H - REBAIXO_TOPO + f
        cap = rbox(x0, x1, y0, H + RELEVO_LADO, d0, QUINA_B - f, TECLA_R, "x")
        union(cap, box(x0, x1, H - QUINA_A + f, y0 + 0.01, d0, REBAIXO_FRENTE - f))
        union(cap, box(cx - HASTE_L / 2, cx + HASTE_L / 2, H - PAREDE - 0.5, y0 + 0.01, HASTE_D0, HASTE_D1))
        cut(cap, box(cx - 0.6, cx + 0.6, H - PAREDE - 0.6, H - PAREDE + 0.6, HASTE_D0 + 0.5, HASTE_D1 - 0.5))
        return cap
    y0 = H - QUINA_A + f
    cap = rbox(x0, x1, y0, topo, d0, QUINA_B - f, TECLA_R, "x")
    # aba de tras: corre por baixo da parede de cima (nao deixa sair pela borda)
    union(cap, box(x0, x1, H - PAREDE - 1.1, H - PAREDE - 0.1, QUINA_B - 1.0, QUINA_B + 1.2))
    # aba da frente: por tras da parede da frente (nao deixa sair pela frente)
    union(cap, box(x0, x1, H - QUINA_A - 1.2, y0 + 0.01, FRENTE + 0.15, FRENTE + 1.3))
    return cap


def make_caps():
    out = []
    g = TECLA_VAO / 2 - TECLA_FOLGA          # a folga do vao ja vem do proprio vao
    for (n, cx) in TECLAS:
        out.append(("Tecla " + n, make_cap(cx - TECLA_L / 2 + g, cx + TECLA_L / 2 - g, False)))
    for (n, cx, L) in TECLAS_SOLTAS:
        cap = make_cap(cx - L / 2, cx + L / 2, False, rebaixo=ENERGIA_REBAIXO)
        if ENERGIA_FRISO:
            fl, fc, fa = ENERGIA_FRISO
            dm = (ENERGIA_REBAIXO + QUINA_B) / 2
            union(cap, box(cx - fl / 2, cx + fl / 2, H - ENERGIA_REBAIXO - 0.01, H - ENERGIA_REBAIXO + fa,
                           dm - fc / 2, dm + fc / 2))
        if LUZ and LUZ[0] == n:
            # faixa de luz: o fim da capa (lado da coroa) vira uma peca a parte, colada na capa
            xl1 = cx + L / 2 - TECLA_FOLGA
            xl0 = xl1 - LUZ[1]
            cut(cap, box(xl0, xl1 + 0.1, H - QUINA_A, H + RELEVO_LADO + 1, -RELEVO_FRENTE - 1, QUINA_B + 1))
            luz = rbox(xl0, xl1, H - QUINA_A + TECLA_FOLGA, H + RELEVO_LADO - 0.2,
                       -RELEVO_FRENTE + 0.2, QUINA_B - TECLA_FOLGA - 0.2, 0.3, "x")
            out.append(("Tecla " + n, cap))
            out.append(("Luz " + n, luz))
        else:
            out.append(("Tecla " + n, cap))
    for (n, cx, L, lo, hi) in DESLIZANTES:
        out.append(("Deslizante " + n, make_cap(cx - L / 2, cx + L / 2, True, cx)))
    return out


def make_crown():
    """Coroa serrilhada com eixo perpendicular a borda; tampa preta separada na ponta."""
    import math
    xk, dk, rk = COROA_X, COROA_D, COROA_R
    _, _, ny0, _ = coroa_recorte()
    y0, top = ny0 + 0.3, H + COROA_SAI
    c = cyl((xk, y0, dk), (xk, top, dk), rk)
    for i in range(COROA_SERRILHA):
        a = 2 * math.pi * i / COROA_SERRILHA
        cut(c, cyl((xk + rk * math.cos(a), y0 - 0.1, dk + rk * math.sin(a)),
                   (xk + rk * math.cos(a), top - 0.6, dk + rk * math.sin(a)), 0.35))
    yk = y0 + 0.6
    while yk + 0.4 < top - 0.8:
        cut(c, cut(cyl((xk, yk, dk), (xk, yk + 0.4, dk), rk + 0.1),
                   cyl((xk, yk - 0.1, dk), (xk, yk + 0.5, dk), rk - 0.3)))
        yk += COROA_ANEIS
    cut(c, cyl((xk, top - 0.5, dk), (xk, top + 1, dk), rk - 0.6))          # assento da tampa preta
    # por dentro: alivio da porca, da bucha e furo em D do eixo (cego)
    piso = ny0
    ybucha = piso + BUCHA_ALT - COROA_PISO
    cut(c, cyl((xk, y0 - 0.1, dk), (xk, piso + PORCA_ALT + 0.4, dk), PORCA_R))
    cut(c, cyl((xk, y0 - 0.1, dk), (xk, ybucha + 0.3, dk), BUCHA_FURO / 2 + 0.1))
    hole = cyl((xk, ybucha, dk), (xk, top - 1.1, dk), EIXO_D / 2)
    cut(hole, box(xk - EIXO_D / 2 - 0.1, xk + EIXO_D / 2 + 0.1, ybucha - 0.1, top - 1.0,
                  dk - EIXO_D / 2 - 0.1, dk - EIXO_D / 2 + (EIXO_D - EIXO_CHATO)))
    cut(c, hole)
    tampa = cyl((xk, top - 0.5, dk), (xk, top - 0.02, dk), rk - 0.65)
    return [("Coroa", c), ("Coroa tampa", tampa)]


def make_knob():
    kx, ky, kr = DISCO
    d = cyl((kx, ky, DISCO_D0), (kx, ky, DISCO_D1), kr)
    import math
    for i in range(DISCO_SERRILHA):
        a = 2 * math.pi * i / DISCO_SERRILHA
        px, py = kx + kr * math.cos(a), ky + kr * math.sin(a)
        cut(d, cyl((px, py, DISCO_D0 - 0.1), (px, py, DISCO_D1 + 0.1), 0.4))
    # furo do eixo em D, cego pela parte de tras
    hole = cyl((kx, ky, DISCO_D0 + 1.0), (kx, ky, DISCO_D1 + 0.1), EIXO_D / 2)
    flat = box(kx - EIXO_D / 2 - 0.1, kx + EIXO_D / 2 + 0.1, ky - EIXO_D / 2 - 0.1,
               ky - EIXO_D / 2 + (EIXO_D - EIXO_CHATO), DISCO_D0 + 0.9, DISCO_D1 + 0.2)
    cut(hole, flat)
    cut(d, hole)
    return d


# --------------------------------------------------------------------------- arte da tampa
ARTE_ARQ = "arte_tampa.json"   # contornos do desenho + assinatura (gerado pelo arte.py), ao lado deste script


def gravar_arte(comp, tampa):
    """Grava o desenho em baixo-relevo na face de tras da tampa. Devolve (gravadas, falhas) ou None."""
    import json
    caminho = os.path.join(os.path.dirname(os.path.realpath(__file__)), ARTE_ARQ)
    if not os.path.exists(caminho):
        return None
    with open(caminho, encoding="utf-8") as f:
        arte = json.load(f)
    sk = comp.sketches.add(comp.xYConstructionPlane)   # z = 0 = face de tras da tampa
    sk.name = "Arte da tampa"
    sk.isComputeDeferred = True
    linhas = sk.sketchCurves.sketchLines
    caixas = []
    for forma in arte["formas"]:
        for k, poli in enumerate([forma["fora"]] + forma["furos"]):
            # vista de tras: u para a direita de quem olha = -x do modelo
            pts = [adsk.core.Point3D.create((W - u) * MM, v * MM, 0) for u, v in poli]
            primeira = linhas.addByTwoPoints(pts[0], pts[1])
            ultima = primeira
            for p in pts[2:]:
                ultima = linhas.addByTwoPoints(ultima.endSketchPoint, p)
            linhas.addByTwoPoints(ultima.endSketchPoint, primeira.startSketchPoint)
            if k == 0:
                xs = [(W - u) * MM for u, _ in poli]
                ys = [v * MM for _, v in poli]
                caixas.append((min(xs), max(xs), min(ys), max(ys)))
    sk.isComputeDeferred = False
    tol = 0.003
    pretos = []
    for prof in sk.profiles:
        bb = prof.boundingBox
        c = (bb.minPoint.x, bb.maxPoint.x, bb.minPoint.y, bb.maxPoint.y)
        if any(all(abs(a - b) < tol for a, b in zip(c, cx)) for cx in caixas):
            pretos.append(prof)
    ext = comp.features.extrudeFeatures
    prof_mm = arte.get("profundidade_mm", 0.5)
    def cortar(grupo):
        col = adsk.core.ObjectCollection.create()
        for p in grupo:
            col.add(p)
        try:
            inp = ext.createInput(col, adsk.fusion.FeatureOperations.CutFeatureOperation)
            inp.setDistanceExtent(False, adsk.core.ValueInput.createByReal(prof_mm * MM))
            inp.participantBodies = [tampa]
            ext.add(inp)
            return True
        except Exception:
            return False

    feitas, falhas = 0, 0
    for i in range(0, len(pretos), 25):          # em blocos: um contorno ruim nao derruba o resto
        grupo = pretos[i:i + 25]
        if cortar(grupo):
            feitas += len(grupo)
            continue
        for p in grupo:                          # bloco falhou: tenta um contorno por vez
            if cortar([p]):
                feitas += 1
            else:
                falhas += 1
    sk.isVisible = False
    return feitas, falhas, len(caixas)


# --------------------------------------------------------------------------- checagem
def checar_folgas(parts):
    """Volume de intersecao entre as pecas (copias temporarias). Devolve a lista de conflitos."""
    out = []
    nomes = [n for n, _ in parts]
    for i in range(len(parts)):
        for j in range(i + 1, len(parts)):
            a, b = parts[i][1], parts[j][1]
            ba, bb = a.boundingBox, b.boundingBox
            if (ba.maxPoint.x < bb.minPoint.x or bb.maxPoint.x < ba.minPoint.x or
                    ba.maxPoint.y < bb.minPoint.y or bb.maxPoint.y < ba.minPoint.y or
                    ba.maxPoint.z < bb.minPoint.z or bb.maxPoint.z < ba.minPoint.z):
                continue
            c = _tbm.copy(a)
            try:
                _tbm.booleanOperation(c, _tbm.copy(b), adsk.fusion.BooleanTypes.IntersectionBooleanType)
                v = c.volume * 1000.0   # cm3 -> mm3
            except Exception:
                v = 0.0
            if v > 0.01:
                out.append("%s x %s: %.2f mm3" % (nomes[i], nomes[j], v))
    return out


# --------------------------------------------------------------------------- Fusion
def outer_edges_at(body, zcm, skip=None):
    """Arestas do contorno externo da face plana em z = zcm. skip(bb) -> True descarta a aresta."""
    best, area = None, 0
    for f in body.faces:
        bb = f.boundingBox
        if abs(bb.minPoint.z - zcm) < 1e-4 and abs(bb.maxPoint.z - zcm) < 1e-4 and f.area > area:
            best, area = f, f.area
    coll = adsk.core.ObjectCollection.create()
    if best:
        for lp in best.loops:
            if lp.isOuter:
                for e in lp.edges:
                    if skip is None or not skip(e.boundingBox):
                        coll.add(e)
    return coll


def skip_quina(bb):
    """Arestas da barra da quina (recortes e o trecho da borda entre eles) ficam sem arredondar."""
    r = recortes_quina()
    xa, xb = min(a for a, _ in r) * MM, max(b for _, b in r) * MM
    e = 1e-3
    ya = H - max(QUINA_A, COROA_ENTRA + COROA_FOLGA + COROA_PISO if BOTAO == "coroa" else 0)
    if bb.minPoint.y >= ya * MM - e and bb.minPoint.x >= xa - e and bb.maxPoint.x <= xb + e:
        return True
    if BOTAO != "disco":
        return False
    kx, ky, kr = DISCO
    r = kr + DISCO_FOLGA
    return (bb.minPoint.x >= (kx - r) * MM - e and bb.maxPoint.x <= (kx + r) * MM + e
            and bb.minPoint.y >= (ky - r) * MM - e)


def skip_topo(bb):
    """Plano B: arredonda so as arestas longe da borda de cima."""
    return bb.maxPoint.y > (H - 10) * MM


def fillet(comp, edges, r):
    if edges.count == 0:
        return False
    fi = comp.features.filletFeatures.createInput()
    val = adsk.core.ValueInput.createByReal(r * MM)
    try:
        fi.edgeSetInputs.addConstantRadiusEdgeSet(edges, val, True)
    except AttributeError:
        fi.addConstantRadiusEdgeSet(edges, val, True)
    comp.features.filletFeatures.add(fi)
    return True


def run(context):
    global _tbm
    app = adsk.core.Application.get()
    ui = app.userInterface
    try:
        design = adsk.fusion.Design.cast(app.activeProduct)
        if not design:
            app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
            design = adsk.fusion.Design.cast(app.activeProduct)
        _tbm = adsk.fusion.TemporaryBRepManager.get()

        parts = [("Frente", make_front()), ("Tampa", make_back()), ("Bandeja", make_tray())]
        parts += make_caps()
        parts += make_crown() if BOTAO == "coroa" else [("Disco", make_knob())]
        folgas = checar_folgas(parts)

        root = design.rootComponent
        occ = root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
        comp = occ.component
        comp.name = "KiMusic carcaca " + VERSAO

        if design.designType == adsk.fusion.DesignTypes.ParametricDesignType:
            base = comp.features.baseFeatures.add()
            base.startEdit()
            for _, body in parts:
                comp.bRepBodies.add(body, base)
            base.finishEdit()
        else:
            for _, body in parts:
                comp.bRepBodies.add(body)

        bodies = {}
        for i, (name, _) in enumerate(parts):
            bd = comp.bRepBodies.item(i)
            bd.name = name
            bodies[name] = bd

        notes = []
        if ARESTA > 0:
            for name, z, sks in (("Frente", T * MM, (skip_quina, skip_topo)), ("Tampa", 0.0, (None,))):
                done = False
                for sk in sks:
                    try:
                        fillet(comp, outer_edges_at(bodies[name], z, sk), ARESTA)
                        done = True
                        break
                    except Exception:
                        pass
                if not done:
                    notes.append("arredondamento de %.1f mm na %s falhou (faca a mao)" % (ARESTA, name))
                elif sk is skip_topo:
                    notes.append("na Frente, a aresta perto da borda de cima ficou sem arredondar")

        try:
            r = gravar_arte(comp, bodies["Tampa"])
            if r:
                notes.append("arte gravada na tampa: %d de %d formas%s" % (r[0], r[2], (", %d falharam" % r[1]) if r[1] else ""))
        except Exception:
            notes.append("nao consegui gravar a arte na tampa:\n" + traceback.format_exc().splitlines()[-1])

        try:
            pasta = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(__file__))), "stl_" + VERSAO)
            os.makedirs(pasta, exist_ok=True)
            em = design.exportManager
            for name, bd in bodies.items():
                opt = em.createSTLExportOptions(bd, os.path.join(pasta, name.replace(" ", "_") + ".stl"))
                opt.meshRefinement = adsk.fusion.MeshRefinementSettings.MeshRefinementHigh
                em.execute(opt)
            notes.append("STL de cada peca em " + pasta)
        except Exception:
            notes.append("nao consegui exportar os STL (exporte a mao)")

        app.activeViewport.fit()
        msg = "Carcaca " + VERSAO + " criada: Frente, Tampa, Bandeja, %d botoes, %d deslizantes e %s (%gx%gx%g mm)." % (
            len(TECLAS) + len(TECLAS_SOLTAS), len(DESLIZANTES), "a coroa" if BOTAO == "coroa" else "o disco", W, H, T)
        msg += "\n\nChecagem de folgas: " + ("nenhuma peca encostando." if not folgas else "; ".join(folgas))
        if notes:
            msg += "\n\nAvisos:\n- " + "\n- ".join(notes)
        ui.messageBox(msg, "KiMusic")
    except Exception:
        ui.messageBox("Erro ao criar a carcaca:\n{}".format(traceback.format_exc()), "KiMusic")
