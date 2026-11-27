import json
import re
from pathlib import Path
from pygls.lsp.server import LanguageServer
from lsprotocol import types

ls = LanguageServer("hovercraft", "v0.1.0")

def load_dictionary():
    workspace_root = Path.cwd()
    dict_path = workspace_root / ".data" / "hovercraft.cpp.json"
    keyword_map = {}

    if dict_path.exists():
        print(f"✅ 找到词典文件：{dict_path}")
        with open(dict_path, "r", encoding="utf-8") as f:
            data = json.load(f)
        for item in data:
            kw = item["keyword"]
            desc = item["description"]
            keyword_map[kw] = desc
        print(f"✅ 已加载关键词：{list(keyword_map.keys())}")
    else:
        print(f"❌ 词典文件不存在：{dict_path}")
    return keyword_map

keyword_dict = load_dictionary()

@ls.feature(types.TEXT_DOCUMENT_HOVER)
def hover(ls: LanguageServer, params: types.HoverParams):
    print("==== HOVER 请求触发 ====")
    uri = params.text_document.uri
    pos = params.position
    doc = ls.workspace.get_text_document(uri)
    line_text = doc.lines[pos.line]

    hover_word = None
    for m in re.finditer(r"[a-zA-Z_][a-zA-Z0-9_]*", line_text):
        if m.start() <= pos.character <= m.end():
            hover_word = m.group()
            break
    print(f"识别单词：{hover_word}")

    if hover_word and hover_word in keyword_dict:
        return types.Hover(
            contents=types.MarkupContent(
                kind=types.MarkupKind.Markdown,
                value=f"**{hover_word}**\n\n{keyword_dict[hover_word]}"
            )
        )
    return None

if __name__ == "__main__":
    ls.start_io()
