# Vérifications hôtes Vita

Exécuter depuis la racine du projet avec g++ C++17 et Python 3. Les stubs audio remplacent seulement les appels système Vita ; le mixeur testé est le code réel.

- Comportement, munitions, options et sauvegardes v1/v3 : compiler `gameplay.cpp` avec `-Isource/trunk/vita/xrGame`. Passer un dossier temporaire vide au programme.
- Audio : compiler `audio.cpp` avec `-Isource/trunk/vita/tests/audio_stubs -Isource/trunk/vita/xrGame`.
- Menus : générer les fonctions de dessin depuis le code réel avec `prepare_menu_fixture.py DOSSIER_TEMP`, puis compiler `menus.cpp` avec `-IDOSSIER_TEMP` ; le canevas de contrôle enregistre les rectangles des fonctions de dessin.
- Shaders : `python3 source/trunk/vita/tests/graphics.py`. Requiert EGL Mesa et libGL avec rendu hors écran ; aucun module Python externe. Compile les shaders réels et contrôle le FXAA, le foyer du DOF et l’interpolation des PNJ par lecture des pixels.
- Modèles : préparer les fixtures avec `prepare_npc_fixtures.py DOSSIER_ASSETS DOSSIER_FIXTURES`, puis compiler `npc_models.cpp` et `vita_trader_model.cpp` avec `-Isource/trunk/vita/tests/model_stubs -Isource/trunk/vita/xrGame`. Passer les deux dossiers au programme. Les modèles OGF et `stalker_animation.omf` doivent être extraits des données originales du joueur et ne sont pas fournis. Les matrices du stub reprennent les fonctions des en-têtes mathématiques du projet.
- Activer `-fsanitize=address,undefined -g -O1` pour les vérifications mémoire des tests C++.

La validation matérielle Vita reste nécessaire pour les FPS, le compilateur de shaders embarqué, les transitions de résolution et le MSAA. Le DOF et le MSAA ne sont pas combinés. Les effets sont désactivés par défaut.


Le test `assault_advance.cpp` requiert le `level.cform` original en argument. Compiler ce test avec `vita_cform_ground.cpp` et le chemin d’inclusion xrGame. Il reproduit l’absence de tirs depuis l’ancien point final, vérifie les trois parcours sans franchissement de mur, puis simule leur progression et le combat avec au moins deux tireurs alliés. La recherche est limitée à 2 200 positions, calculées au chargement.

Pour la 0.0.17 :
- `economy.cpp` : compiler avec `-Isource/trunk/vita/xrGame` puis passer un dossier temporaire vide. Il vérifie aussi les migrations v1/v2/v3 et les échanges/butins atomiques.
- `inventory_ui.cpp` : exécuter `python3 source/trunk/vita/tests/prepare_inventory_fixture.py DOSSIER_TEMP` puis compiler avec `-Isource/trunk/vita/xrGame -IDOSSIER_TEMP`. Passer DOSSIER_TEMP au binaire : il y écrit inventory.csv/trade.csv/loot.csv issus des méthodes de production.
- Les fixtures PNJ doivent désormais inclure le clip 78, pour contrôler la dernière pose couchée de norm_death_0.
- `assault_advance.cpp` vérifie aussi que la réserve du bunker est placée sur le sol avec une ligne de vue accessible.

Pour la 0.0.18 :
- Sauvegardes : format 4 de 4224 octets. `economy.cpp` vérifie aussi une ancienne sauvegarde v3 à 12 objets, les nouvelles armes/munitions/accessoires et le cas six PM/140 cartouches (10,86 kg).
- `settings.cpp` vérifie les paramètres OPT1/OPT2, les 12 réglages, les bornes et la corruption.
- `player_weapons.cpp` + `vita_trader_model.cpp` avec model_stubs : argument = dossier meshes/weapons extrait. Vérifie BM16/AK74/RGD5/F1/PM, vrais clips et accessoires, conservation des cartouches, trajectoire/fusée/ligne de vue. Les banques d’une arme principale et d’un type de grenade sont chargées à la demande.
- `prepare_inventory_fixture.py` écrit aussi `vita_dialog_draw.inc`, branche d’écran original de `draw_panel`. Compiler `dialogue_ui.cpp` avec ce dossier en inclusion pour les bornes/UV.
- `menus.cpp` accepte le dossier de sortie et enregistre options-0..3.csv. Le même code de dessin teste les quatre onglets et les contrôles.
- `extract_original.py` lit les archives d’origine depuis le dossier fourni et garde un index JSON. Le décodeur LZH est compilé depuis LzHuf.cpp (génération hôte dans build/review-assets) ; LZO provient de liblzo2.
- `convert_original_audio.py` convertit les sons Vorbis originaux en PCM mono 24 kHz. Bibliothèques de décodage hôte seulement décompressées localement ; aucune dépendance ajoutée à la Vita.


