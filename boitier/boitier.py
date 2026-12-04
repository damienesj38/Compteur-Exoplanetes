# Boîtier pour Elecrow CrowPanel Advance 7" (V1.4 / V1.5) sans boîtier acrylique.
# Écran droit, posé sur 2 pieds à emboîter. Cotes tirées du fichier Eagle V1.5 et du
# modèle 3D officiel d'Elecrow (advance-hmi7_0_asm-20260116.stp).
#
# Repère de la carte (Eagle) : X 0 -> 176,86 mm, Y 0 -> 103,96 mm, vue côté composants
# (dos de l'écran). Z vers l'arrière ; Z = 0 = dos du circuit, la vitre est à Z = -7,0.
# Repère du boîtier : Z = 0 = face avant de la façade, Z croît vers l'arrière.
import cadquery as cq

# ---------------- Cotes de la carte
PCB_X, PCB_Y = 176.86, 103.96
TROUS = [(3.0, 3.0), (3.0, 100.96), (173.86, 3.0), (173.86, 100.96)]  # M3, Ø 3,2
LCD = (6.0, 2.1, 170.9, 102.1)  # contour du module écran (vitre tactile)
USB_Y, USB_Z = 52.0, 1.1        # centre de la prise USB-C (repère carte)
BOUTONS = [(4.24, 37.23), (4.24, 43.73)]  # BOOT et RESET, appui par l'arrière

# ---------------- Paramètres du boîtier
JEU = 0.6          # jeu autour du circuit
PAROI = 2.4
FACADE = 2.0       # épaisseur de la façade devant la vitre
VITRE_Z = -7.0     # face avant de la vitre (repère carte)
DZ = FACADE - VITRE_Z          # passage repère carte -> boîtier en Z (= 9,0)
DX = DY = PAROI + JEU          # passage repère carte -> boîtier en X et Y
COMPOSANTS_MAX_Z = 8.0         # plus haut composant au dos (connecteurs Grove)
DOS_INT = COMPOSANTS_MAX_Z + DZ + 2.0   # face intérieure du couvercle (19,0)
COUV = 2.5                      # épaisseur du couvercle
PROF = DOS_INT + COUV           # profondeur totale (21,5)
EXT_X = PCB_X + 2 * DX
EXT_Y = PCB_Y + 2 * DY
R_ANGLE = 6.0
R_INT = 1.5        # rayon intérieur : le coin carré du circuit doit passer

# Fenêtre : 161 x 93 mm, centrée sur le module écran (zone active 154,2 x 85,92 mm, plan LI070DE42Y)
FEN_W, FEN_H = 161.0, 93.0
FEN_CX = (LCD[0] + LCD[2]) / 2 + DX
FEN_CY = (LCD[1] + LCD[3]) / 2 + DY

# Fixation : 4 vis M3 x 18 fraisées, du couvercle jusqu'aux inserts des colonnettes
INSERT_D, INSERT_L = 4.0, 4.5
COL_R = 2.95                   # rayon des colonnettes (le module écran commence à 3 mm du trou)
COL_HAUT = -1.6 + (FACADE - VITRE_Z)  # face avant du circuit dans le repère boîtier (7,4)
TUBE_R = 3.0                   # rayon des tubes du couvercle (rognés le long des parois)


def boite_arrondie(x, y, z, r):
    return cq.Workplane("XY").box(x, y, z, centered=False).edges("|Z").fillet(r)


DECOR_P = FACADE + 0.01   # le décor traverse la façade : on devine le bord de l'écran


