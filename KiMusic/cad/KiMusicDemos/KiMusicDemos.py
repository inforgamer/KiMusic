# =============================================================================
#  KiMusic - demos da barra de controles (estilo HiBy M500)
#  Cria, ao lado da carcaca, um trecho de cima da Frente para cada variante,
#  com as capas, a coroa/disco e a tela, pinta e salva imagens em cad/demos.
#  Coordenadas em mm: x ao longo da borda, y para cima, d = profundidade a partir da tela.
# =============================================================================
import adsk.core
import adsk.fusion
import traceback
import math
import os

W, H, T = 114.0, 74.0, 28.0
R_CANTO = 6.0
PAREDE, FRENTE = 2.0, 1.6
JANELA = (33.1, 8.9, 58.6, 44.2)
TELA = (10.7, 5.7, 86.6, 50.6)
TRECHO = 30.0                      # altura do trecho mostrado (de cima para baixo)
ESPACO = 40.0                      # distancia entre demos
X0 = 160.0                         # primeiro demo, a direita da carcaca
OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(__file__))), "demos")

MM = 0.1
_tbm = None
_dx = 0.0


def P(x, y, d):
    return adsk.core.Point3D.create((x + _dx) * MM, y * MM, (T - d) * MM)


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


def inter(a, b):
    _tbm.booleanOperation(a, b, adsk.fusion.BooleanTypes.IntersectionBooleanType)
    return a


def rbox(x0, x1, y0, y1, d0, d1, r, axis="d"):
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
    else:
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


def chamfer_cut(x0, x1, yc, dc, c):
    """Prisma de 45 graus que tira a aresta externa (y = yc, d = dc) com chanfro c."""
    s = c * math.sqrt(2)
    ctr = P((x0 + x1) / 2, yc, dc)
    obb = adsk.core.OrientedBoundingBox3D.create(
        ctr, adsk.core.Vector3D.create(1, 0, 0), adsk.core.Vector3D.create(0, 0.70710678, 0.70710678),
        abs(x1 - x0) * MM, s * MM, s * MM)
    return _tbm.createBox(obb)


# ------------------------------------------------------------------ variantes
# layout "m500": coroa no canto, power com faixa de luz, prev/play/next colados, fn com rasgo visivel
# layout "atual": posicoes da v1.7 (disco na frente)
LAYOUTS = {
    "m500": dict(
        teclas=[("prev", 66.5), ("play", 54.1), ("next", 41.7)], tecla_l=12.0, vao=0.4,
        desl=[("power", 81.0, 11.0, 1.5, 0.0), ("fn", 27.0, 10.0, 0.0, 2.0)],   # centro, comprimento, curso p/ - e p/ +
        led="power"),
    "atual": dict(
        teclas=[("prev", 61.3), ("play", 50.1), ("next", 38.9)], tecla_l=10.0, vao=0.0,
        desl=[("power", 75.0, 10.0, 2.5, 2.5), ("fn", 16.5, 10.0, 2.5, 2.5)],
        led=None),
}
# coroa: eixo perpendicular a borda de cima, serrilha em diamante, tampa preta na ponta
COROA_X, COROA_R, COROA_SAI = 99.5, 5.5, 1.5    # x do eixo, raio (11 mm), quanto sai da borda
COROA_QUINA = (5.7, 4.5)    # na quina (aberta para a frente, como na M500): d do eixo, quanto entra na borda
COROA_LADO = (7.5, 0.4)     # so na lateral (rebaixo redondo raso): d do eixo, profundidade do rebaixo
DISCO = (W - 8.0, 63.5, 9.5)           # disco da v1.7 (eixo de frente para tras)
LED_L = 1.2

VARIANTES = [
    dict(nome="D1 M500 fiel", layout="m500", A=5.0, B=9.0, lado=1.2, frente=0.0, r=0.5, chanfro=0.0, botao="coroa_quina"),
    dict(nome="D2 v1.7 atual", layout="atual", A=6.0, B=8.0, lado=0.8, frente=0.8, r=1.0, chanfro=0.0, botao="disco"),
    dict(nome="D3 blocos e disco", layout="atual", A=5.0, B=9.0, lado=1.2, frente=0.0, r=0.5, chanfro=0.0, botao="disco"),
    dict(nome="D4 coroa so na lateral", layout="m500", A=5.0, B=9.0, lado=1.2, frente=0.0, r=0.5, chanfro=0.0, botao="coroa_lado"),
]

