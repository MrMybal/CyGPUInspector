---
id: installation
title: Installation et première connexion
description: Choisir une installation ou un portable, essayer la démo et connecter un jeu pris en charge.
section: Guide utilisateur / Premiers pas
previous: welcome
next: navigation
order: 1
parent: welcome
sourceRevision: 757c2ffd5208
---

# Installation et première connexion {#installation-and-first-connection}

## Installateur Windows {#windows-installer}

Lancez le setup hors ligne Windows x64. Il propose un dossier nommé `CyGPUInspector` dans votre répertoire personnel Programs. Choisissez un autre dossier accessible en écriture dans l’installateur si nécessaire ; un emplacement protégé demande les permissions appropriées. Program Files n’est pas imposé. L’application et l’entrée de désinstallation portent toutes deux le nom `CyGPUInspector`.

Une première installation refuse une destination non vide. Sauvegardez ses données et suivez la procédure vérifiée de désinstallation/migration de l’ancienne installation avant de relancer le setup. Ne remplacez pas un dossier non identifié et n’ajoutez pas de suffixe d’installateur pour contourner ce refus.

### Installations existantes {#existing-installations}

La version 0.5.4 est une nouvelle mise à jour applicative avec des binaires natifs recompilés, proposée aux installations 0.5.3 compatibles. Le précédent correctif de paquetage 0.5.3 conservait la même version applicative. Une installation en mode GitHub existante, y compris sous l’ancien défaut `CyGPUInspector-Managed`, continue d’y fonctionner. Réparation et mise à jour utilisent son emplacement enregistré ; changer le défaut ne la déplace pas. Ne renommez pas son dossier et ne modifiez pas ses reçus ou son registre. Un repaquetage de même version n’est pas proposé comme une nouvelle version applicative.

Revenir au dossier normal est facultatif. Pour le faire en conservant les données :

1. Fermez l’application après avoir enregistré votre travail. Sauvegardez indépendamment, hors des deux dossiers d’installation, `%APPDATA%/Cyberalien/CyGPUInspector`, `%LOCALAPPDATA%/CyGPUInspector` et les projets externes éventuels.
2. Depuis l’ancienne installation, lancez son propre `_cyinstall/cyinstall.exe uninstall --clean --keep config,data --yes`. Le désinstalleur pris en charge conserve ainsi configuration et données.
3. Vérifiez que la destination voulue est disponible, puis lancez le setup corrigé. Il reprend la même identité applicative, le périmètre personnel, la confiance GitHub et les emplacements de données existants. Contrôlez vos réglages et fichiers avant de retirer la sauvegarde.

