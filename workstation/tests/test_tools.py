import hashlib
import json
import re
import shutil
import subprocess

from support import FUJI, ROOT, InstallerCase


class ToolsTests(InstallerCase):
    def test_neovim_sign_column_matches_editor_background_after_theme_reload(self):
        nvim = shutil.which("nvim")
        if nvim is None:
            self.skipTest("Neovim is not installed")
        plugin = self.directory / "mountain"
        colors = plugin / "vim/colors"
        colors.mkdir(parents=True)
        (colors / "mountain.vim").write_text('''
highlight clear
let g:colors_name = "mountain"
highlight Normal guifg=#f0f0f0 guibg=#0f0f0f
highlight SignColumn guifg=#4c4c4c guibg=#191919
highlight link CursorLineSign SignColumn
''')
        script = self.directory / "gutter-test.lua"
        script.write_text(f'''
vim.opt.rtp:prepend({json.dumps(str(ROOT / "config/nvim"))})
local theme = dofile({json.dumps(str(ROOT / "config/nvim/lua/plugins/theme.lua"))})
theme.init({{ dir = {json.dumps(str(plugin))} }})
local diagnostics = vim.deepcopy(vim.diagnostic.config())
theme.config()
for _ = 1, 2 do
    local background = vim.api.nvim_get_hl(0, {{ name = "Normal", link = false }}).bg
    for _, group in ipairs({{ "SignColumn", "CursorLineSign" }}) do
        local highlight = vim.api.nvim_get_hl(0, {{ name = group, link = false }})
        assert(highlight.bg == background, group .. " background does not match Normal")
        assert(highlight.fg == 0x4c4c4c, group .. " foreground changed")
    end
    assert(vim.deep_equal(diagnostics, vim.diagnostic.config()), "Diagnostic options changed")
    vim.cmd("colorscheme mountain")
end
vim.cmd("qa!")
''')
        result = subprocess.run(
            [nvim, "--headless", "-u", "NONE", "-i", "NONE", "-n", "-l", str(script)],
            cwd=self.directory, env=self.env, stdin=subprocess.DEVNULL,
            capture_output=True, text=True, timeout=20,
        )
        self.assert_success(result)

    def test_neovim_diagnostics_render_nerd_font_signs(self):
        nvim = shutil.which("nvim")
        if nvim is None:
            self.skipTest("Neovim is not installed")
        script = self.directory / "diagnostic-icons-test.lua"
        script.write_text(f'''
vim.diagnostic.config({{ underline = false, virtual_text = false }})
local before = vim.deepcopy(vim.diagnostic.config())
dofile({json.dumps(str(ROOT / "config/nvim/lua/set.lua"))})
local icons = {{ '󰅚', '󰀪', '󰋽', '󰌶' }}
local after = vim.deepcopy(vim.diagnostic.config())
for severity, icon in ipairs(icons) do
    assert(after.signs.text[severity] == icon, "Wrong configured icon for severity " .. severity)
end
before.signs = nil
after.signs = nil
assert(vim.deep_equal(before, after), "Unrelated diagnostic options changed")
local buffer = vim.api.nvim_get_current_buf()
vim.api.nvim_buf_set_lines(buffer, 0, -1, false, {{ "error", "warning", "info", "hint" }})
local namespace = vim.api.nvim_create_namespace("nerd-font-signs-test")
local diagnostics = {{}}
for severity = 1, 4 do
    diagnostics[#diagnostics + 1] = {{
        lnum = severity - 1, col = 0, message = "test diagnostic", severity = severity,
    }}
end
vim.diagnostic.set(namespace, buffer, diagnostics)
local signs = vim.api.nvim_buf_get_extmarks(buffer, -1, 0, -1, {{ details = true, type = "sign" }})
assert(#signs == 4, "Expected one diagnostic sign for each severity")
for _, sign in ipairs(signs) do
    local text = sign[4].sign_text:gsub("%s", "")
    assert(text == icons[sign[2] + 1], "Rendered diagnostic sign is not the Nerd Font icon")
end
vim.cmd("qa!")
''')
        result = subprocess.run(
            [nvim, "--headless", "-u", "NONE", "-i", "NONE", "-n", "-l", str(script)],
            cwd=self.directory, env=self.env, stdin=subprocess.DEVNULL,
            capture_output=True, text=True, timeout=20,
        )
        self.assert_success(result)

    def test_zellij_theme_matches_fuji_and_lualine_surfaces_and_accent(self):
        theme = (ROOT / "config/zellij/themes/mountain.kdl").read_text()
        components = {
            name: dict(re.findall(r'(\w+)\s+"(#[0-9a-f]{6})"', body))
            for name, body in re.findall(r'(\w+)\s*\{([^{}]*)\}', theme)
        }
        palette = dict(re.findall(
            r'@define-color\s+(\w+)\s+(#[0-9a-f]{6});',
            (FUJI / "shell/styles/themes/mountain.css").read_text(),
        ))
        lualine = dict(re.findall(
            r'(\w+)\s*=\s*"(#[0-9a-f]{6})"',
            (ROOT / "config/nvim/lua/mountain_palette.lua").read_text(),
        ))
        for name in ("text_unselected", "ribbon_unselected"):
            with self.subTest(component=name):
                self.assertEqual(components[name]["background"], palette["surface"])
                self.assertEqual(components[name]["background"], lualine["surface"])
        for name, attribute in (
            ("ribbon_selected", "background"),
            ("text_unselected", "emphasis_2"),
            ("frame_selected", "base"),
        ):
            with self.subTest(component=name, attribute=attribute):
                self.assertEqual(components[name][attribute], palette["blue"])
                self.assertEqual(components[name][attribute], lualine["blue"])
        self.assertEqual(components["ribbon_selected"]["base"], lualine["bg"])
        self.assertEqual(components["ribbon_hover"]["background"], lualine["overlay"])
        self.assertEqual(components["exit_code_success"]["base"], lualine["green"])
        self.assertEqual(components["exit_code_error"]["base"], lualine["red"])

    def test_zellij_statusbar_uses_bundled_plugin_and_lualine_session_badge(self):
        config = (ROOT / "config/zellij/config.kdl").read_text()
        self.assertIn('default_layout "mountain"', config)
        self.assertIn('zjstatus location="file:~/.config/zellij/plugins/zjstatus.wasm"', config)
        self.assertIn(
            'format_left "#[fg=$fg,bg=$overlay,bold] {session} #[fg=$overlay,bg=$surface]{mode}{tabs}"',
            config,
        )
        self.assertIn('format_right ""', config)
        self.assertNotIn("command_", config)
        self.assertIn('format_space "#[bg=$surface]"', config)
        self.assertEqual(config.count("{session}"), 1)
        self.assertRegex(
            (ROOT / "config/zellij/layouts/mountain.kdl").read_text(),
            r"\n    tab\n",
        )
        palette = dict(re.findall(
            r'@define-color\s+(\w+)\s+(#[0-9a-f]{6});',
            (FUJI / "shell/styles/themes/mountain.css").read_text(),
        ))
        for name in ("surface", "overlay", "blue"):
            self.assertIn(f'color_{name} "{palette[name]}"', config)
        self.assertIn(f'color_fg "{palette["text"]}"', config)
        for name in ("mountain.kdl", "mountain.swap.kdl"):
            with self.subTest(layout=name):
                layout = (ROOT / "config/zellij/layouts" / name).read_text()
                self.assertIn('pane size=1 borderless=true', layout)
                self.assertIn('plugin location="zjstatus"', layout)
                self.assertNotIn("compact-bar", layout)
        plugin = (ROOT / "config/zellij/plugins/zjstatus.wasm").read_bytes()
        self.assertEqual(plugin[:8], b"\x00asm\x01\x00\x00\x00")
        self.assertEqual(
            hashlib.sha256(plugin).hexdigest(),
            "282ceab219e56e1908c9fac33907241fe6c3e1ef7d85faab3e5f438cef87b8fe",
        )
        self.assertIn("MIT License", (ROOT / "config/zellij/plugins/zjstatus.LICENSE").read_text())

    def test_zellij_modes_are_inverted_chevrons_and_active_tab_matches_session_badge(self):
        config = (ROOT / "config/zellij/config.kdl").read_text()
        formats = dict(re.findall(r'^\s+(\w+)\s+"([^"]*)"', config, re.M))
        for mode, accent in {
            "normal": "blue", "locked": "magenta", "resize": "orange",
            "pane": "orange", "tab": "orange", "scroll": "cyan",
            "enter_search": "yellow", "search": "yellow", "rename_tab": "magenta",
            "rename_pane": "magenta", "session": "magenta", "move": "orange",
            "prompt": "orange", "tmux": "orange",
        }.items():
            with self.subTest(mode=mode):
                self.assertTrue(formats[f"mode_{mode}"].startswith(
                    f"#[fg=$surface,bg=${accent}]#[fg=$surface,bg=${accent},bold] ",
                ))
                self.assertTrue(formats[f"mode_{mode}"].endswith(
                    f" #[fg=${accent},bg=$surface]",
                ))
                self.assertEqual(formats[f"mode_{mode}"].count(""), 2)
        badge_style = "#[fg=$fg,bg=$overlay,bold]"
        self.assertIn(badge_style, formats["format_left"])
        self.assertIn(badge_style, formats["tab_active"])
        self.assertNotIn("$blue", formats["tab_active"])

    def test_opencode_theme_has_complete_v2_tokens_and_hue_scales(self):
        theme = json.loads((ROOT / "config/opencode/themes/mountain.json").read_text())
        base = theme["base"]
        self.assertNotIn("defs", theme)
        self.assertNotIn("theme", theme)
        for key in ("text", "background", "border", "scrollbar", "diff", "syntax", "markdown"):
            self.assertIn(key, base)
        for key in ("text", "background"):
            for variant in ("primary", "secondary", "destructive"):
                self.assertIn("base", base[key]["action"][variant])
        self.assertEqual(len(base["syntax"]), 9)
        self.assertEqual(len(base["markdown"]), 14)
        hues = theme["dark"]["hue"]
        for name in ("gray", "red", "orange", "yellow", "green", "cyan", "blue", "purple"):
            self.assertEqual(set(hues[name]), {str(step) for step in range(100, 1000, 100)})
        for name in ("accent", "interactive", "neutral"):
            self.assertIn(hues[name].removeprefix("$hue."), hues)
        self.assertEqual(base["background"]["base"], "#0f0f0f")
        self.assertEqual(base["text"]["base"], "#f0f0f0")
