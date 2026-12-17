# The Agence Index

Index manuel initial. Tenir à jour les références vers le travail actif et la connaissance pertinente.

## Active work

- [T-001 — Issues Genesis remontées par Nexus](work/T-001-nexus-issues.md)
  — GX-02 à GX-15 et sortie du --help corrigées et testées ; en relecture.

## Decisions

- [D-001 — Cardinalité, ordre CLI et commandes multiples](knowledge/decisions/D-001-args-cardinality-order-commands.md)
  — Choix utilisateur ; remplace les restrictions correspondantes de R-001/R-002.
- [D-002 — Rôle des produits core, standards et lib](knowledge/decisions/D-002-products-core-standards-lib.md)
  — core interne, standards partagé, lib publique ; écarts actuels listés.
- [D-003 — Tests par contrôles C pilotés par Probe](knowledge/decisions/D-003-tests-probe-controls.md)
  — remplace CMocka ; Probe épinglé dans third_party/dist.
- [D-004 — Includes publics genesis/ et préfixe des noms globaux](knowledge/decisions/D-004-public-include-and-naming.md)
  — un seul `-I include`, macros `GENESIS_`, symboles static ou préfixés.

## Notes

None.

## Reports

- [R-001 — Proposition de refonte du module args](knowledge/reports/R-001-args-rework.md)
  — API typée, cardinalités/occurrences, sous-commandes, modularité et migration.
  Proposition à discuter ; aucune implémentation effectuée.
- [R-002 — Structures internes proposées pour args](knowledge/reports/R-002-args-internal-model.md)
  — Schéma, nœuds stables, valeurs typées, occurrences et contexte de parsing.
  Structures approuvées ; [déclarations API proposées](knowledge/reports/assets/args-api-draft.h).
  Aucune intégration au module actuel.