Si l’installation utilise une autre politique de confiance, suivez la transition décrite dans [Mettre à jour](doc:installation#updating-safely), sans remplacer son état de confiance.

## Paquet portable {#portable-package}
Extrayez toute l’archive Windows x64 dans un dossier accessible en écriture. Gardez ensemble App, Addons, TestWithoutAGame, Unreal et les notices. Lancez App/CyGPUInspectorApp.exe. Conservez App/Documentation à côté de l’exécutable : ce dossier contient le guide, ses deux langues et toutes les illustrations. La lecture utilise un navigateur moderne, sans serveur Web, runtime embarqué, Node.js ni compte en ligne.

## Essayer sans jeu {#try-without-a-game}
**Objectif :** se connecter à une frame synthétique, inspecter une passe, puis la sauvegarder pour une analyse hors ligne. **Prérequis :** le paquet portable Windows x64 complet dans un dossier accessible en écriture, sans autre démonstration en cours. Aucun jeu, installation de ReShade ou fournisseur IA n’est nécessaire.

```steps
{"items":[{"title":"Lancer la démonstration","body":"Exécutez `TestWithoutAGame/Demo.cmd` depuis le paquet extrait.","result":"Un producteur synthétique démarre et l’application se connecte à `FakeGame.exe`. Des frames apparaissent dans la timeline.","troubleshooting":"Si aucune frame n’apparaît, consultez [Aucune session](doc:troubleshooting#no-session). Le standalone seul ne produit pas de frames."},{"title":"Inspecter une passe","body":"Ouvrez la timeline et sélectionnez une passe. Suivez cette sélection dans Détails, Shaders et Événements de frame ; utilisez [le guide de l’espace de travail](doc:navigation) pour retrouver un panneau masqué.","result":"Les panneaux affichent les identifiants de la passe et ses commandes ou shaders associés. Les données sont synthétiques ; elles ne mesurent pas les performances d’un vrai jeu.","troubleshooting":"Vérifiez l’état de la session et [les conseils sur les mesures](doc:troubleshooting#no-timings-or-missing-events) si les temps manquent."},{"title":"Sauvegarder et rouvrir","body":"Utilisez Fichier > Enregistrer la frame sur disque. Ouvrez l’entrée sauvegardée dans Captures et suivez [le guide hors ligne](doc:offline#reopen-offline).","result":"L’état indique une capture hors ligne. La frame et les shaders utilisés restent consultables ; aperçu de texture en direct et remplacement sont indisponibles."},{"title":"Terminer","body":"Fermez l’application et la console du producteur de démonstration.","result":"Les deux programmes s’arrêtent. La capture sauvegardée reste dans le répertoire de captures de l’application."}]}
```

`TestWithoutAGame/RunTests.cmd` exécute les suites de diagnostic natives incluses ; il ne valide pas la compatibilité avec un vrai jeu.

## Connecter un vrai jeu {#connect-a-real-game}
1. Installez la version de ReShade avec prise en charge complète des add-ons, selon la procédure normale compatible avec le jeu.
2. Placez Addons/CyGPUInspectorRS.addon64 à côté de l’installation ReShade du jeu, dans son emplacement de recherche des add-ons.
3. Démarrez le jeu et vérifiez dans ReShade que l’add-on est chargé. C’est ReShade qui le charge.
4. Ouvrez le standalone, actualisez Connexions avec F5 et choisissez Connecter sur le processus/périphérique voulu.
5. Choisissez un [niveau de suivi](doc:capture), puis attendez les frames complètes et les mesures différées.

Plusieurs sessions peuvent apparaître. Vérifiez l’exécutable, le PID, l’API et l’adaptateur plutôt que la position dans la liste. Une session arrêtée peut conserver sa dernière frame à l’écran ; regardez la barre d’état avant d’attendre une action en direct.

## Mettre à jour {#updating-safely}

Pour une installation ou un portable autonome, utilisez **Aide > Rechercher des mises à jour** ou **Aide > Ouvrir la fenêtre de mise à jour**. Le moteur local `_cyinstall/` choisit et vérifie la release. L’ouverture de la fenêtre laisse l’application fonctionner ; accepter une mise à jour demande sa fermeture normale. Enregistrez votre travail et exportez ou effacez les modifications actives si la fermeture est refusée. CyInstaller relance l’application mise à jour si demandé et conserve une version précédente pour le retour arrière. La confirmation du démarrage suit une initialisation réussie.

Le ZIP portable conserve la disposition du paquet : `App/`, `Addons/`, `TestWithoutAGame/`, `Unreal/` et notices. Gardez `_cyinstall/` et `CyInstallerUpdate.exe` à sa racine. Déplacez le répertoire entier, application fermée. Réglages/disposition et Database, Games, Captures, Images, Mods, Automation et AssistantHistory facultatif restent sous `App/` ; mises à jour et retours arrière préservent ces emplacements individuels sans rendre immuable tout le dossier des exécutables. Deux copies extraites et une installation gérée possèdent chacune leur propre état de mise à jour.

Le mode de vérification GitHub utilise le dépôt public configuré, HTTPS et SHA-256 ; il ne fournit ni signature Ed25519 ni signature Authenticode. Un payload modifié est refusé. Les recherches en ligne nécessitent Internet ; une erreur ne signifie pas que le logiciel est à jour. Utilisez le setup hors ligne ou un ZIP portable complet vérifié si l’accès en ligne est indisponible.

Depuis une archive portable 0.5.1 ou antérieure, extrayez d’abord la nouvelle archive dans un répertoire distinct. Sauvegardez et recopiez seulement les deux fichiers de réglages/disposition et les répertoires de données de l’ancien `App/` ; conservez la source jusqu’à validation de la nouvelle copie. Ne remplacez ni le nouveau moteur ni les binaires. Une installation locale expérimentale Ed25519 ne peut passer au mode GitHub par mise à jour ordinaire : installez dans un dossier neuf distinct et copiez les données avec sauvegarde. Les chemins de configuration/données des installations gérées restent inchangés.

Pour Unreal, consultez [le guide du plugin](doc:unreal).

## Illustrations {#illustrations}

### Circulation des données {#figure-0}

ReShade charge l’observateur. Le standalone possède l’analyse, les fichiers et les décisions d’autorisation.

```diagram
{"type":"flow","title":"Circulation des données","nodes":[{"id":"game","label":"Jeu + ReShade","x":0,"y":0,"width":280},{"id":"transport","label":"Mémoire partagée / pipes","x":300,"y":0,"width":280},{"id":"app","label":"Analyse standalone","x":600,"y":0,"width":280},{"id":"files","label":"Captures / profils / mods","x":600,"y":160,"width":280},{"id":"ai","label":"Fournisseur IA / agent MCP","x":300,"y":160,"width":280}],"edges":[{"from":"game","to":"transport","label":"observations"},{"from":"transport","to":"app","label":"inspection"},{"from":"app","to":"files","label":"sauvegarde"},{"from":"ai","to":"app","label":"outils autorisés"}],"description":"ReShade observe le jeu. Mémoire partagée et pipes transmettent les relevés au standalone, qui sauvegarde les analyses et contrôle les demandes des assistants."}
```
