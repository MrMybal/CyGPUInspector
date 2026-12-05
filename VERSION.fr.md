# CyGPUInspector 0.5.4

[English](VERSION.md) · [README](README.fr.md) · [Release](https://github.com/MrMybal/CyGPUInspector/releases/tag/v0.5.4)

**Alpha — expérimental · Windows x64 · 5 décembre 2026.**

## Téléchargements

- [Installateur Windows hors ligne](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/CyGPUInspector-0.5.4-win-x64-setup.exe).
- [ZIP portable autonome complet](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/CyGPUInspector-0.5.4-win-x64-portable.zip).
- [Manuel anglais/français hors ligne](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/CyGPUInspector-Documentation-0.5.4.zip).
- [Empreintes SHA-256](https://github.com/MrMybal/CyGPUInspector/releases/download/v0.5.4/SHA256SUMS.txt).

## Changements

CyMCPSDK 0.8.0 apporte la découverte par catégories des 111 opérations, le grep natif paginé des résultats conservés, l’orchestration QuickJS embarquée et un index documentaire. Code Mode et l’index sont activés par défaut. Le guide et le manuel CyDoc complet sont lus à la demande ; le manuel local suit une copie portable déplacée. Chaque API d’un script conserve ses politiques, schémas, annulations et propriétaires. `mcp-full` conserve l’ancien catalogue stdio.

`MCP/config.json`, à côté de l’exécutable, règle les valeurs par défaut. `code_mode:false` désactive l’exécution et `documentation.enabled:false` désactive l’index. `CYGI_MCP_CONFIG` choisit un autre fichier ; `CYGI_MCP_CODE_MODE=0` force la désactivation. JavaScript n’utilise ni Node.js ni processus auxiliaire. CyInsight reste facultatif et trace uniquement des métadonnées statiques.

Les binaires natifs et le manuel bilingue sont construits localement. Le paquet conserve le moteur officiel CyInstaller 0.1.1 de la release précédente. Les wrappers Unreal 5.3/5.8 existants sont inclus avec l’add-on de capture recompilé. La publication n’utilise ni GitHub Actions ni workflow.

## Mise à jour

Le portable complet et l’installateur hors ligne conservent les réglages/données déclarés et l’identité de l’application. Depuis une installation 0.5.3 en mode GitHub, utilisez Aide > Rechercher des mises à jour ou son updater. Enregistrez le travail avant application. La vérification reste HTTPS et SHA-256 en mode GitHub, sans nouvelle autorité de signature ni changement des dossiers de données. Les anciennes installations expérimentales signées conservent les règles de migration du [guide d’intégration](Docs/CyInstaller.md).

## Limites

L’application reste Windows/ReShade/DirectX. La couche d’intégration SDK est testée sous Linux et Android ; l’interface n’est pas portée. Les noms de passes et le HLSL reconstruit restent des hypothèses, sans récupération des sources originales. Les tests utilisent des sessions GPU synthétiques et une API IA locale, sans compte externe Codex/Claude.
