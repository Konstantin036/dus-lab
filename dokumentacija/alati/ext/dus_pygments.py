"""Boje isticanja koda, uskladjene sa paletom sajta (dokumentacija/stranice/_static/css/dus.css).

Malo boja: kljucne reci i tipovi plavo, brojevi i makroi tamno narandzasto, komentari sivo.
Kontrast svake boje prema pozadini bloka koda je bar 4.5:1 (WCAG AA).
"""
from pygments.style import Style
from pygments.token import (Comment, Error, Generic, Keyword, Name, Number, Operator,
                            Punctuation, String, Text, Whitespace)


class DusLight(Style):
    name = "dus-light"
    background_color = "#f6f8fa"
    highlight_color = "#fff1e6"
    line_number_color = "#8a94a3"
    styles = {
        Text: "#16202c",
        Whitespace: "#16202c",
        Comment: "italic #5f6b7a",
        Comment.Preproc: "noitalic #8a3b06",
        Comment.PreprocFile: "noitalic #1d6b3a",
        Keyword: "#0b4f8f",
        Keyword.Type: "#0b4f8f",
        Name: "#16202c",
        Name.Function: "#16202c bold",
        Name.Builtin: "#0b4f8f",
        Name.Constant: "#8a3b06",
        Name.Label: "#8a3b06",
        Number: "#8a3b06",
        String: "#1d6b3a",
        String.Char: "#1d6b3a",
        Operator: "#3d4856",
        Punctuation: "#3d4856",
        Generic.Emph: "italic",
        Generic.Strong: "bold",
        Error: "#b3261e",
    }


class DusDark(Style):
    name = "dus-dark"
    background_color = "#141a22"
    highlight_color = "#2b1f18"
    line_number_color = "#6e7b8c"
    styles = {
        Text: "#dfe5ec",
        Whitespace: "#dfe5ec",
        Comment: "italic #8b97a7",
        Comment.Preproc: "noitalic #ffad7a",
        Comment.PreprocFile: "noitalic #8fd19e",
        Keyword: "#8cc2f5",
        Keyword.Type: "#8cc2f5",
        Name: "#dfe5ec",
        Name.Function: "#ffffff bold",
        Name.Builtin: "#8cc2f5",
        Name.Constant: "#ffad7a",
        Name.Label: "#ffad7a",
        Number: "#ffad7a",
        String: "#8fd19e",
        String.Char: "#8fd19e",
        Operator: "#b6c1ce",
        Punctuation: "#b6c1ce",
        Generic.Emph: "italic",
        Generic.Strong: "bold",
        Error: "#ff8a80",
    }
