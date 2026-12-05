# Validation locale de CyMCPSDK 0.8.0 — 5 décembre 2026

Le snapshot correspond au tag public `v0.8.0`, commit
`ba03f643fd8173f9aae4e0b1b0e9c313300fe3a5`. Les **122 fichiers upstream**
présents dans la copie vendored sont identiques octet pour octet ; seul
`UPSTREAM.json` décrit les choix propres à l'application.

| Configuration | Code Mode ON | Code Mode OFF |
| --- | --- | --- |
| Application Windows x64, MSVC 19.40, Release, CTest parallèle 6 | 7/7 | 7/7 |
| Intégration portable Windows et contrats upstream, parallèle 6 | 7/7 | 6/6 |
| Intégration portable Linux x64, Ubuntu 24.04 WSL, GCC 13.3, parallèle 6 | 7/7 | 6/6 |
| Intégration portable Android ARM64, NDK 27.2, API 26, appareil ADB, parallèle | 7/7 | 6/6 |

Le build Windows ON active également CyInsight ; le build OFF n'utilise ni
QuickJS ni le runtime de trace. Les tests portables compilent les vrais fichiers
`Integration/Operations.cpp` et `Integration/ToolExposure.cpp`, sans DirectX.
Le projet applicatif conserve sa cible Windows/ReShade ; ces résultats ne
constituent pas un portage de son interface vers Linux ou Android.

## Découverte, catégories, grep et documentation

Les tests vérifient les 111 opérations et leurs descriptions, les comptes et
curseurs des catégories, les recherches limitées à une catégorie, les schémas,
les refus de politique, les annulations et les propriétaires des résultats.
Le grep paginé avec contexte ne réexécute pas la modification d'origine.
Les manifestes sont relus intégralement ; une expiration ne rejoue jamais l'appel.
Les ressources restent lisibles au tour suivant avec le même registre partagé.

Les documents sont absents du bootstrap. Un guide modifié après construction
est chargé à sa première lecture seulement, puis reste un snapshot immuable.
Les liens CyDoc/PDF sans ressource explicite indiquent `readable:false`.
Les tests upstream vérifient aussi les autres formats et les limites de l'index.

## Application réelle et fournisseurs

- **32 vérifications** HTTP/stdio sur le build ON, avec et sans activation du
  Code Mode : découverte, catégories, documentation, grep conservé et chaînes
  de deux API réelles. QuickJS applique un filtre puis relit l'état sur le thread UI.
- **16 vérifications** HTTP/stdio sur le binaire compilé OFF. Une demande explicite
  de Code Mode y échoue avec `Unsupported`, sans route de remplacement.
- **51 vérifications** des profils Free, Local controlled, Token only, Protected,
  migration, profil inconnu, désactivation, authentification `/v1` et permissions.
- **27 vérifications** d'automatisation avec le producteur synthétique : HLSL,
  captures, aperçu PNG, notes, profils, modifications, chat et annulation.
- Le fournisseur API de test vérifie les outils différés et l'option historique
  `deferred_tools=false`, qui conserve les 111 schémas complets.

Les tests utilisent des copies isolées et une API IA de boucle locale. Aucun
compte externe Codex/Claude ni jeu commercial n'a été sollicité. Les adaptateurs
utilisent les routes supportées du SDK : outils dynamiques pour Codex app-server,
MCP natif temporaire et authentifié pour Claude. Leurs contrats upstream sont
conservés ; cela ne remplace pas un essai d'inférence avec un compte réel.

## CyInsight, documentation et secrets

La dépendance CyInsightLib est la révision publiée 0.1.1
`bc844721f2c1be0d037cc506be4f7d0d921329a4`, vérifiée sans changement local.
Une capture de l'hôte contient **2 535 événements, 18 sites et 4 threads**, avec
une fin complète et sans perte. Les portées du SDK et de l'application partagent
la même session. Les marqueurs d'arguments, de scripts, de liens et de résultats
sont absents de la capture. Le tampon borné est de 4 096 événements par thread.

Le manuel bilingue généré passe **13 tests de livraison/notices** et la vérification
de **98 pages, 1 048 liens internes, 26 références de ressources et 40 diagrammes**.
Les licences MIT de QuickJS-NG et de CyInsightLib sont incluses dans les notices
réellement collectées par le packaging. `git diff --check` passe.

Gitleaks ne détecte aucun secret dans les sources, avec les exclusions préexistantes,
ni dans les **42 commits** de l'historique. Aucun nouvel ignore n'a été ajouté.

## Conditions de vérification

Le bac à sable Windows refusait les chemins temporaires d'un test Core ; le même
binaire a passé ses 4 119 assertions hors du bac à sable. Les suites finales complètes
ont donc été exécutées dans ce contexte. L'attente de l'écriture asynchrone du test
shader a été portée de deux à dix secondes pour supporter la charge parallèle,
en conservant toutes les vérifications de contenu. Les vérifications GUI qui
possèdent le pipe applicatif fixe sont exécutées séquentiellement.

Les commandes et options de configuration sont dans [CyMCPSDK.md](CyMCPSDK.md).
Le scénario reproductible de l'application est [test_sdk080_live.py](../Tests/test_sdk080_live.py).