F = 0.25            # folga das capas
REB_TOPO, REB_FRENTE = 1.0, 0.8


def canal(c, L, lo, hi):
    return c - L / 2 - lo, c + L / 2 + hi


def segmento(v):
    """Trecho de cima da Frente (y >= H - TRECHO) com os recortes da variante."""
    lay = LAYOUTS[v["layout"]]
    b = rbox(0, W, H - TRECHO - 10, H, 0, T * 0.6, R_CANTO)
    cut(b, rbox(PAREDE, W - PAREDE, PAREDE, H - PAREDE, FRENTE, T, R_CANTO - PAREDE))
    x, y, w, h = JANELA
    cut(b, rbox(x, x + w, y, y + h, -1, FRENTE + 0.5, 1.0))
    A, B, L = v["A"], v["B"], lay["tecla_l"]
    xs = [c for _, c in lay["teclas"]]
    if lay["vao"] > 0:     # canal continuo para as teclas coladas
        cut(b, box(min(xs) - L / 2, max(xs) + L / 2, H - A, H + 1, -1, B))
    else:
        for c in xs:
            cut(b, box(c - L / 2, c + L / 2, H - A, H + 1, -1, B))
    for (_, c, Ld, lo, hi) in lay["desl"]:
        x0, x1 = canal(c, Ld, lo, hi)
        cut(b, box(x0, x1, H - REB_TOPO, H + 1, -1, B))
        cut(b, box(x0, x1, H - A, H + 1, -1, REB_FRENTE))
    if v["botao"] == "coroa_quina":
        dk, ak = COROA_QUINA
        rk = COROA_R
        cut(b, box(COROA_X - rk - 0.4, COROA_X + rk + 0.4, H - ak, H + 1, -1, dk + rk + 0.4))
    elif v["botao"] == "coroa_lado":
        dk, prof = COROA_LADO
        cut(b, cyl((COROA_X, H - PAREDE - 1, dk), (COROA_X, H + 1, dk), 3.6))     # passagem da bucha do EC11
        cut(b, cyl((COROA_X, H - prof, dk), (COROA_X, H + 1, dk), COROA_R + 0.5))
    else:
        kx, ky, kr = DISCO
        cut(b, cyl((kx, ky, -1), (kx, ky, 5.5), kr + 0.5))
    inter(b, box(-1, W + 1, H - TRECHO, H + 10, -5, T + 1))
    return b


def capa(x0, x1, v, slider):
    A, B = v["A"], v["B"]
    y_base = (H - REB_TOPO + F) if slider else (H - A + F)
    d0 = -v["frente"]
    cap = rbox(x0 + F, x1 - F, y_base, H + v["lado"], d0, B - F, v["r"], "x")
    if slider:
        union(cap, box(x0 + F, x1 - F, H - A + F, y_base + 0.01, d0, REB_FRENTE - F))
    if v["chanfro"] > 0:
        cut(cap, chamfer_cut(x0 - 1, x1 + 1, H + v["lado"], d0, v["chanfro"]))
    return cap


