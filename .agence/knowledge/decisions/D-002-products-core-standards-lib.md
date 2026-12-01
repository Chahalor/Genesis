---
id: D-002
title: Rôle des produits core, standards et lib
---

# Rôle des produits core, standards et lib

Définition formulée par l'utilisateur le 1er décembre 2026.
Elle fait référence pour le découpage de `src/`.

## Decision

1. **core** (`src/core`) : implémentation et fonctions internes à Genesis.
   Code général, utilisable par tous les modules de Genesis. N'a pas pour
   but d'être utilisé par un programme qui utilise Genesis.
2. **standards** (`src/standards`) : defines, enums et éléments fixes.
   Utilisable à la fois par l'implémentation de Genesis et par les
   programmes qui utilisent Genesis.
3. **lib** (`src/lib`) : la libgenesis elle-même, séparée en modules.
   C'est la surface publique destinée aux programmes utilisateurs.

## Consequences

- Les headers publics de `lib` ne devraient pas exposer de type ou de
  fonction de `core` aux programmes utilisateurs.
- `standards` ne contient que des éléments fixes (pas d'implémentation) et
  peut être inclus par `core`, `lib` et les programmes utilisateurs.

## Écarts constatés au 1er décembre 2026

Non corrigés ; à traiter dans des tâches dédiées.

- `src/lib/genesis.h` inclut `core/core.h` : tout `core` est exposé.
- `G_SETTINGS.allocator` (`core/setting`) est documenté comme réglable par
  les applications (`docs/settings.md`).
- `src/lib/filesystem/types.h` inclut `core/buffer/buffer.h`.
- `src/standards/lib_config.h` contient des réglages propres à des modules
  (`MEM_BUCKET_SIZE`, `NET_*`, `INTERFACE_JSON_STRING_ALLOC_SIZE`) et un
  enum `e_error_standard` marqué à supprimer ; les macros de `standards`
  (`RED`, `ERROR`, `likely`, `NULL`) ne sont pas préfixées.
- `README.md` décrit encore le lien des archives séparées dont
  `libgenesis-core.a` et un « core settings manager » (section settings).

## Résolu le 1er décembre 2026 : convention d'erreur

Choix utilisateur : le type descripteur va dans `standards`, la fonction de
dispatch dans `lib`, et `core` ne garde que les erreurs de ses modules.

- `t_genesis_error_module` : `src/standards/lib_error.h`.
- `genesis_strerror()` : module `lib/error` (`src/lib/error.h`), testé par
  `tests/lib/error.c` (`make -C tests test-error`).
- `src/core/error` supprimé (`core_error_strerror`,
  `genesis_core_error_module`, `CORE_ERROR_*` n'étaient produits par aucune
  fonction). `core/buffer` garde son enum, son `strerror` et son descripteur.
- Dépendances de build : `standards` ← `core` ← `lib`.