def decor():
    """Lamelles inclinées et triangles d'angle des bandeaux latéraux (repère boîtier,
    face avant en Z = 0), découpés à travers la façade."""
    bord = 3.0                                   # marge depuis le bord extérieur
    x0g, x1g = bord, FEN_CX - FEN_W / 2 - 2.2     # bandeau gauche
    x0d, x1d = FEN_CX + FEN_W / 2 + 2.2, EXT_X - bord
    y_bas, y_haut = FEN_CY - FEN_H / 2 + 1.0, FEN_CY + FEN_H / 2 - 1.0
    tri = 9.0                                    # hauteur des triangles d'angle
    pas, ep, pente = 6.0, 3.2, 2.6               # lamelles : pas, épaisseur, décalage
    formes = []
    for (x0, x1, sens) in ((x0g, x1g, 1), (x0d, x1d, -1)):
        w = x1 - x0
        # triangles : angle droit côté extérieur
        xe, xi = (x0, x1) if sens > 0 else (x1, x0)
        for (yb, sy) in ((y_bas, 1), (y_haut, -1)):
            formes.append([(xe, yb), (xi, yb), (xe, yb + sy * tri)])
        # lamelles en parallélogramme entre les triangles
        y = y_bas + tri + 2.0
        while y + ep + pente <= y_haut - tri - 2.0:
            ya, yb2 = (y, y + pente) if sens > 0 else (y + pente, y)   # symétrie gauche/droite
            formes.append([(x0, ya), (x1, yb2), (x1, yb2 + ep), (x0, ya + ep)])
            y += pas
    solide = None
    for pts in formes:
        f = cq.Workplane("XY").polyline(pts).close().extrude(DECOR_P)
        solide = f if solide is None else solide.union(f)
    return solide


def facade():
    # coque pleine puis évidement intérieur
    coque = boite_arrondie(EXT_X, EXT_Y, DOS_INT, R_ANGLE).faces("<Z").edges().fillet(1.2)
    vide = (cq.Workplane("XY").box(EXT_X - 2 * PAROI, EXT_Y - 2 * PAROI, DOS_INT, centered=False)
            .edges("|Z").fillet(R_INT)
            .translate((PAROI, PAROI, FACADE)))
    coque = coque.cut(vide)

    # fenêtre de l'écran, avec chanfrein à 45° côté extérieur
    fen = (cq.Workplane("XY").rect(FEN_W, FEN_H).extrude(FACADE)
           .faces("<Z").edges().chamfer(FACADE - 0.6)
           .translate((FEN_CX, FEN_CY, 0)))
    coque = coque.cut(fen)

    # décor des bandeaux gauche et droit : lamelles inclinées et triangles d'angle,
    # découpés à travers la façade
    coque = coque.cut(decor())

    # 4 colonnettes sous les trous d'angle du circuit, avec un insert M3 au sommet.
    # Les vis du couvercle traversent ses tubes et le circuit, puis se vissent dans
    # ces inserts : une seule série de 4 vis tient tout, et rien ne dépasse au-dessus
    # du circuit, qui entre donc à plat.
    h_col = COL_HAUT - FACADE
    for (x, y) in TROUS:
        cx, cy = x + DX, y + DY
        col = cq.Workplane("XY").circle(COL_R).extrude(h_col).translate((cx, cy, FACADE))
        coque = coque.union(col)
        coque = coque.cut(cq.Workplane("XY").circle(INSERT_D / 2).extrude(INSERT_L + 0.01)
                          .translate((cx, cy, COL_HAUT - INSERT_L)))
        coque = coque.cut(cq.Workplane("XY").circle(1.6).extrude(COL_HAUT - INSERT_L - FACADE - 0.4)
                          .translate((cx, cy, FACADE + 0.4)))

    # ouverture USB-C sur le côté (15 x 10 mm, coins arrondis)
    uy, uz = USB_Y + DY, USB_Z + DZ
    usb = (cq.Workplane("YZ").center(uy, uz).rect(15.0, 10.0).extrude(PAROI + 2)
           .edges("|X").fillet(2.5).translate((EXT_X - PAROI - 1, 0, 0)))
    coque = coque.cut(usb)
    return coque


