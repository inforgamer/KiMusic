"""Desenho + assinatura -> contornos (mm) na tampa de tras, em coordenadas vistas de tras (u para a direita, v para cima)."""
import cv2, numpy as np, json
SRC = "/mnt/user-data/uploads/03ba6574-image.jpg"
PX_MM = 20.0
W, H = 120.0, 78.0
ASSIN = (1005, 1730, 1175, 1830)          # caixa da assinatura no arquivo original (x0, y0, x1, y1)

def k(mm):
    n = max(1, int(round(mm * PX_MM))) | 1
    return cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (n, n))

def contornos(g, mm_por_px_alvo, limiar, engrossa, vao, ponto_min):
    """g: cinza recortado; devolve (formas, largura_mm, altura_mm) com y para baixo."""
    esc = mm_por_px_alvo * PX_MM
    g = cv2.resize(g, None, fx=esc, fy=esc, interpolation=cv2.INTER_AREA if esc < 1 else cv2.INTER_CUBIC)
    g = cv2.GaussianBlur(g, (3, 3), 0)
    p = (g < limiar).astype(np.uint8) * 255
    if engrossa > 0:
        p = cv2.dilate(p, k(2 * engrossa))
    p = cv2.morphologyEx(p, cv2.MORPH_CLOSE, k(vao))
    n, lab, st, _ = cv2.connectedComponentsWithStats(p, 8)
    for i in range(1, n):
        if st[i, cv2.CC_STAT_AREA] < ponto_min * PX_MM ** 2:
            p[lab == i] = 0
    cont, hier = cv2.findContours(p, cv2.RETR_CCOMP, cv2.CHAIN_APPROX_NONE)
    pol = [cv2.approxPolyDP(c, 0.04 * PX_MM, True)[:, 0, :].astype(float) / PX_MM for c in cont]
    formas = []
    for i, c in enumerate(pol):
        if hier[0][i][3] != -1 or len(c) < 3:
            continue
        furos, j = [], hier[0][i][2]
        while j != -1:
            if len(pol[j]) >= 3:
                furos.append(pol[j])
            j = hier[0][j][0]
        formas.append((c, furos))
    return formas, p.shape[1] / PX_MM, p.shape[0] / PX_MM, p

def recorta(g):
    ys, xs = np.where(g < 200)
    return g[ys.min() - 6:ys.max() + 6, xs.min() - 6:xs.max() + 6]

g0 = cv2.imread(SRC, cv2.IMREAD_GRAYSCALE)
x0, y0, x1, y1 = ASSIN
assin = recorta(g0[y0:y1, x0:x1].copy())
desenho = g0.copy(); desenho[y0:y1, x0:x1] = 255
desenho = recorta(desenho)

ALT = 92.0   # em pe: a altura do desenho corre ao longo da largura da tampa
f1, w1, h1, p1 = contornos(desenho, ALT / desenho.shape[0], 90, 0.06, 0.25, 0.12)
LARG_ASSIN = 16.0
f2, w2, h2, p2 = contornos(assin, LARG_ASSIN / assin.shape[1], 150, 0.08, 0.2, 0.05)

def coloca(formas, w, h, u0, v0):
    """Gira 90 graus: o 'para cima' do desenho vira +u (aparelho em pe, botoes a direita vistos de frente).
    (u0, v0) = canto de baixo a esquerda do desenho visto em pe; direita do desenho = -v."""
    out = []
    for fora, furos in formas:
        tr = lambda p: [[u0 - (h - y), v0 + x] for x, y in p]   # invertido: cima = -u, direita = +v
        out.append({"fora": tr(fora), "furos": [tr(f) for f in furos]})
    return out

u_art, v_art = 100.5, H / 2 - w1 / 2         # desenho em pe (invertido): base em u 100,5, topo em u 8,5
u_sig, v_sig = 110.0, 50.0                    # assinatura em baixo a direita: u 100,7..110, v 50..66
res = {"profundidade_mm": 0.5, "formas": coloca(f1, w1, h1, u_art, v_art) + coloca(f2, w2, h2, u_sig, v_sig),
       "caixas": {"desenho": [u_art, v_art, w1, h1], "assinatura": [u_sig, v_sig, w2, h2]}}
json.dump(res, open("arte_tampa.json", "w"))
npts = sum(len(s["fora"]) + sum(len(f) for f in s["furos"]) for s in res["formas"])
print("desenho %.1f x %.1f em u %.1f v %.1f | assinatura %.1f x %.1f em u %.1f v %.1f | formas %d pontos %d" % (
    w1, h1, u_art, v_art, w2, h2, u_sig, v_sig, len(res["formas"]), npts))
# previa da tampa vista de tras
S = 10
img = np.full((int(H * S), int(W * S), 3), 200, np.uint8)
cv2.rectangle(img, (0, 0), (int(W * S) - 1, int(H * S) - 1), (120, 120, 120), 2)
for s in res["formas"]:
    pts = [np.array([[u * S, (H - v) * S] for u, v in p], np.int32) for p in [s["fora"]] + s["furos"]]
    cv2.fillPoly(img, pts, (60, 60, 60))
for (cx, cy) in [(6, 6), (114, 6), (6, 72), (114, 54)]:   # rebaixos dos parafusos (vistos de tras: u = W - x)
    cv2.circle(img, (int((W - cx) * S), int((H - cy) * S)), int(2.1 * S), (90, 90, 160), 2)
cv2.imwrite("previa_tampa.png", img)
