---
id: D-004
title: Includes publics genesis/ et préfixe des noms globaux
---

# Includes publics genesis/ et préfixe des noms globaux

Choix utilisateur du 3 décembre 2026, pour rendre Genesis utilisable depuis
d'autres projets C sans collision avec les en-têtes ou symboles du système.

## Decision

1. Un seul chemin d'include : `-I include`. Tout en-tête Genesis s'inclut sous
   la forme `"genesis/..."` (ou `<genesis/...>` côté consommateur).
   - `include/genesis` → `src/lib` ; `src/lib/standards` → `src/standards` ;
     `src/lib/core` → `src/core` (liens symboliques versionnés).
   - Un include relatif n'est permis que vers le même dossier ou un
     sous-dossier (jamais `..`).
   - Les noms `math.h`, `memory.h`, `error.h` sont conservés : sous
     `genesis/`, ils ne masquent plus ceux du système.
2. Les macros de `standards` sont préfixées `GENESIS_` (`GENESIS_LIKELY`,
   `GENESIS_ERROR`, `GENESIS_BUFFER_SIZE`, `GENESIS_RED`...). Le repli
   `NULL` est supprimé.
3. Un symbole non `static` porte le préfixe de son module (`json_`, `_json_`,
   `mem_`, `uuid_`...) ou `genesis_`. Un helper utilisé par un seul fichier
   est `static`.

## Consequences

- API publique renommée : `genesis_randint`, `genesis_rand_range`,
  `genesis_time_convert`, `genesis_time_convert_checked`,
  `genesis_toml_settings`, `genesis_dotenv_settings`.
- Un nouveau dossier de premier niveau dans `src/lib` est visible sous
  `genesis/` sans action ; un nouveau produit à côté de `core`/`standards`
  demande un lien dans `src/lib`.
- Les énumérateurs de `e_error_standard` (`error_none`, `error_invalid_arg`...)
  restent non préfixés (hors périmètre, déjà listé dans D-002).
- Pas encore de cible `make install` ni de `genesis.pc`.