## Planque de Strelok — 0.0.26
- Sauvegardes courantes : v8, 23232 octets, quatre cartes ; lecture des anciens formats conservée.
- Test privé avec données originales locales : compiler strelok.cpp avec vita_cform_ground.cpp et vita_trader_model.cpp, inclure model_stubs et xrGame. Arguments : dossier des ressources extraites, dossier contenant une vraie sauvegarde v7 de la Décharge (story3), dossier temporaire de sortie.
- Vérifie appuis de transition/échelle, visibilité de la clé, modèle d'origine, message FR/EN, migration v7, découverte/récupération, unicité/non-vente, poids100g et persistance sur aller-retour. N'exporter aucune ressource originale ni sauvegarde privée.
- Les tests sans assets gameplay/inventory_ui/dialogue_ui/menus/campaign_interaction sont adaptés à24 objets et au panneau d'informations sans portrait.


## Réduction des pauses — 0.0.27
- prepare_campaign_cache_fixture.py extrait les vraies méthodes de cache de pages et les blocs de préparation/activation du menu. Compiler campaign_ui_cache.cpp et pause_cache.cpp avec le dossier généré et xrGame ; ASan/UBSan recommandés.
- Le test des pages couvre préchauffage, changement de page sans font/upload, éviction LRU bornée, échec allocation et libération unique. Le test pause vérifie une préparation puis huit activations/fermetures sans relecture et avec musique coupée hors menu.
- collision_storage.cpp : comparer les3000résultats au témoin .26/.25 (première ligne mémoire différente). La limite de32MiB reste vérifiée sur le CFORM Cordon original.
- Escaliers, campagne et strelok.cpp doivent rester passants. Bounds3D conservatrices par groupes contigus, aucun changement des seuils de marche ni du format sauvegarde8.
- Nouveau journal : debug_pause_menu prepared/opened, debug_strelok ui_prepared_pages, debug_save_browser prepare_us/modal_us, debug_save_io capture_us/io_us. Le temps passé à choisir un emplacement n'est pas la durée d'une écriture.
- Le script vita_sce_gap.ld maintient un espace hors du segment exécutable pour les métadonnées SCE générées par vita-elf-create. Il doit accompagner CMake lors de l'export des sources.


## Confirmation de zone — ajout à 0.0.27
- prepare_zone_confirmation_fixture.py extrait les branches réelles d'entrée/transition et le dessin du pop-up. Compiler zone_confirmation.cpp et zone_confirmation_ui.cpp avec le dossier généré et xrGame.
- Vérifie qu'ouvrir/annuler ne lance pas de changement ni de checkpoint, qu'une confirmation appelle le chargement après validation, les boutons maintenus, priorité de l'annulation, verrous de mission, passage invalidé, six sorties et les limites/UV de la fenêtre et de son repli sans cadre.
- Au point de passage : Carré ouvre, Croix confirme, Rond annule. Le monde attend la réponse ; les délais de combat sont décalés comme pour le menu pause.


## Navigateur de sauvegardes — 0.0.28
- prepare_save_browser_fixture.py extrait les vraies méthodes VitaSaveUI et le helper de préparation. Compiler save_browser.cpp avec xrGame et le dossier généré ; ASan/UBSan recommandés.
- Vérifie préparation/réouvertures sans recharger les images ni créer de font/texture, bascule Sauvegarder/Charger, liste revérifiée à chaque ouverture, reconstruction de l'emplacement modifié seulement, suppression/corruption/autosauvegarde, échec d'allocation atomique, PGF absent/échec puis récupération, aperçus,144dessins et nettoyage des alias sans double libération.
- Le test gameplay existant exerce les lectures/écritures et migrations du backend, inchangé. Les métadonnées d'affichage sont comparées champ par champ ; le contenu d'une sauvegarde n'est jamais chargé depuis le cache UI.