def pecas(v):
    """Capas e botao giratorio: lista de (nome, corpo, cor)."""
    lay = LAYOUTS[v["layout"]]
    L, g = lay["tecla_l"], lay["vao"] / 2
    out = []
    for (n, c) in lay["teclas"]:
        out.append(("Tecla " + n, capa(c - L / 2 + g - (F if g else 0), c + L / 2 - g + (F if g else 0), v, False), "branco"))
    for (n, c, Ld, lo, hi) in lay["desl"]:
        cap = capa(c - Ld / 2, c + Ld / 2, v, True)
        out.append(("Deslizante " + n, cap, "rosa"))
        if lay["led"] == n:     # faixa de luz na ponta da power, do lado da coroa
            x1 = c + Ld / 2 - F
            cut(cap, box(x1 - LED_L, x1 + 0.1, H - 5, H + 5, -5, 20))
            out.append(("Luz " + n, box(x1 - LED_L, x1, H - REB_TOPO + F + 0.2, H + v["lado"] - 0.2,
                                        -v["frente"] + 0.2, v["B"] - F - 0.2), "luz"))
    if v["botao"].startswith("coroa"):
        xk, rk, top = COROA_X, COROA_R, H + COROA_SAI
        if v["botao"] == "coroa_quina":
            dk, ak = COROA_QUINA
            y0 = H - ak + 0.3
        else:
            dk, prof = COROA_LADO
            y0 = H - prof + 0.2
        ring = cyl((xk, y0, dk), (xk, top, dk), rk)
        n = 36
        for i in range(n):          # serrilha (sulcos ao longo do eixo)
            a = 2 * math.pi * i / n
            px, pd = xk + rk * math.cos(a), dk + rk * math.sin(a)
            cut(ring, cyl((px, y0 - 0.1, pd), (px, top - 0.5, pd), 0.3))
        for k in range(int((top - 0.5 - y0) / 0.9)):   # aneis cruzados (efeito diamante)
            yk = y0 + 0.45 + 0.9 * k
            cut(ring, cut(cyl((xk, yk, dk), (xk, yk + 0.35, dk), rk + 0.1),
                          cyl((xk, yk - 0.1, dk), (xk, yk + 0.45, dk), rk - 0.25)))
        cut(ring, cyl((xk, top - 0.5, dk), (xk, top + 1, dk), rk - 0.5))
        out.append(("Coroa", ring, "prata"))
        out.append(("Coroa tampa", cyl((xk, top - 0.5, dk), (xk, top - 0.02, dk), rk - 0.55), "preto"))
    else:
        kx, ky, kr = DISCO
        d = cyl((kx, ky, -1.5), (kx, ky, 5.0), kr)
        for i in range(30):
            a = 2 * math.pi * i / 30
            px, py = kx + kr * math.cos(a), ky + kr * math.sin(a)
            cut(d, cyl((px, py, -1.6), (px, py, 5.1), 0.4))
        out.append(("Disco", d, "prata"))
    out.append(("Tela", box(TELA[0], TELA[0] + TELA[2], H - TRECHO, TELA[1] + TELA[3], FRENTE, FRENTE + 1.0), "vidro"))
    return out


CORES = {"teal": (38, 190, 205), "branco": (238, 238, 232), "rosa": (226, 42, 92),
         "prata": (190, 192, 196), "preto": (22, 22, 24), "vidro": (8, 8, 10), "luz": (250, 250, 255)}


def base_appearance(app):
    best = None
    libs = app.materialLibraries
    for i in range(libs.count):
        try:
            apps = libs.item(i).appearances
        except Exception:
            continue
        for j in range(apps.count):
            a = apps.item(j)
            n = a.name.lower()
            if ("plast" in n or "plást" in n) and ("fosc" in n or "matte" in n or "mate" in n):
                return a
            if best is None and ("plast" in n or "plást" in n):
                best = a
    return best


def color_appearance(design, base, name, rgb):
    ap = design.appearances.itemByName(name)
    if ap:
        return ap
    ap = design.appearances.addByCopy(base, name)
    for k in range(ap.appearanceProperties.count):
        cp = adsk.core.ColorProperty.cast(ap.appearanceProperties.item(k))
        if cp:
            try:
                cp.value = adsk.core.Color.create(rgb[0], rgb[1], rgb[2], 255)
            except Exception:
                pass
    return ap


def snap(app, name, eye, target, up, extents):
    vp = app.activeViewport
    cam = vp.camera
    cam.isSmoothTransition = False
    cam.cameraType = adsk.core.CameraTypes.OrthographicCameraType
    cam.eye = adsk.core.Point3D.create(*[c * MM for c in eye])
    cam.target = adsk.core.Point3D.create(*[c * MM for c in target])
    cam.upVector = adsk.core.Vector3D.create(*up)
    cam.viewExtents = extents * MM
    vp.camera = cam
    vp.refresh()
    adsk.doEvents()
    path = os.path.join(OUT_DIR, name + ".png")
    vp.saveAsImageFile(path, 1600, 900)
    return path


