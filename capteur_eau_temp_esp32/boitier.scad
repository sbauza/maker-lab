// =========================================================================
// BOITIER CARAVANE MINI-FREESTYLE 380 - V4 RAINURES PLEINE LONGUEUR
// =========================================================================

// --- PARAMETRES INTERIEURS ---
int_x       = 57.50;     // Largeur interieure (56.2 hors-tout + 1.3 mm de marge)
int_y       = 85.50;     // Longueur interieure (84.0 hors-tout + 1.5 mm de marge)
hauteur_bb  = 9.50;      // Epaisseur breadboard + mousse adhesive d'origine
hauteur_int = 30.00;     // Hauteur interieure compacte (20.5 mm utiles au-dessus de la BB)
paroi       = 2.40;      // Epaisseur uniforme sur les 4 parois

// Hauteur Z de l'axe des entrees de fils sur les borniers
z_axe_bornier = 5.0;     

// Parametres des clips (fermeture douce sans forcer)
saillie_clip  = 0.45;
longueur_clip = 8.0;

// Dimensions exterieures calculees (symetriques)
ext_x    = int_x + 2 * paroi;
ext_y    = int_y + 2 * paroi;
ext_z    = hauteur_int + paroi;
z_sortie = paroi + hauteur_bb + z_axe_bornier;

$fn = 32;

// --- MODULE : LUMIERE OBLONGUE SUR PAROI GAUCHE ---
module lumiere_paroi_x(longueur_y, hauteur_z, epaisseur_x) {
    hull() {
        translate([0, hauteur_z / 2, 0])
            rotate([0, 90, 0])
                cylinder(h = epaisseur_x, d = hauteur_z);
        translate([0, longueur_y - hauteur_z / 2, 0])
            rotate([0, 90, 0])
                cylinder(h = epaisseur_x, d = hauteur_z);
    }
}

// --- MODULE : BOITIER PRINCIPAL ---
module boitier() {
    difference() {
        // Corps exterieur symetrique
        cube([ext_x, ext_y, ext_z]);
        
        // Evidement interieur unique
        translate([paroi, paroi, paroi])
            cube([int_x, int_y, hauteur_int + 1]);
            
        // 1. Decoupe USB-C (Paroi inferieure Y=0, centree)
        translate([ext_x / 2 - 6.5, -1, paroi + 15.0 - 4.0])
            cube([13.0, paroi + 2, 8.0]);
            
        // 2. Passage horizontal Y25 + Alim (longueur 22 mm)
        translate([-1, paroi + 8.0, z_sortie])
            lumiere_paroi_x(22.0, 6.5, paroi + 2);
            
        // 3. Passage horizontal sortie NE324 JP9 (Paroi gauche X=0, haut - 12 mm)
        translate([-1, ext_y - paroi - 13.0, z_sortie])
            lumiere_paroi_x(12.0, 6.5, paroi + 2);
            
        // 4. Rainures interieures pour les 4 clips (parois gauche et droite)
        for (y_pos = [ext_y * 0.48, ext_y * 0.74]) {
            translate([paroi - saillie_clip - 0.1, y_pos - longueur_clip / 2, ext_z - 2.4])
                cube([saillie_clip + 0.2, longueur_clip + 0.6, 1.5]);
            translate([ext_x - paroi - 0.1, y_pos - longueur_clip / 2, ext_z - 2.4])
                cube([saillie_clip + 0.2, longueur_clip + 0.6, 1.5]);
        }
        
        // 5. Encoche tournevis pour ouverture (Paroi droite, milieu)
        translate([ext_x - 1.5, ext_y / 2 - 4.0, ext_z - 1.5])
            cube([2.5, 8.0, 2.0]);
            
        // 6. Fentes d'aeration au fond
        for (i = [1 : 4]) {
            translate([paroi + 10, paroi + i * 17, -1])
                cube([int_x - 20, 1.5, paroi + 2]);
        }
    }
}

// --- MODULE : COUVERCLE CLIPSABLE A RAINURES PLEINE LONGUEUR ---
module couvercle() {
    jeu_levre    = 0.45;
    levre_ep     = 1.20;
    levre_h      = 3.20;
    marge_bout_y = 7.00; // Bordure pleine aux extremites pour garder la rigidite
    
    difference() {
        union() {
            // Plaque superieure parfaitement alignee sur ext_x / ext_y
            cube([ext_x, ext_y, paroi]);
            
            // Levre de centrage symetrique
            translate([paroi + jeu_levre, paroi + jeu_levre, paroi])
                difference() {
                    cube([int_x - 2 * jeu_levre, int_y - 2 * jeu_levre, levre_h]);
                    translate([levre_ep, levre_ep, -1])
                        cube([int_x - 2 * (jeu_levre + levre_ep), int_y - 2 * (jeu_levre + levre_ep), levre_h + 2]);
                }
                
            // 4 Ergots de clipsage
            for (y_pos = [ext_y * 0.48, ext_y * 0.74]) {
                translate([paroi + jeu_levre - saillie_clip, y_pos - longueur_clip / 2, paroi + 1.1])
                    cube([saillie_clip, longueur_clip, 1.2]);
                translate([ext_x - paroi - jeu_levre, y_pos - longueur_clip / 2, paroi + 1.1])
                    cube([saillie_clip, longueur_clip, 1.2]);
            }
        }
        
        // 5 Rainures longitudinales sur toute la longueur utile (76.3 mm de long)
        for (i = [0 : 4]) {
            translate([paroi + 9.0 + i * 9.5, marge_bout_y, -1])
                cube([3.2, ext_y - 2 * marge_bout_y, paroi + 2]);
        }
    }
}

// --- AFFICHAGE COTE A COTE POUR EXPORT ---
boitier();

//translate([ext_x + 15, 0, 0])
//    couvercle();