## Cinématiques originales — 0.0.29
CMake3.19 minimum pour le dossier third_party. Construire les codecs hôtes avec cmake -S source/trunk/vita/third_party -B build/codecs-host puis cmake --build build/codecs-host.
- theora_original.cpp : code réel vita_ogg_decoder.cpp, bibliothèques statiques stalker_theora/stalker_vorbis/stalker_ogg et libm. Arguments : TSV de13lignes (nom, puis cheminArchive/offset/taille pour vidéo, gauche, droite), dossier de sortie. Les39plages doivent venir des données originales de l'utilisateur ; aucune donnée de jeu fournie. Vérifie toutes les images, pistes et timestamps, sortiesYUV/PCM, lectures32Ko et fermetures ; rejette une plage tronquée.
- prepare_cinematic_fixture.py DOSSIER extrait les fonctions réelles du lecteur et du dessin. cinematic_player.cpp se lie avec vita_ogg_decoder.cpp, les trois codecs, pthread et les dossiers d'inclusion ogg/theora/vorbis. Argument : dossier de ressources originales extraites (textures/intro/intro_gsc.ogm et sons scenario/video/intro_gsc_l/r.ogg). GL, audioout et ordonnanceur Vita simulés, codecs réels ; EOF/réouverture/pause/passage/absence/corruption et échecs shader/thread/audio avec nettoyage. Le stub GL reproduit le rejet de GL_UNPACK_ALIGNMENT par vitaGL ; l'échec d'upload injecté doit être journalisé séparément de Theora.
- cinematic_state.cpp : politiques de lancement, boutons maintenus, pause/timeouts et phases Sidorovitch ; inclure xrGame.
- cinematic_ui.cpp : galerie et ressources/bornes/UV/échecs ; inclure xrGame et le dossier généré.
- cinematic_queue.cpp : file SPSC bornée,100000images concurrentes, capacité, ordre et réutilisation des buffers ; inclure xrGame et lier pthread.
- graphics.py vérifie aussi le shader réel YUV420 avec3textures LUMINANCE et pixelsBT.601 noir/blanc/rouge/gris.
Activer ASan/UBSan pour les testsC++. Ils ne remplacent pas les essais de débit et de synchronisation sur Vita. Plus aucun lecteurAvPlayer ni MP4 requis.

Le stub audio du lecteur conserve aussi le pointeur PCM après le retour de sortie jusqu'à l'appel suivant/drain : il vérifie l'absence de réécriture et sa validité après arrêt des threads. Les lectures complètes/pause/reprise/réouverture comparent l'intégralité des blocs envoyés à une référence décodée séparément, remplissage final compris. Les blocs courants contiennent2048frames et alternent entre deux buffers détenus par Playback.


Mémoire de la scène Sidorovitch : trader_cinematic_memory.cpp se compile avec vita_trader_model.cpp, model_stubs et xrGame, sous ASan/UBSan. Arguments : dossier original extrait, budget enMio, sortie binaire des poses. Les allocations du parseur sont comptées via new/delete instrumentés, hors données d'entrée ;32Mio doit suffire avec pic<26Mio et capacité égale à la taille utile. La sortie binaire peut être comparée à l'ancienne implémentation pour garantir toutes les poses inchangées. trader_cinematic.cpp exerce aussi un clip optionnel incohérent après préallocation et un clip surdimensionné avant préallocation, avec retour à l'idle sans conserver la grande banque.


Rendu et matériaux — correctifs0.0.29 :
- trader_bind_pose.cpp inclut directement le fichier de production vita_trader_model.cpp (ne pas le lier une deuxième fois). Avec model_stubs et xrGame en inclusion, argument = dossier original extrait. Chaque clip de la banque doit correspondre exactement à un calcul indépendant depuis le mesh d'origine, overlay tête compris.
- prepare_mobile_selection_fixture.py DOSSIER extrait select_mobile_view. mobile_vehicle.cpp se compile avec xrGame et ce dossier ; teste le camion original instancié de l'entrée chez Allegro sous pression du quota de feuillage, priorité/réouvertures/budgets. Projection/spatialisation simulées, logique de sélection réelle.
- zone_textures.cpp et vita_gl_texture.cpp : stubs GL/Vita hôtes existants requis ; dossier de données originales en argument avec cartes escape/garbage/agroprom et textures ston/ston_walls1_1.dds, veh/veh_kamaz_u_br.dds. Compare les mipmaps128/256 et les plafonds de qualité. Aucun média inclus.
- cinematic_player.cpp vérifie maintenant les dimensions recadrées du logoGSC (800x352 et chroma400x176). cinematic_queue.cpp vérifie aussi crop_bottom : rejet des tailles invalides, préservation des pixels et des capacités des plans.
Ne pas nommer un binaire de test memory dans un dossier ajouté avec -I : il masquerait l'en-tête standard C++.


