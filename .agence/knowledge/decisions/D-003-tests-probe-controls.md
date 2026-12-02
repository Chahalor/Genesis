---
id: D-003
title: Tests par contrôles C pilotés par Probe
---

# Tests par contrôles C pilotés par Probe

Choix utilisateur du 1er décembre 2026 ; remplace CMocka.

## Decision

1. Les tests de Genesis sont des cas déclaratifs Probe
   (`tests/cases/<programme>/<comportement>/case.yml`).
2. Chaque module testé a un programme de contrôle `tests/controls/<programme>.c`
   dont les scénarios affichent en JSON les valeurs observées ; les valeurs
   attendues vivent uniquement dans les cas.
3. Probe est vendorisé comme dans Nexus : archive `git archive` épinglée dans
   `third_party/dist/` avec `SHA256SUMS`, extraite hors ligne sous
   `build/vendor/probe/` par `scripts/build-deps.sh`.

## Consequences

- `make test` : C11 strict, cas Probe (plain, bucket mémoire, sanitizers,
  Valgrind) et Cppcheck. Détails : `docs/testing.md`.
- La bibliothèque est compilée une fois par variante sous `build/tests/<variante>/`.
- Mettre à jour Probe : `third_party/README.md`.
