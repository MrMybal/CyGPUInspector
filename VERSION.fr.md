# CyGPUInspector 0.5.3

[English](VERSION.md) · [README](README.fr.md) · [Release](https://github.com/MrMybal/CyGPUInspector/releases/tag/v0.5.3)

**Alpha — expérimental · Windows x64 · 28 novembre 2026.**

## Distributions

- [Installateur Windows hors ligne](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/CyGPUInspector-0.5.3-win-x64-setup.exe).
- [ZIP portable autonome complet](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/CyGPUInspector-0.5.3-win-x64-portable.zip).
- [Manuel anglais/français hors ligne](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/CyGPUInspector-Documentation-0.5.3.zip).
- [Empreintes SHA-256](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.3/SHA256SUMS.txt).

## Changements

Correction du paquetage du 29 novembre 2026 : le dossier d’installation proposé est `CyGPUInspector`, sous le même parent personnel Programs, avec choix d’un autre dossier. Les binaires applicatifs et la version restent en 0.5.3. Les installations existantes conservent leur emplacement enregistré ; le guide Installation décrit la désinstallation/réinstallation facultative avec conservation des données.

CyInstaller 0.1.0 à `410d520` assure installation et mise à jour des deux distributions. Aide > Rechercher des mises à jour et Aide > Ouvrir la fenêtre de mise à jour utilisent le moteur du dossier `_cyinstall/` de cette copie. Le portable conserve la disposition App/Addons/TestWithoutAGame/Unreal, reste autonome après déplacement du dossier entier et préserve réglages, base, profils, captures, images, mods, sauvegardes d’automatisation et historique facultatif sous App/.

Les mises à jour utilisent `signing.mode: github` : dépôt public configuré, HTTPS et contrôles d’intégrité SHA-256. Aucune signature Ed25519 de release ni signature Authenticode n’est fournie. Enregistrez le travail avant d’accepter une mise à jour. L’application ferme normalement, redémarre avec `--cy-updated-from` si demandé, confirme son bon démarrage et prend en charge le retour arrière d’une version proposé par le moteur.

La release inclut aussi la correction de connexion/reconnexion IPC, CyMCPSDK 0.7.5 (`35d2d4f`), CyUI 1.3.0 (`1e9ed1f`) et CyDoc 0.2.0 (`9837f81`). Le manuel bilingue conserve ses 49 sujets par langue et ses adresses, avec parcours guidés, dépannage clarifié et schémas/graphes accessibles. La release 0.5.3 initiale a compilé l’application native, le compagnon et les add-ons, en réutilisant les wrappers Unreal existants ; la correction du paquetage réutilise tous ces binaires compilés.

## Mettre à jour

Depuis la 0.5.1 ou une version antérieure, extrayez le nouveau portable dans un répertoire distinct et copiez seulement réglages/données de l’ancien App/ avec une sauvegarde. Ne recopiez ni anciens binaires ni état d’updater. Une installation locale expérimentale Ed25519 0.5.2 ne peut adopter GitHub par mise à jour ordinaire : utilisez une installation neuve distincte et la migration par copie décrite dans [le guide d’intégration](Docs/CyInstaller.md). Gardez l’original jusqu’à validation de la nouvelle copie. Les emplacements de configuration/données gérés restent inchangés.

## Limites et aide

Windows x64 et parcours D3D11/12 compatibles uniquement ; aucune compilation de l’application pour Linux, Vulkan ou OpenGL. Pas de replay, historique de pixel, exécution pas à pas de shader ou récupération du HLSL original. ReShade doit être accepté par le jeu. Temps, passes reconstruites et interprétations IA dépendent des observations disponibles. Les mises à jour en ligne demandent l’accès aux assets publics ; lecture et analyse hors ligne n’en dépendent pas.

Voir [le dépannage](https://mrmybal.github.io/CyGPUInspector/manual/Documentation.html#/fr/troubleshooting), [les limites complètes](https://mrmybal.github.io/CyGPUInspector/manual/Documentation.html#/fr/ref-limitations) et [le suivi des problèmes](https://github.com/MrMybal/CyGPUInspector/issues). GitHub Pages reste un déploiement manuel distinct ; utilisez le lecteur courant fourni ou téléchargeable.
