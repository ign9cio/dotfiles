local settings, layer = ...

local mainMod    = settings.mainMod
local shift      = settings.shift
local control    = settings.control
local left       = settings.left
local right      = settings.right
local up         = settings.up
local down       = settings.down
local w1         = settings.w1
local w2         = settings.w2
local w3         = settings.w3
local w4         = settings.w4
local w5         = settings.w5

layer.bind(mainMod .. " + T", hl.dsp.exec_cmd(settings.terminal))
layer.bind(mainMod .. " + F", hl.dsp.exec_cmd(settings.browser))
layer.bind(mainMod .. " + O", hl.dsp.exec_cmd("opencode-desktop"))
layer.bind(mainMod .. " + G", hl.dsp.exec_cmd("~/.config/hypr/scratch esde es-de"))

layer.bind(mainMod .. " + " .. shift .. " + E", hl.dsp.exit())
layer.bind(mainMod .. " + M", hl.dsp.window.fullscreen())

-- Move focus with mainMod + hjkl
layer.bind(mainMod .. " + " .. left, hl.dsp.focus({ direction = "left" }))
layer.bind(mainMod .. " + " .. right, hl.dsp.focus({ direction = "right" }))
layer.bind(mainMod .. " + " .. up, hl.dsp.focus({ direction = "up" }))
layer.bind(mainMod .. " + " .. down, hl.dsp.focus({ direction = "down" }))

-- Move windows
layer.bind(mainMod .. " + " .. control .. " + " .. left, hl.dsp.window.move({ direction = "left" }))
layer.bind(mainMod .. " + " .. control .. " + " .. right, hl.dsp.window.move({ direction = "right" }))
layer.bind(mainMod .. " + " .. control .. " + " .. up, hl.dsp.window.move({ direction = "up" }))
layer.bind(mainMod .. " + " .. control .. " + " .. down, hl.dsp.window.move({ direction = "down" }))

-- Switch workspaces with mainMod + [0-9]
layer.bind(mainMod .. " + " .. w1, hl.dsp.focus({ workspace = 1 }))
layer.bind(mainMod .. " + " .. w2, hl.dsp.focus({ workspace = 2 }))
layer.bind(mainMod .. " + " .. w3, hl.dsp.focus({ workspace = 3 }))
layer.bind(mainMod .. " + " .. w4, hl.dsp.focus({ workspace = 4 }))
layer.bind(mainMod .. " + " .. w5, hl.dsp.focus({ workspace = 5 }))

-- Move active window to a workspace with mainMod + CONTROL + [0-9]
layer.bind(mainMod .. " + " .. control .. " + " .. w1, hl.dsp.window.move({ workspace = 1 }))
layer.bind(mainMod .. " + " .. control .. " + " .. w2, hl.dsp.window.move({ workspace = 2 }))
layer.bind(mainMod .. " + " .. control .. " + " .. w3, hl.dsp.window.move({ workspace = 3 }))
layer.bind(mainMod .. " + " .. control .. " + " .. w4, hl.dsp.window.move({ workspace = 4 }))
layer.bind(mainMod .. " + " .. control .. " + " .. w5, hl.dsp.window.move({ workspace = 5 }))

-- Move/resize windows with mainMod + LMB/RMB and dragging
layer.bind(mainMod .. " + mouse:272", hl.dsp.window.drag(), { mouse = true })
layer.bind(mainMod .. " + mouse:273", hl.dsp.window.resize(), { mouse = true })
