#!/bin/sh

SCRIPT_DIR=$(dirname "$0")

. "$SCRIPT_DIR/colors.sh"

TEMPLATES="
$HOME/.config/waybar/style.css.template:config/waybar/style.css
$HOME/.config/wofi/style.css.template:config/wofi/style.css
$HOME/.config/dunst/dunstrc.template:config/dunst/dunstrc
"

echo "Building theme files..."
for entry in $TEMPLATES; do
    TEMPLATE_FILE=$(echo "$entry" | cut -d: -f1)
    OUTPUT_FILE=$(echo "$entry" | cut -d: -f2)

    TEMPLATE_PATH="$TEMPLATE_FILE"
    OUTPUT_PATH="$OUTPUT_FILE"

    if [ ! -f "$TEMPLATE_PATH" ]; then
        echo "Template file not found: $TEMPLATE_PATH"
        continue
    fi

    echo "Generating $OUTPUT_PATH..."
    sed \
        -e "s/%%THEME_BASE%%/$THEME_BASE/g" \
        -e "s/%%THEME_SURFACE%%/$THEME_SURFACE/g" \
        -e "s/%%THEME_OVERLAY%%/$THEME_OVERLAY/g" \
        -e "s/%%THEME_MUTED%%/$THEME_MUTED/g" \
        -e "s/%%THEME_SUBTLE%%/$THEME_SUBTLE/g" \
        -e "s/%%THEME_TEXT%%/$THEME_TEXT/g" \
        -e "s/%%THEME_LOVE%%/$THEME_LOVE/g" \
        -e "s/%%THEME_GOLD%%/$THEME_GOLD/g" \
        -e "s/%%THEME_ROSE%%/$THEME_ROSE/g" \
        -e "s/%%THEME_PINE%%/$THEME_PINE/g" \
        -e "s/%%THEME_FOAM%%/$THEME_FOAM/g" \
        -e "s/%%THEME_IRIS%%/$THEME_IRIS/g" \
        -e "s/%%THEME_HIGHLIGHT_LOW%%/$THEME_HIGHLIGHT_LOW/g" \
        -e "s/%%THEME_HIGHLIGHT_MED%%/$THEME_HIGHLIGHT_MED/g" \
        -e "s/%%THEME_HIGHLIGHT_HIGH%%/$THEME_HIGHLIGHT_HIGH/g" \
        "$TEMPLATE_PATH" > "$OUTPUT_PATH"
done

echo "Theme build complete."
