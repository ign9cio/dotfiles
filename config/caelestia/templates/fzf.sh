# Caelestia fzf colours (user template)
# Rendered by caelestia into ~/.local/state/caelestia/theme/fzf.sh on every
# scheme change and sourced by the zsh fzf module. Do not edit the generated
# file; this appends to whatever FZF_DEFAULT_OPTS was set before it.

export FZF_DEFAULT_OPTS="${FZF_DEFAULT_OPTS-} --color=bg:#{{ surface.hex }},bg+:#{{ surfaceContainerHigh.hex }},fg:#{{ onSurface.hex }},fg+:#{{ onSurface.hex }},hl:#{{ tertiary.hex }},hl+:#{{ tertiary.hex }},pointer:#{{ primary.hex }},marker:#{{ primary.hex }},spinner:#{{ tertiary.hex }},info:#{{ onSurfaceVariant.hex }},border:#{{ outlineVariant.hex }},prompt:#{{ primary.hex }},gutter:#{{ surface.hex }},scrollbar:#{{ outlineVariant.hex }},query:#{{ onSurface.hex }},disabled:#{{ outline.hex }},label:#{{ onSurfaceVariant.hex }}"
