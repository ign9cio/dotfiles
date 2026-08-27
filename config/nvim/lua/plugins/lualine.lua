-- lualine statusline themed from caelestia's current scheme (scheme.json).
-- The theme is a function: lualine re-evaluates it on every refresh, and we
-- refresh on ColorScheme so the statusline follows the shell immediately.

local state_home = vim.env.XDG_STATE_HOME or ((vim.env.HOME or vim.fn.expand("~")) .. "/.local/state")

local function palette()
    local f = io.open(state_home .. "/caelestia/scheme.json", "r")
    if not f then return nil end
    local raw = f:read("*a")
    f:close()
    local ok, data = pcall(vim.json.decode, raw)
    if not ok or type(data) ~= "table" or type(data.colours) ~= "table" then return nil end
    local p = {}
    for k, v in pairs(data.colours) do
        if type(v) == "string" and v:match("^%x%x%x%x%x%x$") then p[k] = "#" .. v end
    end
    return p
end

local function dynamic_theme()
    local p = palette() or {}
    local fg = p.onSurface or "#e5e1e7"
    local bg = p.surfaceContainer or "#201f23"
    local muted = p.onSurfaceVariant or "#c8c5d1"
    local low = p.surfaceContainerLow or "#1c1b1f"
    local primary = p.primary or "#c2c1ff"
    local onPrimary = p.onPrimary or "#2a2a60"
    local tertiary = p.tertiary or "#9e648e"
    local onTertiary = p.onTertiary or "#ffffff"
    local container = p.primaryContainer or "#7171ac"
    local onContainer = p.onPrimaryContainer or "#ffffff"

    local plain = { fg = fg, bg = bg }
    local mode_a = function(fg_, bg_) return { fg = fg_, bg = bg_ } end
    local inactive = {
        a = { fg = muted, bg = low },
        b = { fg = muted, bg = low },
        c = { fg = muted, bg = low },
    }

    return {
        normal = { a = mode_a(onPrimary, primary), b = plain, c = plain, x = plain, y = plain, z = plain, inactive = inactive },
        command = { a = mode_a(onContainer, container), b = plain, c = plain, x = plain, y = plain, z = plain, inactive = inactive },
        insert = { a = mode_a(onTertiary, tertiary), b = plain, c = plain, x = plain, y = plain, z = plain, inactive = inactive },
        visual = { a = mode_a(onContainer, container), b = plain, c = plain, x = plain, y = plain, z = plain, inactive = inactive },
        replace = { a = mode_a(onPrimary, primary), b = plain, c = plain, x = plain, y = plain, z = plain, inactive = inactive },
    }
end

local config = function()
    require("lualine").setup({
        options = {
            theme = dynamic_theme,
            globalstatus = true,
        },
        sections = {
            lualine_c = {
                'filename',
            },
            lualine_x = {
                function()
                    if _G.copilot_enable then
                        return ' '
                    else
                        return ' '
                    end
                end,
                "hostname",
                "filetype",
            },
        },
    })
end

vim.api.nvim_create_autocmd("ColorScheme", {
    callback = function()
        local ok, lualine = pcall(require, "lualine")
        if ok then lualine.refresh() end
    end,
})

return {
    "nvim-lualine/lualine.nvim",
    lazy = false,
    config = config,
}