def couvercle():
    lev = 0.25  # jeu de la lèvre de centrage
    plaque = boite_arrondie(EXT_X, EXT_Y, COUV, R_ANGLE)
    levre = (cq.Workplane("XY").box(EXT_X - 2 * PAROI - 2 * lev, EXT_Y - 2 * PAROI - 2 * lev, 2.0, centered=False)
             .edges("|Z").fillet(1.5).translate((PAROI + lev, PAROI + lev, -2.0)))
    creux = (cq.Workplane("XY").box(EXT_X - 2 * PAROI - 2 * lev - 3.2, EXT_Y - 2 * PAROI - 2 * lev - 3.2, 2.0, centered=False)
             .translate((PAROI + lev + 1.6, PAROI + lev + 1.6, -2.0)))
    c = plaque.union(levre.cut(creux))
    # 4 tubes qui descendent jusqu'au dos du circuit, rognés pour ne pas toucher les parois
    h_tube = DOS_INT - (0.0 + DZ)          # du couvercle au dos du circuit (10 mm)
    interieur = (cq.Workplane("XY").box(EXT_X - 2 * PAROI - 0.6, EXT_Y - 2 * PAROI - 0.6, h_tube + 2, centered=False)
                 .translate((PAROI + 0.3, PAROI + 0.3, -h_tube - 1)))
    for (x, y) in TROUS:
        cx, cy = x + DX, y + DY
        tube = cq.Workplane("XY").circle(TUBE_R).extrude(h_tube).translate((cx, cy, -h_tube)).intersect(interieur)
        c = c.union(tube)
        c = c.cut(cq.Workplane("XY").circle(1.7).extrude(h_tube + COUV + 2).translate((cx, cy, -h_tube - 1)))
        c = c.cut(cq.Workplane("XY").circle(1.7).workplane(offset=1.5).circle(2.85).loft()
                  .translate((cx, cy, COUV - 1.5)))
    # trous d'accès aux boutons BOOT et RESET (pointe de trombone)
    for (bx, by) in BOUTONS:
        c = c.cut(cq.Workplane("XY").circle(1.5).extrude(COUV + 4).translate((bx + DX, by + DY, -2)))
    # aérations : 2 rangées de fentes
    for i in range(8):
        for yv in (EXT_Y - 22, 22):
            c = c.cut(cq.Workplane("XY").box(16, 2.4, COUV + 4).edges("|Z").fillet(1.1)
                      .translate((EXT_X / 2 - 70 + i * 20, yv, COUV / 2)))
    # le couvercle est modélisé à sa place : face intérieure en Z = 0 -> on le décale
    return c.translate((0, 0, DOS_INT))


def pied():
    fente = PROF + 0.3
    L, P, H, PROF_FENTE = 40.0, 55.0, 14.0, 8.0
    p = (cq.Workplane("XY").box(L, P, H, centered=False)
         .edges("|Z").fillet(6).edges(">Z").fillet(1.0))
    f = cq.Workplane("XY").box(L + 2, fente, PROF_FENTE + 1, centered=False).translate((-1, (P - fente) / 2, H - PROF_FENTE))
    p = p.cut(f)
    # petit chanfrein d'entrée
    for yy in ((P - fente) / 2, (P + fente) / 2):
        p = p.cut(cq.Workplane("YZ").polyline([(-1.2, H + 0.01), (1.2, H + 0.01), (0, H - 1.2)]).close()
                  .extrude(L + 2).translate((-1, yy, 0)))
    return p


if __name__ == "__main__":
    import sys
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    fa, co, pi = facade(), couvercle(), pied()
    cq.exporters.export(fa, f"{out}/facade.step")
    cq.exporters.export(co, f"{out}/couvercle.step")
    cq.exporters.export(pi, f"{out}/pied.step")
    # STL prêts à imprimer. Le couvercle se pose face extérieure sur le plateau : il est
    # retourné par une ROTATION de 180° autour de X (une symétrie le mettrait en miroir).
    def au_sol(w):
        bb = w.val().BoundingBox()
        return w.translate((-bb.xmin, -bb.ymin, -bb.zmin))
    cq.exporters.export(au_sol(fa), f"{out}/facade.stl", tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(au_sol(co.rotate((0, 0, 0), (1, 0, 0), 180)), f"{out}/couvercle.stl",
                        tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(au_sol(pi), f"{out}/pied.stl", tolerance=0.02, angularTolerance=0.1)
    print("extérieur", round(EXT_X, 2), round(EXT_Y, 2), round(PROF, 2))
