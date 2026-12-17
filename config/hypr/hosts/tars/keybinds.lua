local layer = ...

-- Fuji's default region screenshot action, scoped to Tars.
layer.bind("SUPER + SHIFT + S", hl.dsp.exec_cmd("~/.local/bin/fuji screenshot"))
