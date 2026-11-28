---
id: ref-cygpuinspector-architecture
title: Architecture du système
description: Détails techniques : Comprendre les composants et retrouver réglages, captures et travail enregistré.
section: Référence technique
previous: architecture
next:
order: 21
parent: architecture
sourceRevision: 27f4b81e7f72
---

# CyGPUInspector — Architecture {#cygpuinspector-architecture}

Cette vue d’ensemble présente les composants de capture et d’analyse. Les références par fonction précisent les contrats et limites actuels : [captures](doc:ref-capturemodes), [IPC](doc:ref-ipc), [partage GPU](doc:ref-gpusharing), [MCP](doc:ref-mcp) et [limites](doc:ref-limitations).

Le projet utilise **GNU AGPL v3 ou ultérieure** ; les composants tiers conservent leurs licences et notices. Consultez [les licences](doc:licenses).

---

## 1. Vue d'ensemble {#1-overview}

```
PROCESSUS DU JEU                                   PROCESSUS STANDALONE
─────────────────────────────────────              ─────────────────────────────────────
Game (D3D11 / D3D12)
   ↓  appels API
ReShade 6.8 (build add-on, API 20)
   ↓  événements reshade::api
CyGPUInspectorRS.addon64                           CyGPUInspectorApp.exe
 ├── ShaderTracker    bytecode → signature          ├── Session / Connection manager
 ├── ResourceTracker  ressources + accès            ├── Frame model (events, shaders, res.)
 ├── FrameRecorder    flux d'événements             ├── Frame graph builder
 ├── GpuTimer         query heaps timestamp         ├── Resource preview (D3D11 + ImGui)
 ├── RuntimeControl   disable / highlight / replace ├── Shader disassembly + decompile
 ├── PreviewBridge    copie → texture partagée      ├── Search engine
 └── Overlay          mini panneau ReShade          ├── Database (JSON + blobs)
                                                    └── Serveur de contrôle (pipe local)
        │                                                        ▲
        │  ① métadonnées : ring buffer en mémoire partagée       │  ③ JSON-RPC stdio
        │  ② contrôle    : named pipe (requête/réponse)          │
        │  ④ pixels      : textures GPU partagées (handles)      │
        └────────────────────────────────────────────────────────┘
                                                    CyGPUInspectorMCP.exe (proxy MCP)
```

Quatre canaux distincts, pour quatre besoins qui n'ont pas les mêmes contraintes :

| # | Canal | Transport | Sens | Contrainte |
|---|---|---|---|---|
| ① | Événements de frame | ring buffer SPSC en mémoire partagée | RS → App | jamais bloquant côté jeu |
| ② | Commandes / requêtes | named pipe en mode message | App → RS (+ réponse) | fiable, ordonné, rare |
| ③ | MCP | JSON-RPC sur stdio, relayé par named pipe | Agent IA → App | hors chemin critique |
| ④ | Pixels | textures D3D partagées + fence | RS → App | zéro readback CPU |

---

## 2. Découpage en composants {#2-components}

| Composant | Nature | Contenu |
|---|---|---|
| `CyGPUInspectorCore` | bibliothèque statique C++17, sans dépendance | protocole IPC, structures partagées, SHA-256, ring buffer, annuaire de sessions, utilitaires de format |
| `CyGPUInspectorRS` | `.addon64` chargé par ReShade | tracking, capture, contrôle runtime, overlay minimal |
| `CyGPUInspectorApp` | exe Win32 + D3D11 + Dear ImGui | toute l'analyse, la visualisation, l'édition |
| `CyGPUInspectorDecompiler` | bibliothèque statique | désassemblage, backends de décompilation, validation |
| `CyGPUInspectorDatabase` | bibliothèque statique | JSON + magasin de blobs, profils de jeu, cache |
| `CyGPUInspectorMCP` | petit exe stdio | serveur MCP, proxy vers l'App |
| `CyGPUInjector` | add-on ReShade | applique un mod exporté : remplace des shaders, supprime des draws. Aucun IPC, aucune analyse |
| `ThirdParty` | — | reshade (BSD-3), imgui (MIT), CyUI modules + bundled CodeEditor (MIT), 3Dmigoto decompiler (GPL-3), dxil-spirv (MIT), SPIRV-Cross (Apache-2.0) |

