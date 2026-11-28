---
id: welcome
title: Commencer ici
description: Commencer une inspection et trouver le guide adapté à votre tâche.
section: Guide utilisateur / Premiers pas
previous:
next: installation
order: 0
sourceRevision: 92dcff5eaa10
---

# Commencer ici {#start-here}

CyGPUInspector inspecte les frames GPU en direct ou sauvegardées, les shaders, ressources et mesures de temps. ReShade est l’agent de capture dans un jeu compatible ; le standalone effectue l’analyse à l’extérieur. L’application Windows x64 couvre les parcours Direct3D 11/12 implémentés. Vulkan et OpenGL ne sont pas encore pris en charge par ce produit.

## Votre première analyse {#your-first-task}
Commencez par [la démonstration sans jeu](doc:installation#try-without-a-game), puis suivez **Suivant** : espace de travail, choix de capture, mesures, dépendances, ressources et frames sauvegardées. Le but est d’expliquer une passe et de rouvrir ses données, sans jeu ni compte de fournisseur.

Choisissez un autre parcours si vous connaissez déjà votre objectif :

| Votre objectif | Commencer par | Poursuivre avec |
| --- | --- | --- |
| Inspecter une frame | [Installer et essayer la démo](doc:installation) | [Mesures](doc:timeline), [dépendances](doc:graph), [ressources](doc:resources) |
| Modifier un shader | [Chercher et décompiler](doc:shaders) | [Compiler et restaurer](doc:hlsl), puis [profils](doc:profiles) et [mods](doc:mods) |
| Interroger un assistant ou automatiser | [Assistant intégré](doc:ai) | [MCP externe](doc:mcp) et [opérations de l’application](doc:automation) |
| Capturer un viewport Unreal | [Plugin Unreal](doc:unreal) | [Choisir une capture](doc:capture) |
| Résoudre un problème | [Dépannage](doc:troubleshooting) | La vérification et la solution correspondant au symptôme |

Pour un vrai jeu, ReShade charge l’add-on de capture ; le standalone se connecte à ce producteur. Le [schéma des échanges](doc:welcome#figure-1) précise le rôle des composants.

## Utiliser ce guide {#how-to-use-this-guide}
F1 ouvre l’aide de la vue active de l’application ; Aide > Guide utilisateur ouvre cet accueil. Le lecteur CyDoc 0.2.0 fourni s’ouvre dans votre navigateur par une URL de fichier locale. Sélectionnez Français dans son en-tête pour changer la langue du manuel indépendamment des préférences de l’application.

L’arborescence et le fil d’Ariane situent la page. **Précédent/Suivant** suit son parcours de lecture, indépendamment de l’arbre. La recherche ou Ctrl+K retrouve textes, code et noms d’API ; un résultat peut ouvrir directement la section correspondante. Effacez les filtres de contenu/langage si la recherche paraît trop restreinte. Le **mode lecture** masque la navigation sur grand écran ; sur petit écran, dépliez le sommaire au-dessus de l’article.

**Mon espace** regroupe favoris et notes. Positions de lecture et données personnelles utilisent le stockage local du navigateur lorsqu’il est disponible ; exportez les notes avant de fermer si ce stockage est indisponible. Les images proposent zoom et annotations. Les schémas offrent un agrandissement et une alternative textuelle ; l’exemple de graphe de trame possède aussi une vue textuelle avec recherche. L’agrandissement reste dans la fenêtre du lecteur et Échap le ferme. Les commandes tactiles restent accessibles.

## Interpréter les données {#understand-the-evidence}
Les captures sont des rendus réels de l’application avec des données synthétiques. Les noms de passes peuvent être dérivés ou donnés par l’utilisateur, le HLSL est reconstruit et les mesures ont leurs limites. Aucune capture ne rejoue la frame. Consultez [les limites et le dépannage](doc:troubleshooting) avant de conclure.

Le Guide utilisateur décrit les manipulations ; Référence technique contient les documents complets d’architecture, de protocole et de fonctions. L’aide est locale. Les liens Web ne sont suivis que par un clic volontaire et peuvent nécessiter un accès Internet.


## Illustrations {#illustrations}

### Inspection d’une frame {#figure-0}

Rendu réel de l’application avec les données synthétiques de démonstration. Sélectionnez une passe, un shader ou un événement pour relier les vues.

```image
{"id":"figure-0","src":"assets/media/overview-fr.png","alt":"Inspection d’une frame","controls":"minimal"}
```

### Circulation des données {#figure-1}

ReShade charge l’observateur. Le standalone possède l’analyse, les fichiers et les décisions d’autorisation.

```diagram
{"type":"flow","title":"Circulation des données","nodes":[{"id":"game","label":"Jeu + ReShade","x":0,"y":0,"width":280},{"id":"transport","label":"Mémoire partagée / pipes","x":300,"y":0,"width":280},{"id":"app","label":"Analyse standalone","x":600,"y":0,"width":280},{"id":"files","label":"Captures / profils / mods","x":600,"y":160,"width":280},{"id":"ai","label":"Fournisseur IA / agent MCP","x":300,"y":160,"width":280}],"edges":[{"from":"game","to":"transport","label":"observations"},{"from":"transport","to":"app","label":"inspection"},{"from":"app","to":"files","label":"sauvegarde"},{"from":"ai","to":"app","label":"outils autorisés"}],"description":"ReShade observe le jeu. Mémoire partagée et pipes transmettent les relevés au standalone, qui sauvegarde les analyses et contrôle les demandes des assistants."}
```