def run(context):
    global _tbm, _dx
    app = adsk.core.Application.get()
    ui = app.userInterface
    try:
        design = adsk.fusion.Design.cast(app.activeProduct)
        _tbm = adsk.fusion.TemporaryBRepManager.get()
        os.makedirs(OUT_DIR, exist_ok=True)

        built = []   # (variante, [(nome, corpo, cor)], dx)
        for i, v in enumerate(VARIANTES):
            _dx = X0 + i * (W + ESPACO)
            parts = [("Frente", segmento(v), "teal")] + pecas(v)
            built.append((v, parts, _dx))

        root = design.rootComponent
        for k in range(root.occurrences.count - 1, -1, -1):     # apaga demos anteriores
            if root.occurrences.item(k).component.name.startswith(DEMOS_COMP):
                root.occurrences.item(k).deleteMe()
        occ = root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
        comp = occ.component
        comp.name = "KiMusic demos botoes"
        flat = [(v["nome"] + " - " + n, b, c) for (v, parts, _) in built for (n, b, c) in parts]
        if design.designType == adsk.fusion.DesignTypes.ParametricDesignType:
            base = comp.features.baseFeatures.add()
            base.startEdit()
            for _, b, _c in flat:
                comp.bRepBodies.add(b, base)
            base.finishEdit()
        else:
            for _, b, _c in flat:
                comp.bRepBodies.add(b)

        notes = []
        base_ap = None
        try:
            base_ap = base_appearance(app)
        except Exception:
            pass
        aps = {}
        for i, (n, _b, c) in enumerate(flat):
            bd = comp.bRepBodies.item(i)
            bd.name = n
            if base_ap:
                try:
                    if c not in aps:
                        aps[c] = color_appearance(design, base_ap, "KiMusic " + c, CORES[c])
                    bd.appearance = aps[c]
                except Exception:
                    if "cor" not in notes:
                        notes.append("cor")
        if not base_ap:
            notes.append("sem aparencia base: imagens sem cor")

        n = exportar_stl()
        msg = "Demos criados: %d. %d STL em %s" % (len(built), n, os.path.join(OUT_DIR, "stl"))
        if notes:
            msg += "\nAvisos: " + ", ".join(notes)
        ui.messageBox(msg, "KiMusic demos")
    except Exception:
        ui.messageBox("Erro nos demos:\n{}".format(traceback.format_exc()), "KiMusic demos")


# ------------------------------------------------------------------ fotos (rodar pelo console de texto)
DEMOS_COMP = "KiMusic demos botoes"


def mostrar(tag=None):
    """Mostra so os corpos do demo `tag` (ex. 'D1'); None volta tudo como estava."""
    app = adsk.core.Application.get()
    root = adsk.fusion.Design.cast(app.activeProduct).rootComponent
    for k in range(root.occurrences.count):
        o = root.occurrences.item(k)
        if o.component.name.startswith(DEMOS_COMP):
            o.isLightBulbOn = True
            for b in o.component.bRepBodies:
                b.isLightBulbOn = (tag is None) or b.name.startswith(tag + " ")
        else:
            o.isLightBulbOn = tag is None and o.component.name.startswith("KiMusic carcaca v1.7")
    return True


def foto(nome, w=2400, h=1350):
    """Enquadra o que esta visivel e salva cad/demos/<nome>.png."""
    vp = adsk.core.Application.get().activeViewport
    vp.fit()
    adsk.doEvents()
    vp.refresh()
    os.makedirs(OUT_DIR, exist_ok=True)
    return vp.saveAsImageFile(os.path.join(OUT_DIR, nome + ".png"), w, h)


def fotos(vista):
    """Uma foto de cada demo na vista atual (a vista e escolhida no ViewCube)."""
    ok = [foto(v["nome"].split(" ")[0] + "_" + vista) for v in VARIANTES if mostrar(v["nome"].split(" ")[0])]
    return ok


def exportar_stl(pasta=None):
    """Exporta cada corpo dos demos como STL em cad/demos/stl (para renderizar fora do Fusion)."""
    app = adsk.core.Application.get()
    design = adsk.fusion.Design.cast(app.activeProduct)
    pasta = pasta or os.path.join(OUT_DIR, "stl")
    os.makedirs(pasta, exist_ok=True)
    em = design.exportManager
    root = design.rootComponent
    n = 0
    for k in range(root.occurrences.count):
        o = root.occurrences.item(k)
        if not o.component.name.startswith(DEMOS_COMP):
            continue
        for b in o.component.bRepBodies:
            nome = "".join(ch if ch.isalnum() else "_" for ch in b.name)
            opt = em.createSTLExportOptions(b, os.path.join(pasta, nome + ".stl"))
            opt.meshRefinement = adsk.fusion.MeshRefinementSettings.MeshRefinementHigh
            em.execute(opt)
            n += 1
    return n
