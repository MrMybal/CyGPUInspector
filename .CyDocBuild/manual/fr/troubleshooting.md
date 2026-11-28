---
id: troubleshooting
title: Dépannage et limites connues
description: Résoudre les problèmes de connexion, timing, aperçu, compilation et aide.
section: Aide
previous: welcome
next:
order: 15
sourceRevision: 97ce5d99bec7
---

# Dépannage et limites connues {#troubleshooting-and-known-limits}

## Aucune session {#no-session}
**Vérifier :** le processus est-il en 64 bits, sur un parcours D3D11/12 compatible, avec CyGPUInspectorRS réellement chargé par ReShade avec tous les add-ons ? Le standalone seul n’est pas un producteur.

**Corriger :** consultez `ReShade.log`, corrigez l’emplacement de l’add-on et actualisez Connexions avec F5. Essayez [la démonstration sans jeu](doc:installation#try-without-a-game) pour isoler un problème de chargement dans le jeu.

**Résultat attendu :** le bon processus/périphérique apparaît, la connexion réussit et le compteur de frames avance. Si la démo fonctionne mais pas le jeu, vérifiez la compatibilité de ce jeu avec ReShade.

## Temps absents ou événements perdus {#no-timings-or-missing-events}
**Vérifier :** lisez le niveau de suivi, l’unité de la timeline, les pertes d’événements et la capacité des timestamps dans État. Des barres en nombres de commandes ne sont pas des millisecondes ; les mesures arrivent avec un délai.

**Corriger :** choisissez Pass Timing ou un ciblage adapté, attendez des frames complètes et réduisez le périmètre observé si les compteurs indiquent des pertes. Consultez [les mesures GPU](doc:timeline#interpret-intervals).

**Résultat attendu :** les intervalles valides ont une fréquence connue et des marques temporelles. Les valeurs inconnues restent inconnues. Les tampons perdent des données plutôt que de bloquer le jeu ; des dépendances déduites d’événements partiels restent incomplètes.

## Aperçu noir ou indisponible {#black-unavailable-preview}
**Vérifier :** confirmez une session en direct, une ressource sélectionnée encore existante, le même adaptateur GPU et un format/état compatible. Une frame hors ligne ordinaire ne contient pas de pixels.

**Corriger :** revenez au direct, essayez une texture compatible et ajustez canal, plage et profondeur/reverse-Z. Pour conserver les pixels, utilisez [l’export profond des buffers](doc:resources#save-the-right-representation).

**Résultat attendu :** une texture compatible s’affiche en direct ou le PNG/DDS exporté s’ouvre séparément. L’échec d’un buffer n’invalide pas tous les autres fichiers ; consultez son état individuel.

## Compilation ou remplacement refusé {#compilation-or-replacement-refused}
**Vérifier :** lisez le premier diagnostic de compilation et les différences de compatibilité. Contrôlez point d’entrée, étage/profil, signatures de ressources et disponibilité des compilateurs dans Outils.

**Corriger :** résolvez l’incompatibilité indiquée et gardez ensemble les deux DLL DXC fournies pour SM6/signature DXIL. [Compilez d’abord](doc:hlsl#compile-first), puis appliquez explicitement dans une session en direct.

**Résultat attendu :** la compilation réussit, le remplacement est accepté et la scène voulue est vérifiée dans le jeu. Restaurer annule un remplacement appliqué ; Annuler dans l’éditeur ne change que le texte source.

## IA / MCP indisponible {#ai-mcp-unavailable}
**Vérifier :** distinguez [l’assistant intégré](doc:ai#connect-a-provider) du [MCP externe](doc:mcp). Vérifiez connexion CLI ou URL/modèle API et démarrage du service API local choisi. Les clés API ne durent qu’une session.

**Corriger :** pour MCP, démarrez le standalone, libérez l’unique connexion du proxy et consultez le niveau d’autorisation et les refus de l’hôte. Pour un travail de shader en attente, interrogez son état plus tard au lieu de lancer des demandes concurrentes.

**Résultat attendu :** le contrôle de connexion aboutit ou le client externe liste les outils de l’hôte. Demandez ensuite une inspection en lecture seule. Le contrôle de connexion ne prouve pas à lui seul qu’une génération fonctionne.

## Aide absente ou partiellement traduite {#help-missing-or-partly-translated}
**Vérifier :** confirmez la présence de `Documentation/Documentation.html` et du dossier `DocData/` complet à côté de l’exécutable. Si la recherche ne trouve rien, effacez ses filtres de contenu/langage.

**Corriger :** restaurez tout le dossier Documentation de la même version, puis ouvrez le HTML directement dans un navigateur moderne. Sélectionnez English ou Français dans le lecteur, indépendamment de la langue de l’application. Une image absente laisse l’article lisible.

**Résultat attendu :** page, illustrations et liens internes s’ouvrent localement dans chacune des deux éditions complètes. Le dossier de travail ne compte pas. Si F1 échoue mais que l’ouverture directe fonctionne, les fichiers sont lisibles et le problème concerne le lancement du navigateur.

## Limites fondamentales {#fundamental-limits}
Pas de replay, historique de pixel, exécution pas à pas de shader ni récupération du HLSL original. Les noms de passes sont déduits/donnés ; descripteurs et temps multi-listes ont des limites explicites. Historiques et tailles de captures sont bornés volontairement. Consultez [la référence des limites](doc:ref-limitations) avant de conclure à un dysfonctionnement.


## Illustrations {#illustrations}

### Choisir la bonne capture {#figure-0}

Observation en direct, sauvegarde d’une frame et export profond des buffers répondent à des besoins différents ; aucun ne rejoue la frame.

```diagram
{"type":"flow","title":"Choisir la bonne capture","nodes":[{"id":"live","label":"Historique en direct","x":0,"y":0,"width":280},{"id":"saved","label":"Une frame sauvegardée","x":300,"y":0,"width":280},{"id":"deep","label":"État profond des commandes","x":600,"y":0,"width":280},{"id":"bounded","label":"Observations bornées","x":0,"y":160,"width":280},{"id":"offline","label":"Hors ligne, sans pixels vivants","x":300,"y":160,"width":280},{"id":"export","label":"Export PNG / DDS séparé","x":600,"y":160,"width":280}],"edges":[{"from":"live","to":"bounded"},{"from":"saved","to":"offline"},{"from":"deep","to":"export"}],"description":"Choisissez le direct pour les observations récentes, une frame sauvegardée pour l’analyse hors ligne ou une capture profonde pour l’état des commandes et les pixels exportés séparément."}
```

### Deux contrôles d’autorisation indépendants {#figure-1}

Les modes de l’assistant intégré et les profils d’accès MCP externes sont indépendants. Les profils MCP contrôlés utilisent aussi un niveau d’autorisation côté hôte. Le standalone contrôle les deux parcours.

```diagram
{"type":"flow","title":"Deux contrôles d’autorisation indépendants","nodes":[{"id":"assistant","label":"Assistant : Auto / Demander / Tout","x":0,"y":0,"width":280},{"id":"host","label":"Contrôles dans le standalone","x":320,"y":0,"width":280},{"id":"mcp","label":"Profil d’accès MCP","x":640,"y":0,"width":280},{"id":"provider","label":"Fournisseur CLI / API","x":0,"y":160,"width":280},{"id":"actions","label":"Actions jeu / fichiers autorisées","x":320,"y":160,"width":280}],"edges":[{"from":"assistant","to":"host"},{"from":"mcp","to":"host"},{"from":"assistant","to":"provider"},{"from":"host","to":"actions"}],"description":"Modes de l’assistant et profils d’accès MCP sont indépendants. Les profils MCP contrôlés utilisent aussi un niveau d’autorisation. Le standalone contrôle les deux parcours."}
```