Règle structurante : **l'add-on ne fait qu'observer, transmettre et exécuter des ordres.**
Il ne contient ni base de données, ni décompilateur, ni analyse, ni interface complexe.

---

## 3. CyGPUInspectorRS — l'agent dans le jeu {#3-cygpuinspectorrs-the-agent-inside-the-game}

### 3.1 État par device {#3-1-per-device-state}

Attaché via `device->set_private_data<DeviceContext>()` :

```
DeviceContext
├── api, adapter, capacités (shared_resource, shared_fence, timestamp queries)
├── ShaderTracker      signature → ShaderRecord ; pipeline handle → [signatures]
├── ResourceTracker    resource handle → ResourceRecord ; view handle → resource handle
├── FrameRecorder      événements de la frame en cours + compteurs
├── GpuTimer           query heaps timestamp, résultats décalés de N frames
├── RuntimeControl     ensembles « disabled », « highlighted », remplacements actifs
├── PreviewBridge      requêtes de preview → textures partagées
└── IpcServer          ring buffer + named pipe
```

Par command list (`set_private_data<CommandListState>`) : bindings courants (RT, DSV, pipeline
par étage, index/vertex buffers, descripteurs si capture active) et un tampon local
d'événements. **Aucun verrou** : une command list n'est enregistrée que par un thread à la fois.
Le tampon est fusionné dans le `FrameRecorder` sur `execute_command_list` (D3D12, contextes
différés) ou sur `present` (contexte immédiat D3D11).

### 3.2 Niveaux d'activité {#3-2-activity-levels}

Le coût de l'outil est piloté par un niveau global, changeable à chaud depuis l'App :

| Niveau | Événements enregistrés | Coût visé |
|---|---|---|
| `Idle` | `init/destroy_*` uniquement | quasi nul |
| `Tracking` (défaut) | + `create/init_pipeline`, `bind_pipeline`, RT/DSV, draw, dispatch, clear, copy | < 2 % CPU |
| `PassTiming` | + timestamps par passe détectée | < 5 % |
| `Capture` (une frame) | + descripteurs, viewports, états, buffers, constantes | pic accepté sur 1 frame |
| `FullDrawTiming` | + timestamp autour de chaque draw | mode diagnostic, explicitement activé |

L'enregistrement/désenregistrement des callbacks ReShade est effectif : passer en `Idle` retire
réellement les callbacks coûteux (`reshade::unregister_event`).

### 3.3 Signature de shader {#3-3-shader-signature}

À `create_pipeline` / `init_pipeline`, pour chaque sous-objet de type shader :

```
signature      = SHA-256( bytecode complet, champ checksum du conteneur DXBC mis à zéro )
semantic_hash  = SHA-256( parties de code uniquement : SHEX/SHDR pour DXBC, DXIL pour SM6 )
```

* `signature` identifie l'octet près : c'est la clé de la base et des remplacements.
* `semantic_hash` regroupe les variantes qui ne diffèrent que par des parties de debug ou des
  métadonnées : c'est la clé utilisée pour « j'ai déjà vu ce shader dans une autre build ».

