// =========================================================================
// COUVERCLE SEUL V5 - VERIFIE POUR BOITIER V4 DEJA IMPRIME
// =========================================================================

// --- PARAMETRES IDENTIQUES AU BOITIER V4 ---
int_x         = 57.50;
int_y         = 85.50;
paroi         = 2.40;
longueur_clip = 8.00;    // Rainure boitier = 8.60 mm (0.30 mm de marge/cote)

// --- PARAMETRES LÈVRE & ERGOTS ---
jeu_levre     = 0.45;
levre_ep      = 1.20;
levre_h       = 3.40;
saillie_clip  = 0.85;    // Accroche nette de 0.40 mm dans la rainure

ext_x = int_x + 2 * paroi;
ext_y = int_y + 2 * paroi;

// --- MODULE : ERGOT AVEC CHANFREIN D'ENTREE DOUX ---
module ergot_clip(longueur, saillie) {
    hull() {
        // Base contre la levre (haut de la gorge)
        cube([0.01, longueur, 0.01]);
        // Epaulement de retenue (0.25 mm sous le haut)
        translate([saillie, 0.2, 0.25])
            cube([0.01, longueur - 0.4, 0.50]);
        // Pointe du chanfrein d'insertion (1.50 mm -> 2.35 mm sous le bord du boitier)
        translate([0, 0.5, 1.50])
            cube([0.01, longueur - 1.0, 0.01]);
    }
}

// --- MODULE : COUVERCLE CLIPSABLE ---
module couvercle() {
    marge_bout_y = 7.00;
    
    difference() {
        union() {
            // Plaque superieure
            cube([ext_x, ext_y, paroi]);
            
            // Levre de centrage
            translate([paroi + jeu_levre, paroi + jeu_levre, paroi])
                difference() {
                    cube([int_x - 2 * jeu_levre, int_y - 2 * jeu_levre, levre_h]);
                    translate([levre_ep, levre_ep, -1])
                        cube([int_x - 2 * (jeu_levre + levre_ep), int_y - 2 * (jeu_levre + levre_ep), levre_h + 2]);
                }
                
            // 4 Ergots alignes sur les rainures du boitier V4 (48% et 74% en Y)
            for (y_pos = [ext_y * 0.48, ext_y * 0.74]) {
                // Cote gauche
                translate([paroi + jeu_levre, y_pos - longueur_clip / 2, paroi + 0.85])
                    mirror([1, 0, 0])
                        ergot_clip(longueur_clip, saillie_clip);
                        
                // Cote droit
                translate([ext_x - paroi - jeu_levre, y_pos - longueur_clip / 2, paroi + 0.85])
                    ergot_clip(longueur_clip, saillie_clip);
            }
        }
        
        // 5 Rainures longitudinales pleine longueur
        for (i = [0 : 4]) {
            translate([paroi + 9.0 + i * 9.5, marge_bout_y, -1])
                cube([3.2, ext_y - 2 * marge_bout_y, paroi + 2]);
        }
    }
}

couvercle();