---
id: T-001
title: Corriger les issues Genesis remontées par Nexus (GX-02 à GX-15)
status: review
owner: reviewer
---

# T-001 — Issues Genesis remontées par Nexus

## Goal

Corriger les issues listées dans `dev/genesis-issues.md` (GX-02, 03, 04, 06,
07, 08, 09, 13), puis GX-14, GX-15 et la sortie du `--help`, chacune cadrée par des cas Probe écrits avant le correctif
(D-003).

## Constraints

- API existante inchangée, sauf les ajouts ci-dessous.
- Tests : contrôles C + cas Probe (D-003) ; noms préfixés (D-004).

## Context

- Source : `dev/genesis-issues.md` (rapport R-072 de Nexus).
- Mission directe de l'utilisateur, sans rôle (AGENTS.md § 8).

## Current state

Implémenté et testé, à relire avant commit. Correctifs :

| Issue | Correctif | Cas |
|---|---|---|
| GX-02 | `\.`, `\/`, `\\` dans les chemins (`_json_tool_split`, `_json_tool_count_field`) ; `_json_get_member` évite un second découpage dans `_set.c` | `json/set_path_*`, `json/get_escaped_dot` |
| GX-03 | Échappement RFC 8259 à l'écriture (`_write.c`) ; décodage, UTF-8 validé, `\u0000` refusé à la lecture (`_parser.c`) | `json/stringify_*`, `json/parse_*` |
| GX-04 | `json_parse(text, length)` | `json/json_parse_*` |
| GX-06 | `G_SETTINGS.memory.keep_at_exit` : le destructeur oublie les blocs (Valgrind les signale « definitely lost ») ; `mem_free_all()` inchangé | `memory/exit_*`, `memory/keep_at_exit_*` (capacité Probe `valgrind`) |
| GX-07 | La boucle de parsing continue après une erreur et garde la première | `args/*after_error*`, `args/first_error_is_kept*` |
| GX-08 | `args_get_params` (+ 3 variantes) : toujours `char **` terminé par `NULL` | `args/get_params_*` |
| GX-09 | `json_get_unsigned` / `json_get_signed` : ENOENT, EDOM, ERANGE | `json/get_*` |
| GX-14 | `_json_new_str` alloue `content` à part ; `_json_free_str` libère les deux (le buffer agrandi au-delà de 128 octets fuyait) | `json/*_no_leak` |
| GX-15 | `_json_stringify` libère sa chaîne d'indentation | `json/stringify_pretty_no_leak` |
| args `--help` | `args_set_exit_on_help` (off par défaut) : sans lui, `--help` rend la main sans erreur de paramètre requis ; `args_show_help` ne modifie plus la config globale | `args/help_*`, `args/show_help_*` |
| GX-13 | Hash map rétabli : `genesis/types/map.h`, `src/lib/types/map/map.c` ; clés `const char *`, agrandissement à 3/4, `EEXIST` | `map/*` |

## Activity

### finding · direct

`_json_tool_split` dimensionnait son tableau avec le nombre de segments non
vides : un chemin `a..b` ou `.a` écrivait au-delà. Borne corrigée.

Refs:

- `src/lib/files/json/_internal_/_tools.c`
- cas `json/get_path_with_*`

### decision · direct

Codes d'erreur des nouvelles API : errno positifs (EINVAL, ENOENT, EDOM,
ERANGE, EEXIST, ENOMEM). `hash_map_replace` rend ENOENT (et plus -1) pour une
clé absente ; les erreurs d'argument sont EINVAL (et plus `error_invalid_arg`).

### finding · direct

Les codes `json_error_*` et `error_alloc_fail` recoupent des valeurs errno
(`json_error_parsing` = 2 = ENOENT ; `error_alloc_fail` = 2 =
`args_error_unknown_option`). Non corrigé : hors périmètre.

### result · direct

`make test` : C11 strict, Probe plain/bucket, sanitizers, Valgrind et Cppcheck
(voir le résultat de la session).

### decision · direct

À la demande de l'utilisateur, le `--help` intégré ne termine plus le
programme par défaut ; `args_set_exit_on_help(1)` rétablit l'ancien
comportement.

### handoff · direct → reviewer

Relire le diff, puis répondre à Nexus avec les nouvelles API.