Animations d'armes — ajout0.0.29 :
- weapon_motion.cpp : inclure xrGame, ASan/UBSan ; fractions de poses, durée native avec échantillonnage15Hz, sortie/visée0,25s, pause/reprise, inversion, changement de modèle/type, repli et reset, alternance grenade après gel du lancer.
- player_weapons.cpp couvre désormais aussi le couteau et les clips Draw/DrawEmpty des6modèles ; argument = meshes/weapons original extrait. Vérifie tous les indices de samples par rapport aux banques réelles, capacités exactes, variante PM vide, accessoires et régressions d'actions.
- weapon_bank_memory.cpp + vita_trader_model.cpp avec model_stubs et xrGame ; argument = meshes/weapons original. Allocation globale instrumentée uniquement pendant le parseur, plafond32Mio, capacités exactes et nettoyage des six banques. Les sources et données d'entrée restent hors mesure ; aucune prédiction automatique de la VRAM Vita.
- graphics.py compile le shader utilisé pour interpoler les HUD et vérifie le déplacement progressif par lecture des pixels.

Rangement/repos/sprint/échelle (0.0.29) :
- build/test-0.0.29-locomotion.sh : argument optionnel = racine des données originales extraites (par défaut build/review-assets). Quatre tests C++ puis shaders réels ; aucune ressource privée fournie.
- weapon_motion.cpp : pause, ADS/sprint avant holster, changements d’identité et raccords de boucles ; ASan/UBSan.
- player_weapons.cpp : six modèles, holster/sprint, bornes, accessoires et munitions.
- weapon_bank_memory.cpp : capacités exactes, libérations et budget32Mio. Sans ASan, car il remplace l’allocateur global.
- ladder_motion.cpp : avec vita_cform_ground.cpp, racine des ressources et dossier de slots ; CFORM original, 1809 échantillons, montée/descente18/30/60FPS simulés, pause/inversion/retour et véritable sauvegarde v9 au palier sûr.
- graphics.py : shader4poses avec deux paires de poses distinctes, contrôle des centroïdes par pixels. FPS et compilateur Vita à vérifier sur matériel.

Onglets du PDA (0.0.29) :
- build/test-0.0.29-pda.sh compile et exécute les trois tests ASan/UBSan sans données propriétaires.
- pda.cpp vérifie progression/contacts/mission Bes, informations verrouillées, statistiques, bornes de pagination et navigation/cadrage de carte.
- prepare_pda_fixture.py extrait les vraies méthodes de vita_trader_ui.cpp et vita_hud.cpp. pda_ui.cpp les contrôle avec allocateur graphique/police factices : sept onglets, limites dans le cadre, cache de quatre pages, absence d’upload/police pendant draw, échecs atomiques, changement de langue et nettoyage.
- pda_map.cpp vérifie proportions et zoom, clipping des marqueurs, restauration du scissor, carte absente ou invalide. La validation PGF/compilateurGL et les FPS exigent encore une Vita.

Marqueur du joueur PDA :
- pda_map.cpp contrôle aussi les deux sprites de position/orientation, leur taille36, les UVs de découpe exacte60x60 dans les régions alignées64x64, l’ordre après l’objectif, les quatre orientations, les replis et le recentrage.
- pda_marker_assets.cpp se compile avec vita_gl_texture.cpp et les stubsGL/horloge, puis prend la racine des ressources originales en argument. Il vérifie les vrais crops ui_common, leurs pixels visibles et le repli généré, ainsi que les libérations de textures. ASan/UBSan, aucune donnée propriétaire à publier.

Sortie de l’échelle (26 novembre) :
- ladder_motion.cpp couvre aussi la traction automatique avant la lèvre haute, le passage après relâchement, quatre directions de marche debout au nouveau palier, l’approche depuis la salle, les anciennes positions et le prompt orienté avec délai de réactivation.
- ladder_release.cpp se compile avec vita_cform_ground.cpp ; argument = racine des ressources originales. En le compilant contre l’ancien header, le relâchement près du haut produit la sortie2 attendue (encore attaché). Le header corrigé termine le passage et produit0. Ce scénario ne remplace pas une validation matérielle du signalement utilisateur.

## Campagne, mutants et PDA — 7 décembre 2026
Les tests expansion.cpp, expansion_ground.cpp, underground.cpp et creatures.cpp couvrent la migration v9→v10, le roundtrip du Bar, les documents de quête, le journal et les connaissances, les modèles/animations et rangs originaux, ainsi que l'occlusion et le calendrier des attaques. Les fixtures commerciales restent locales et ne sont pas distribuées.
Les lecteurs de sauvegarde 1–9 sont conservés ; l'enregistrement courant fait32644octets (format10). campaign_interaction compile les branches réelles de main.cpp et vérifie l'annulation/remise/reprise du Barman sans doubler la récompense. Les fixtures d'interface couvrent cinq cartes et25objets.
Rapports privés et guide d'essai : test-results/campaign-underground-pda. VPK0.0.29 / APP_VER01.36 ; essai Vita encore attendu.
