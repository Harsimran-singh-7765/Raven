#!/usr/bin/env bash
set -e

echo "[course] Assembling course index.html..."
cat _base.html > index.html

for mod in $(ls -1 modules/*.html | sort); do
    echo "  + adding $mod"
    cat "$mod" >> index.html
done

cat _footer.html >> index.html

echo "[course] Successfully assembled index.html ($(wc -l < index.html) lines)"
