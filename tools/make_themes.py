#!/usr/bin/env python3
"""Generate the shared LavaX UI theme files.

The editor, launcher and UI demo all read /lava/themes/*.cfg.  Keeping the
palette table in one place makes it easy to add or adjust a Ghostty-derived
theme without hand-editing 26 role lines.

Filenames must stay <= 14 characters: LavaX FindFile skips longer names.
"""

from pathlib import Path

ROLES = [
    "bg", "surface", "text", "muted", "faint", "line", "accent",
    "keyword", "string", "number", "comment", "selection",
    "ok", "warn", "err", "top_bg", "top_text", "tab_active",
    "tab_inactive", "status_bg", "status_text", "badge_bg",
    "badge_text", "cursor", "brand", "function",
]

# Ghostty-style palettes.  Each theme provides every role so switching never
# inherits a colour from the previous theme.
THEMES = {
    "paper.cfg": dict(name="Paper",
        bg="F5F0E6", surface="FBF8F1", text="1A1A1A", muted="6B6155",
        faint="93866F", line="DCD1BE", accent="7C2D1F", keyword="C00000",
        string="0047AB", number="007A33", comment="6A1B9A",
        selection="E9DEC9", ok="2F6B4F", warn="744A0F", err="A63A2B",
        top_bg="FBF8F1", top_text="221D17", tab_active="7C2D1F",
        tab_inactive="6B6155", status_bg="FBF8F1", status_text="6B6155",
        badge_bg="FBF8F1", badge_text="6B6155", cursor="7C2D1F",
        brand="7C2D1F", function="8A4B00"),
    "tokyonight.cfg": dict(name="Tokyo Night",
        bg="1A1B26", surface="24283B", text="C0CAF5", muted="9AA5CE",
        faint="565F89", line="33467C", accent="7AA2F7", keyword="BB9AF7",
        string="9ECE6A", number="FF9E64", comment="565F89",
        selection="283457", ok="9ECE6A", warn="E0AF68", err="F7768E",
        top_bg="1F2335", top_text="C0CAF5", tab_active="7AA2F7",
        tab_inactive="565F89", status_bg="1F2335", status_text="9AA5CE",
        badge_bg="24283B", badge_text="7DCFFF", cursor="C0CAF5",
        brand="7AA2F7", function="7DCFFF"),
    "catmocha.cfg": dict(name="Catppuccin Mocha",
        bg="1E1E2E", surface="313244", text="CDD6F4", muted="9399B2",
        faint="6C7086", line="45475A", accent="89B4FA", keyword="CBA6F7",
        string="A6E3A1", number="FAB387", comment="6C7086",
        selection="45475A", ok="A6E3A1", warn="F9E2AF", err="F38BA8",
        top_bg="181825", top_text="CDD6F4", tab_active="89B4FA",
        tab_inactive="9399B2", status_bg="181825", status_text="9399B2",
        badge_bg="313244", badge_text="89DCEB", cursor="F5E0DC",
        brand="CBA6F7", function="89DCEB"),
    "catlatte.cfg": dict(name="Catppuccin Latte",
        bg="EFF1F5", surface="E6E9EF", text="4C4F69", muted="8C8FA1",
        faint="9CA0B0", line="CCD0DA", accent="1E66F5", keyword="8839EF",
        string="40A02B", number="FE640B", comment="9CA0B0",
        selection="DCE0E8", ok="40A02B", warn="DF8E1D", err="D20F39",
        top_bg="E6E9EF", top_text="4C4F69", tab_active="1E66F5",
        tab_inactive="8C8FA1", status_bg="E6E9EF", status_text="8C8FA1",
        badge_bg="CCD0DA", badge_text="179299", cursor="4C4F69",
        brand="8839EF", function="179299"),
    "gruvdark.cfg": dict(name="Gruvbox Dark",
        bg="282828", surface="3C3836", text="EBDBB2", muted="A89984",
        faint="928374", line="504945", accent="FABD2F", keyword="FB4934",
        string="B8BB26", number="D79921", comment="928374",
        selection="504945", ok="8EC07C", warn="FABD2F", err="FB4934",
        top_bg="3C3836", top_text="EBDBB2", tab_active="FABD2F",
        tab_inactive="A89984", status_bg="32302F", status_text="A89984",
        badge_bg="504945", badge_text="EBDBB2", cursor="EBDBB2",
        brand="FABD2F", function="83A598"),
    "gruvlight.cfg": dict(name="Gruvbox Light",
        bg="FBF1C7", surface="F2E5BC", text="3C3836", muted="7C6F64",
        faint="928374", line="D5C4A1", accent="B57614", keyword="9D0006",
        string="79740E", number="B57614", comment="928374",
        selection="EBDBB2", ok="427B58", warn="B57614",
        err="9D0006", top_bg="F2E5BC", top_text="3C3836",
        tab_active="B57614", tab_inactive="7C6F64", status_bg="F2E5BC",
        status_text="7C6F64", badge_bg="EBDBB2",
        badge_text="3C3836", cursor="3C3836", brand="B57614",
        function="076678"),
    "nord.cfg": dict(name="Nord",
        bg="2E3440", surface="3B4252", text="D8DEE9", muted="81A1C1",
        faint="616E88", line="434C5E", accent="88C0D0", keyword="B48EAD",
        string="A3BE8C", number="EBCB8B", comment="616E88",
        selection="434C5E", ok="A3BE8C", warn="EBCB8B", err="BF616A",
        top_bg="3B4252", top_text="ECEFF4", tab_active="88C0D0",
        tab_inactive="81A1C1", status_bg="3B4252", status_text="81A1C1",
        badge_bg="434C5E", badge_text="ECEFF4", cursor="D8DEE9",
        brand="88C0D0", function="81A1C1"),
    "dracula.cfg": dict(name="Dracula",
        bg="282A36", surface="44475A", text="F8F8F2", muted="6272A4",
        faint="6272A4", line="44475A", accent="BD93F9", keyword="FF79C6",
        string="50FA7B", number="F1FA8C", comment="6272A4",
        selection="525A7A", ok="50FA7B", warn="F1FA8C", err="FF5555",
        top_bg="21222C", top_text="F8F8F2", tab_active="BD93F9",
        tab_inactive="6272A4", status_bg="21222C", status_text="6272A4",
        badge_bg="44475A", badge_text="8BE9FD", cursor="F8F8F2",
        brand="FF79C6", function="8BE9FD"),
    "soldark.cfg": dict(name="Solarized Dark",
        bg="002B36", surface="073642", text="93A1A1", muted="657B83",
        faint="586E75", line="073642", accent="268BD2", keyword="B58900",
        string="859900", number="D33682", comment="586E75",
        selection="0F4C5C", ok="859900", warn="B58900", err="DC322F",
        top_bg="073642", top_text="93A1A1", tab_active="268BD2",
        tab_inactive="657B83", status_bg="073642", status_text="657B83",
        badge_bg="073642", badge_text="2AA198", cursor="93A1A1",
        brand="268BD2", function="2AA198"),
    "sollight.cfg": dict(name="Solarized Light",
        bg="FDF6E3", surface="EEE8D5", text="657B83", muted="93A1A1",
        faint="839496", line="EEE8D5", accent="268BD2", keyword="B58900",
        string="859900", number="D33682", comment="839496",
        selection="DDD6C1", ok="859900", warn="B58900", err="DC322F",
        top_bg="EEE8D5", top_text="586E75", tab_active="268BD2",
        tab_inactive="93A1A1", status_bg="EEE8D5", status_text="93A1A1",
        badge_bg="EEE8D5", badge_text="2AA198", cursor="586E75",
        brand="268BD2", function="2AA198"),
    "onedark.cfg": dict(name="One Dark",
        bg="282C34", surface="3E4451", text="ABB2BF", muted="5C6370",
        faint="4B5263", line="3E4451", accent="61AFEF", keyword="C678DD",
        string="98C379", number="D19A66", comment="5C6370",
        selection="4B5263", ok="98C379", warn="E5C07B", err="E06C75",
        top_bg="21252B", top_text="ABB2BF", tab_active="61AFEF",
        tab_inactive="5C6370", status_bg="21252B", status_text="5C6370",
        badge_bg="3E4451", badge_text="56B6C2", cursor="528BFF",
        brand="61AFEF", function="56B6C2"),
    "rosepine.cfg": dict(name="Rose Pine",
        bg="191724", surface="1F1D2E", text="E0DEF4", muted="908CAA",
        faint="6E6A86", line="403D52", accent="C4A7E7", keyword="EB6F92",
        string="9CCFD8", number="F6C177", comment="6E6A86",
        selection="403D52", ok="9CCFD8", warn="F6C177", err="EB6F92",
        top_bg="1F1D2E", top_text="E0DEF4", tab_active="C4A7E7",
        tab_inactive="908CAA", status_bg="1F1D2E", status_text="908CAA",
        badge_bg="26233A", badge_text="9CCFD8", cursor="E0DEF4",
        brand="C4A7E7", function="9CCFD8"),
    "kanagawa.cfg": dict(name="Kanagawa",
        bg="1F1F28", surface="2A2A37", text="DCD7BA", muted="727169",
        faint="54546D", line="363646", accent="7E9CD8", keyword="957FB8",
        string="98BB6C", number="D27E99", comment="727169",
        selection="2D4F67", ok="98BB6C", warn="E6C384", err="E82424",
        top_bg="16161D", top_text="DCD7BA", tab_active="7FB4CA",
        tab_inactive="727169", status_bg="2A2A37", status_text="727169",
        badge_bg="363646", badge_text="7FB4CA", cursor="C8C093",
        brand="7E9CD8", function="7AA89F"),
    "ayumirage.cfg": dict(name="Ayu Mirage",
        bg="1F2430", surface="2A3040", text="CBCCC6", muted="707A8A",
        faint="5C6773", line="33415E", accent="73D0FF", keyword="FFA759",
        string="A6CC70", number="FFCC66", comment="5C6773",
        selection="33415E", ok="A6CC70", warn="FAD07B", err="ED8274",
        top_bg="191E2A", top_text="CBCCC6", tab_active="73D0FF",
        tab_inactive="707A8A", status_bg="2A3040", status_text="707A8A",
        badge_bg="33415E", badge_text="95E6CB", cursor="FFCC66",
        brand="73D0FF", function="95E6CB"),
    "monokai.cfg": dict(name="Monokai",
        bg="272822", surface="3E3D32", text="F8F8F2", muted="75715E",
        faint="5E5C52", line="49483E", accent="F92672", keyword="F92672",
        string="E6DB74", number="AE81FF", comment="75715E",
        selection="49483E", ok="A6E22E", warn="E6DB74", err="F92672",
        top_bg="1E1F1C", top_text="F8F8F2", tab_active="A6E22E",
        tab_inactive="75715E", status_bg="1E1F1C", status_text="75715E",
        badge_bg="49483E", badge_text="66D9EF", cursor="F8F8F0",
        brand="F92672", function="66D9EF"),
    "everforest.cfg": dict(name="Everforest",
        bg="2D353B", surface="343F44", text="D3C6AA", muted="859289",
        faint="7A8478", line="475258", accent="A7C080", keyword="E67E80",
        string="A7C080", number="DBBC7F", comment="7A8478",
        selection="475258", ok="A7C080", warn="DBBC7F", err="E67E80",
        top_bg="232A2E", top_text="D3C6AA", tab_active="A7C080",
        tab_inactive="859289", status_bg="343F44", status_text="859289",
        badge_bg="475258", badge_text="83C092", cursor="D3C6AA",
        brand="A7C080", function="7FBBB3"),
}


def main() -> int:
    out = Path(__file__).resolve().parent.parent / "ide" / "themes"
    out.mkdir(parents=True, exist_ok=True)
    for filename, values in THEMES.items():
        assert filename.endswith(".cfg") and len(filename) <= 14, filename
        missing = [role for role in ROLES if role not in values]
        assert not missing, (filename, missing)
        for role in ROLES:
            value = values[role]
            assert len(value) == 6 and all(c in "0123456789ABCDEF" for c in value), (filename, role, value)
        lines = [f"# {values['name']} - shared LavaX UI palette.", f"name={values['name']}"]
        lines += [f"{role}={values[role]}" for role in ROLES]
        (out / filename).write_text("\n".join(lines) + "\n", encoding="ascii")
        print(f"wrote {filename} ({len(lines)} lines)")
    # Remove the pre-Ghostty themes so the picker stays curated.
    for legacy in ("blueprint.cfg", "flat.cfg", "phosphor.cfg"):
        path = out / legacy
        if path.exists():
            path.unlink()
            print(f"removed legacy {legacy}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