Le bytecode est copié **dans le callback** (le pointeur n'est pas valide après) puis envoyé une
seule fois à l'App, qui le persiste. Les frames suivantes ne transportent que la signature.

### 3.4 Flux d'une frame {#3-4-the-flow-of-a-frame}

1. `bind_pipeline` → la command list mémorise la signature par étage (lookup O(1)).
2. `bind_render_targets_and_depth_stencil` / `begin_render_pass` → RT/DSV courants.
3. `draw*` / `dispatch*` → un `DrawEvent` compact (indices vers les tables, pas de chaînes) est
   poussé dans le tampon local ; si `RuntimeControl` marque le shader comme désactivé, le
   callback retourne `true` (commande supprimée).
4. `copy_*` / `clear_*` / `resolve_*` / `barrier` → événements de lecture/écriture de ressources.
5. `present` → fusion des tampons, clôture de la frame, envoi du bloc d'événements dans le ring,
   lecture des résultats de timestamps de la frame N-3, traitement des commandes reçues.

Les événements sont des structures POD de taille fixe (voir `Protocol.hpp`). Une frame typique
de 5 000 draws produit ~400 Ko : le ring de 64 Mo absorbe plus de 100 frames de retard.

### 3.5 Règle de non-blocage {#3-5-the-non-blocking-rule}

Si le ring est plein, l'add-on **abandonne** les événements de la frame et incrémente un
compteur `dropped_frames` transmis dans l'en-tête de la frame suivante. Il ne bloque jamais, ne
réalloue jamais dans le chemin chaud, et n'attend jamais l'App. Les données non rejouables
(bytecode d'un nouveau shader) sont mises dans une file de renvoi et retentées à la frame
suivante.

---

## 4. IPC — détails {#4-ipc-details}

### 4.1 Annuaire des sessions {#4-1-session-directory}

Un file mapping nommé `Local\CyGPUInspector.Sessions.v1` (créé par le premier arrivé) contient
un en-tête + 32 slots :

```
SessionSlot { pid, api, process_name[64], ring_name[64], pipe_name[64],
              protocol_version, start_time, heartbeat_qpc, flags }
```

L'add-on réclame un slot par `InterlockedCompareExchange` sur `pid`, et met à jour
`heartbeat_qpc` à chaque present. L'App liste les slots, vérifie la fraîcheur du heartbeat **et**
l'existence du processus (`OpenProcess`), et affiche la liste des applications connectées (§64).
Un slot dont le processus est mort est recyclé. Plusieurs jeux simultanés sont donc supportés
nativement (§65).

### 4.2 Ring buffer d'événements {#4-2-event-ring-buffer}

`Local\CyGPUInspectorRS.<pid>.events` — SPSC sans verrou :

```
RingHeader { magic, version, capacity, write_pos (atomic), read_pos (atomic),
             dropped_bytes, sequence }
Record     { size, type, sequence } + charge utile alignée sur 8 octets
```

Producteur unique (le thread de present), consommateur unique (le thread IPC de l'App). Un
`Event` Win32 auto-reset signale l'arrivée de données pour éviter le polling actif côté App.

### 4.3 Canal de contrôle {#4-3-control-channel}

Named pipe `\\.\pipe\CyGPUInspector\<pid>` en mode message, un seul client à la fois.
Requêtes sérialisées en structures POD (pas de JSON dans le jeu) :

`Hello(app_pid, protocol) → HelloAck(caps)`, `SetLevel`, `CaptureFrame`,
`RequestPreview(resource_id, mip, slice, channel_mode)`, `DisableShader`, `EnableShader`,
`HighlightShader`, `ReplaceShader(signature, bytecode)`, `RestoreShader`, `GetResourceBlob`,
`SetTimingMode`, `Ping`.

`Hello` transmet le PID de l'App : indispensable pour `DuplicateHandle` des handles NT (§5).

### 4.4 Robustesse {#4-4-robustness-66}

* Chaque canal est indépendant : la mort de l'App ferme le pipe, l'add-on repasse en `Tracking`
  et continue à tourner. Aucun `WaitForSingleObject` infini côté jeu.
* Toute écriture dans le ring est bornée ; toute lecture côté App valide `size` avant de
  déréférencer (le jeu peut avoir été tué en plein écrit).
* Un `__try/__except` autour du traitement d'événements dans l'add-on transforme une exception
  en désactivation du tracking, jamais en crash du jeu.
* À la reconnexion, l'App redemande un `FullSync` : tables de shaders et de ressources
  retransmises.

---

## 5. Partage GPU des previews {#5-gpu-sharing-for-previews-10-12}

```
Ressource du jeu ──(copy_texture_region sur la queue du jeu)──▶ Texture partagée (RS)
                                                                      │ handle
                                                                      ▼
                                       CyGPUInspectorApp : OpenSharedResource → SRV → ImGui::Image
```

* La texture partagée est créée par l'add-on avec `resource_flags::shared` (D3D11) ou
  `shared_nt_handle` (D3D12), en un seul mip et une seule couche, dans un format **copy compatible
  avec la source** : les formats de profondeur passent par leur famille typeless, qui est à la fois
  partageable et visible comme shader resource. Voir `Docs/GPUSharing.md` pour la table exacte.
* La conversion d'affichage (canal, profondeur linéarisée, reverse-Z, mise à l'échelle) se fera
  côté standalone, qui possède déjà un device D3D11 et la vue : l'add-on n'embarque aucun shader.
* Synchronisation : `device::create_fence(..., shared_handle)` quand `device_caps::shared_fence`
  est disponible — l'add-on signale la valeur N après la copie, l'App attend N avant de lire.
  Sans fence partagée, on utilise deux textures en alternance plus un compteur de frame dans la
  mémoire partagée : le déchirement résiduel est visuellement acceptable pour une preview et est
  documenté comme tel.
* Handles NT : `DuplicateHandle` depuis le processus du jeu vers celui de l'App (PID reçu au
  `Hello`). Handles legacy D3D11 : directement ouvrables, pas de duplication.
* **Aucun readback CPU dans le flux live.** Le readback (`copy_texture_to_buffer` + map) n'est
  utilisé que pour : sauvegarde d'une ressource, export, capture de frame offline, analyse d'un
  buffer structuré. Ces opérations sont ponctuelles et explicites.

---

## 6. Modèle de données (côté App) {#6-data-model-app-side}

```
Session        (processus connecté ou capture ouverte)
 ├── Shader     signature, stage, api, shader_model, taille, first_seen, last_seen, tags
 ├── Pipeline   handle, [signatures], layout, formats RT/DSV, états
 ├── Resource   id, desc complet, événements de création/destruction, compteurs R/W
 ├── Frame      index, durée, [Event]
 │    ├── DrawEvent      pipeline, shaders, RT/DSV, counts, timing, bindings (si capture)
 │    ├── DispatchEvent  groupes, CS, SRV/UAV/CBV, timing
 │    └── ResourceEvent  copy / clear / resolve / barrier / map
 ├── Pass       cluster d'événements (dérivé), nom, timing agrégé
 └── Graphs     graphe de passes, graphe de dépendance de ressources
```

Toutes les listes de l'UI sont virtualisées (`ImGuiListClipper`) et indexées en tâche de fond :
50 000 draw calls et 3 000 shaders sont un cas nominal, pas un cas limite (§61).

---

## 7. Frame graph dérivé {#7-derived-frame-graph-6-7}

Aucun jeu ne fournit de noms de passe (cf. `Docs/Research/ReShadeAddonAPI.md` §7). Le graphe est
donc **reconstruit** en trois étapes :

1. **Clustering** — des événements consécutifs forment une passe quand ils partagent le même jeu
   de render targets + depth target et la même classe de pipeline. Un changement de RT, un clear,
   un dispatch ou une barrière ferme la passe.
2. **Dépendances** — pour chaque ressource : producteurs (draw/dispatch/copy/clear qui écrivent),
   consommateurs (lectures via SRV, copies sources). Les arêtes passe→passe viennent de
   « la passe B lit une ressource écrite par la passe A ».
3. **Classification heuristique** — appliquée sur des invariants, avec un score de confiance :
   * profondeur seule, pas de RT couleur, tôt dans la frame → *Depth Prepass*
   * ≥ 3 RT simultanés, formats normal/albédo/roughness → *GBuffer*
   * compute lisant depth + normales, écrivant un UAV pleine résolution → *Lighting* / *AO*
   * chaîne de RT HDR à résolution divisée par deux successivement → *Bloom downsample*
   * passe unique lisant un RT HDR et écrivant un RT LDR juste avant l'UI → *Tonemap*
   * petits draws alpha-blend écrivant le back buffer en fin de frame → *UI*
   Tout le reste : `Unknown Pass #N`. Les noms peuvent être imposés par l'utilisateur ou proposés
   par l'IA, et l'origine du nom (`user` / `heuristic` / `ai`) est toujours affichée (§25, §40).

Le graphe de dépendance des ressources répond exactement aux questions de §7 (créée par, écrite
par, lue par, copiée de/vers, résolue de/vers, détruite) car chaque arête porte l'index
d'événement qui l'a produite.

---

## 8. Profiling GPU {#8-gpu-profiling-22-25}

* `query_heap(timestamp)` alloué par frame en anneau (3 frames en vol), lecture décalée pour ne
  jamais attendre le GPU.
* `command_queue::get_timestamp_frequency()` convertit les ticks en millisecondes.
* Niveaux : passe / shader sélectionné / draw sélectionné / agrégation par shader / full draw.
* En `FullDrawTiming`, deux timestamps par draw : c'est un mode diagnostic qui peut diviser le
  framerate par deux, annoncé comme tel dans l'UI (§23, §67).
* Agrégation par signature de shader : appels, total, moyenne, max (§24).
* Le coût de l'outil lui-même est mesuré et affiché (§68) : temps CPU passé dans les callbacks,
  octets/s dans le ring, VRAM des textures partagées.

---

## 9. Base persistante {#9-persistent-database-17-57-62-63}

```
Database/
└── shaders/<aa>/<signature>/    blobs (bytecode, désassemblage, décompilations) et JSON
    ├── metadata.json
    ├── original.dxbc | original.dxil
    ├── disassembly.txt
    ├── decompiled/<backend>-<version>.hlsl     ← un fichier par backend, jamais écrasé
    └── notes.json                              ← nom, tags, annotations (utilisateur, déduites, IA)
Games/<exécutable>/
    ├── profile.json             sessions, chaque shader vu dans le jeu
    └── state.cygimod/           shaders laissés désactivés ou remplacés (§38), au format de CyGPUInjector
```

JSON pour ce qui décrit, disque pour les gros blobs : lisible, comparable, rien à installer. Toute opération coûteuse
(désassemblage, décompilation, nettoyage IA, classification) est mise en cache par signature, avec
`{ outil, version, date, modèle IA, version du prompt }` afin de pouvoir régénérer plus tard
(§58). Un shader déjà connu d'un autre lancement est reconnu par `signature`, sinon rapproché par
`semantic_hash`.

---

## 10. Contrôle runtime {#10-runtime-control-33-38}

| Action | Mécanisme |
|---|---|
| `Disable` (shader) | l'add-on retourne `true` sur les draws/dispatch dont le pipeline lié contient la signature |
| `Disable draw/dispatch` | même mécanisme, filtré sur un identifiant d'événement précis |
| `Highlight` | remplacement du pixel shader par un shader magenta généré, ou atténuation du reste |
| `Replace` | compilation côté App (DXC/FXC) → bytecode envoyé par pipe → création d'un pipeline de remplacement → échange au `bind_pipeline` |
| `Restore` | destruction du pipeline de remplacement, retour au pipeline original |

L'état (`disabled`, `highlighted`, tag, nom, remplacement) est persisté **par signature** dans le
profil du jeu et réappliqué au lancement suivant (§38).

---

## 11. Standalone — UI {#11-standalone-the-interface-59-61}

Dear ImGui (docking) sur Win32 + D3D11. Motifs retenus :

* Layout par docking : Frame Graph à gauche, preview au centre, propriétés à droite, onglets
  (Disassembly | HLSL | AI Analysis | Resources | Draw Calls) en bas.
* Listes virtualisées, index construits dans un thread de fond, accès base asynchrone,
  chargement paresseux des blobs.
* Le rendu D3D11 de l'App sert aussi à afficher les textures partagées du jeu : un seul device,
  pas de copie CPU.
* Multi-écran : plusieurs fenêtres via les viewports ImGui.

Justification du choix (§60) : l'App doit ouvrir des textures D3D partagées et afficher des
listes de dizaines de milliers de lignes ; ImGui+D3D11 donne les deux sans couche d'interop, en
C++, sans installation (Qt absent de la machine, Avalonia/WinUI imposeraient un pont C++/C# pour
le cœur natif). Coût accepté : widgets à écrire nous-mêmes (éditeur de code, graphe).

---

## 12. MCP {#12-mcp-48-53}

Le standalone possède l’état du direct et les contrôles d’autorisation. Les clients externes peuvent utiliser HTTP local à `http://127.0.0.1:41823/mcp` ou lancer `CyGPUInspectorMCP.exe` comme proxy stdio. Le proxy relaie vers l’application en cours ; il ne crée pas lui-même une session de capture.

Le profil d’accès **Libre** par défaut expose les 111 opérations enregistrées sans jeton ni confirmation supplémentaire, avec validation des arguments. Contrôlé local, Jeton seul et Protégé sont des choix distincts. Les profils contrôlés utilisent aussi le niveau d’autorisation de l’hôte. Ces contrôles sont indépendants des modes de l’assistant intégré. Consultez [l’accès et le transport MCP](doc:ref-mcp) et [l’automatisation de l’application](doc:automation).

---

## 13. IA {#13-ai-30-31-40-56}

L’application n’embarque aucun modèle. [L’assistant intégré](doc:ai) utilise un fournisseur CLI ou HTTP configuré et les outils de l’hôte ; un [agent MCP externe](doc:mcp) conserve sa conversation dans son propre client. Les appels fournisseur tournent sur des workers tandis que le standalone exécute les opérations de l’application.

Lisez provenance et confiance pour interpréter une sortie. Le HLSL décompilé ou nettoyé par IA est une reconstruction, pas la source originale retrouvée. Les classifications suggérées restent des hypothèses tant que shaders, bindings, dépendances et mesures ne les étayent pas. Un snapshot d’analyse regroupe une frame sauvegardée et les analyses déjà disponibles ; il ne termine pas les analyses manquantes et ne lance pas lui-même de modèle. Consultez [le comportement de l’assistant et les données transmises](doc:ref-ai).

---

## 14. Captures offline {#14-offline-captures-41-45}

Une frame sauvegardée est une unité d’analyse autonome contenant métadonnées, événements et bytecode des shaders utilisés. Les fichiers d’état profond facultatifs sont présents lorsque cet état a été capturé :

```
Captures/<saved-frame>/
├── capture.json          métadonnées versionnées
├── events.bin            événements enregistrés
├── drawstates.bin        état des commandes facultatif
├── barriers.bin          transitions de ressources facultatives
└── shaders/
    └── <signature>.bin   bytecode des shaders utilisés

capture.json : descriptions de frame, ressources et shaders
events.bin : flux de commandes, sans replay exécutable
drawstates.bin : bindings et état de pipeline capturés
barriers.bin : transitions de ressources enregistrées
shaders/ : le bytecode accompagne la capture
```

La réouverture transmet les observations sauvegardées au modèle d’analyse. Graphe dérivé, désassemblage, décompilation et analyses disponibles se consultent sans le jeu. Remplacement en direct et aperçu GPU sont indisponibles ; une frame ordinaire ne contient pas de pixels. Les exports profonds PNG/DDS sont séparés et doivent aussi être copiés si nécessaire.

Comparez les captures par signature de shader plutôt que par identifiant local à la session. Copiez les répertoires complets et conservez les informations de version, sans modifier un manifeste pour forcer le chargement. Consultez [sauvegarde, réouverture et partage](doc:offline) et [les limites des captures](doc:ref-capturemodes).

---

## 15. Compatibilité et limites assumées {#15-compatibility-and-accepted-limits-3}

* L'outil ne fonctionne **que** là où ReShade fonctionne normalement. Aucun contournement
  d'anti-triche, de protection ou de blocage d'injection n'est développé. Une application qui
  refuse ReShade est simplement **non supportée**.
* Direct3D 11 et 12 sont les workflows implémentés. Vulkan et OpenGL ne sont pas pris en charge par ce produit. L’API générique de ReShade ne suffit pas à établir leur prise en charge.

* Les limites connues de chaque sous-système sont centralisées dans [la référence des limitations](doc:ref-limitations) et
  visibles dans l'UI plutôt que cachées.

---
