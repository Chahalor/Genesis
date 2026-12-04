#!/bin/sh
# Affiche les règles documentées des Makefiles donnés en argument.
#
# Une règle est documentée par une ou plusieurs lignes `## texte` placées
# juste au-dessus d'elle. Les règles sans `##` ne sont pas affichées.
#
#   ## Construit le binaire nexus.
#   all: ...
#
# Usage : sh scripts/make/help.sh <makefile>...
set -eu

[ "$#" -gt 0 ] || { echo 'usage: help.sh <makefile>...' >&2; exit 2; }

awk '
FNR == 1 { doc = "" }
/^##( |$)/ {
	line = $0
	sub(/^## ?/, "", line)
	doc = (doc == "") ? line : doc " " line
	next
}
doc != "" && /^[^\t#=:][^=:]*:([^=]|$)/ {
	targets = $0
	sub(/:.*/, "", targets)
	n = split(targets, list, /[ \t]+/)
	for (i = 1; i <= n; i++)
		if (list[i] != "" && !(list[i] in seen)) {
			seen[list[i]] = 1
			order[++count] = list[i]
			text[list[i]] = doc
			if (length(list[i]) > width)
				width = length(list[i])
		}
	doc = ""
	next
}
{ doc = "" }
END {
	if (count == 0) {
		print "Aucune règle documentée."
		exit
	}
	print "Règles disponibles :"
	format = "  %-" width "s  %s\n"
	for (i = 1; i <= count; i++)
		printf format, order[i], text[order[i]]
}
' "$@"
