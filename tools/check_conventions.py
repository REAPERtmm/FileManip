#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Contrôles de conventions FileManip que clang-tidy ne sait pas faire.

Périmètre : main.cpp, include/ et src/ (le reste du dépôt est ignoré).

Règles :
  file-name        fichiers et dossiers de include/ et src/ en snake_case
  pragma-once      chaque header commence par #pragma once
  include-style    #include <...> partout, jamais de guillemets ni de ".."
  todo-format      "TODO:" dans les commentaires
  forbidden-word   mots interdits dans les identifiants (bloc, endianess...)
  acronym-prefix   un type ne commence pas par un acronyme (il passe en suffixe)
  acronym-suffix   un acronyme final collé à un type devient _ACRONYME
  type-underscore  un seul underscore dans un type, suivi d'un suffixe en MAJUSCULES
  type-suffix      le suffixe doit figurer dans tools/acronyms.txt
  acronym-case     pas de "Png", "Bmp", "Zlib"... dans un identifiant
  pointer-prefix   membre pointeur : pNom (public) / mp_nom (privé, protégé) ;
                   le préfixe est interdit sur un membre qui n'est pas un pointeur

Une ligne qui contient NOLINT, ou qui suit une ligne NOLINTNEXTLINE, est ignorée.
Code de sortie : 1 s'il y a des violations (sauf avec --no-fail).
"""
from __future__ import annotations

import argparse
import re
import sys
from collections import Counter
from pathlib import Path

HEADER_EXT = {".h", ".hpp", ".inl"}
SOURCE_EXT = {".cpp", ".cc", ".cxx"} | HEADER_EXT
SNAKE = re.compile(r"^[a-z][a-z0-9]*(?:_[a-z0-9]+)*$")
TYPE_SUFFIX = re.compile(r"^[A-Z][A-Za-z0-9]*_([A-Z0-9]+)$")
WORD = re.compile(r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|[0-9]+")
PTR_PUBLIC = re.compile(r"^p[A-Z][A-Za-z0-9]*$")
PTR_PRIVATE = re.compile(r"^mp_[a-z][A-Za-z0-9]*$")
SCAN_DIRS = ("include", "src")  # dossiers analysés à la racine du dépôt
INCLUDE = re.compile(r'^\s*#\s*include\s*(["<])([^">]*)[">]')
LEXEMES = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
FORBIDDEN = {"bloc": "block", "blocs": "blocks", "endianess": "endianness"}


def words(name: str) -> list[str]:
    return WORD.findall(name)


class Report:
    def __init__(self) -> None:
        self.items: dict[tuple, None] = {}

    def add(self, path: Path, line: int, col: int, rule: str, msg: str) -> None:
        self.items[(str(path), line, col, rule, msg)] = None

    def sorted(self) -> list[tuple]:
        return sorted(self.items)


class Checker:
    def __init__(self, root: Path, acronym_file: Path) -> None:
        self.root = root.resolve()
        self.report = Report()
        self._lines: dict[Path, list[str]] = {}
        strong, weak = [], []
        for raw in acronym_file.read_text(encoding="utf-8").splitlines():
            s = raw.split("#", 1)[0].strip()
            if not s:
                continue
            (weak if s.startswith("~") else strong).append(s.lstrip("~"))
        self.acr_all = sorted(set(strong + weak), key=lambda a: (-len(a), a))
        self.acr_set = set(self.acr_all)
        self.title = {a.capitalize(): a for a in strong}

    # ---------------------------------------------------------------- utilitaires
    def rel(self, path: Path) -> Path:
        try:
            return path.resolve().relative_to(self.root)
        except ValueError:
            return path

    def scope(self) -> list[Path]:
        files = []
        main = self.root / "main.cpp"
        if main.exists():
            files.append(main)
        for d in SCAN_DIRS:
            base = self.root / d
            if base.exists():
                files += sorted(p for p in base.rglob("*") if p.is_file() and p.suffix in SOURCE_EXT)
        return files

    def lines(self, path: Path) -> list[str]:
        path = path.resolve()
        if path not in self._lines:
            if path.is_file():
                self._lines[path] = path.read_text(encoding="utf-8-sig", errors="replace").splitlines()
            else:
                self._lines[path] = []  # dossier : rien à lire, donc aucun NOLINT possible
        return self._lines[path]

    def suppressed(self, path: Path, line: int) -> bool:
        ls = self.lines(path)
        if 1 <= line <= len(ls) and "NOLINT" in ls[line - 1]:
            return True
        return line >= 2 and line - 2 < len(ls) and "NOLINTNEXTLINE" in ls[line - 2]

    def add(self, path: Path, line: int, col: int, rule: str, msg: str) -> None:
        if not self.suppressed(path, line):
            self.report.add(self.rel(path), line, col, rule, msg)

    # ------------------------------------------------------------ règles textuelles
    def check_names(self) -> None:
        paths = [self.root / "main.cpp"] if (self.root / "main.cpp").exists() else []
        for d in SCAN_DIRS:
            base = self.root / d
            if base.exists():
                paths += sorted(p for p in base.rglob("*") if p.name != "__pycache__")
        flagged: set[Path] = set()
        for p in paths:
            if any(parent in flagged for parent in p.parents):
                continue  # dossier déjà signalé : inutile de répéter pour chaque fichier dedans
            parts = list(p.relative_to(self.root).parts)
            for i, part in enumerate(parts):
                is_last = i == len(parts) - 1
                stem = part.split(".")[0] if (is_last and p.is_file()) else part
                if part in SCAN_DIRS and i == 0:
                    continue
                if not SNAKE.match(stem):
                    bad = self.root.joinpath(*parts[: i + 1])
                    self.add(bad, 1, 1, "file-name", f"'{part}' doit être en snake_case")
                    flagged.add(bad)
                    break

    def check_text(self, path: Path) -> None:
        text = path.read_text(encoding="utf-8-sig", errors="replace")
        # pragma once
        if path.suffix in HEADER_EXT:
            in_block, ok = False, False
            for n, raw in enumerate(text.splitlines(), 1):
                s = raw.strip()
                if in_block:
                    in_block = "*/" not in s
                    continue
                if not s or s.startswith("//"):
                    continue
                if s.startswith("/*"):
                    in_block = "*/" not in s
                    continue
                ok = s.startswith("#pragma once")
                if not ok:
                    self.add(path, n, 1, "pragma-once", "#pragma once attendu en première ligne de code")
                break
            else:
                if not ok:
                    self.add(path, 1, 1, "pragma-once", "#pragma once attendu")
        # includes
        for n, raw in enumerate(text.splitlines(), 1):
            m = INCLUDE.match(raw)
            if not m:
                continue
            quote, target = m.group(1), m.group(2)
            if quote == '"':
                self.add(path, n, 1, "include-style", f'#include "{target}" : utiliser #include <...>')
            elif ".." in target.split("/") or "\\" in target:
                self.add(path, n, 1, "include-style", f"#include <{target}> : pas de chemin relatif")
        # TODO: dans les commentaires
        for m in LEXEMES.finditer(text):
            lexeme = m.group(0)
            if not lexeme.startswith(("//", "/*")):
                continue
            for t in re.finditer(r"\bTODO\b(?!:)", lexeme):
                line = text.count("\n", 0, m.start() + t.start()) + 1
                self.add(path, line, 1, "todo-format", "écrire 'TODO:' (deux-points collés)")

    # ------------------------------------------------------------ règles sur l'AST
    def check_type_name(self, path: Path, line: int, col: int, name: str, is_enum: bool) -> None:
        base = name[1:] if is_enum and re.match(r"E[A-Z]", name) else name
        for a in self.acr_all:
            if base.startswith(a) and (len(base) == len(a) or not base[len(a)].islower()):
                self.add(path, line, col, "acronym-prefix",
                         f"{name} : acronyme {a} en préfixe, le déplacer en suffixe (_{a})")
                break
        if "_" in base:
            m = TYPE_SUFFIX.match(base)
            if not m:
                self.add(path, line, col, "type-underscore",
                         f"{name} : un seul underscore autorisé, suivi d'un suffixe en MAJUSCULES")
            elif m.group(1) not in self.acr_set:
                self.add(path, line, col, "type-suffix",
                         f"{name} : suffixe {m.group(1)} absent de tools/acronyms.txt")
        else:
            for a in self.acr_all:
                if base.endswith(a) and len(base) > len(a):
                    self.add(path, line, col, "acronym-suffix",
                             f"{name} : acronyme {a} collé à la fin, écrire {name[: -len(a)]}_{a}")
                    break

    def check_identifier(self, path: Path, line: int, col: int, name: str) -> None:
        if name.startswith("operator") or name.startswith("~"):
            return
        for w in words(name):
            if w.lower() in FORBIDDEN:
                self.add(path, line, col, "forbidden-word", f"{name} : '{w}' → '{FORBIDDEN[w.lower()]}'")
            if w in self.title:
                self.add(path, line, col, "acronym-case", f"{name} : '{w}' → '{self.title[w]}'")

    def check_pointer_member(self, path: Path, line: int, col: int, cursor, cindex) -> None:
        name = cursor.spelling
        if not name:
            return
        t = cursor.type.get_canonical()
        if t.is_const_qualified():
            return  # un membre const est une constante (UPPER_SNAKE)
        is_ptr = t.kind == cindex.TypeKind.POINTER and t.get_pointee().get_canonical().kind not in (
            cindex.TypeKind.FUNCTIONPROTO, cindex.TypeKind.FUNCTIONNOPROTO)
        access = cursor.access_specifier
        public = access in (cindex.AccessSpecifier.PUBLIC, cindex.AccessSpecifier.INVALID)
        pattern = PTR_PUBLIC if public else PTR_PRIVATE
        expected = "pNom" if public else "mp_nom"
        if is_ptr and not pattern.match(name):
            self.add(path, line, col, "pointer-prefix", f"{name} : membre pointeur, attendu {expected}")
        elif not is_ptr and (PTR_PUBLIC.match(name) if public else PTR_PRIVATE.match(name)):
            self.add(path, line, col, "pointer-prefix",
                     f"{name} : préfixe de pointeur sur un membre qui n'en est pas un")

    def check_ast(self, files: list[Path], verbose: bool) -> None:
        try:
            from clang import cindex
        except ImportError:
            print("libclang absent : pip install libclang", file=sys.stderr)
            raise SystemExit(2)
        K = cindex.CursorKind
        type_kinds = {K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL, K.ENUM_DECL,
                      K.TYPE_ALIAS_DECL, K.TYPEDEF_DECL, K.CLASS_TEMPLATE}
        named_kinds = type_kinds | {K.FUNCTION_DECL, K.CXX_METHOD, K.FUNCTION_TEMPLATE, K.FIELD_DECL,
                                    K.VAR_DECL, K.PARM_DECL, K.ENUM_CONSTANT_DECL}
        in_scope = {p.resolve() for p in files}
        args = ["-x", "c++", "-std=c++20", f"-I{self.root / 'include'}",
                "-Wno-pragma-once-outside-header", '-DRESOURCES_DIR="x"']
        index = cindex.Index.create()
        seen: set[tuple] = set()
        for f in files:
            tu = index.parse(str(f), args=args)
            if verbose:
                for d in tu.diagnostics:
                    if d.severity >= 3:
                        print(f"[libclang] {d}", file=sys.stderr)
            for c in tu.cursor.walk_preorder():
                if c.kind not in named_kinds or not c.spelling or c.location.file is None:
                    continue
                if c.spelling.startswith("("):
                    continue  # "(anonymous union at ...)" : déclaration sans nom
                path = Path(c.location.file.name).resolve()
                if path not in in_scope:
                    continue
                key = (path, c.location.line, c.location.column, c.spelling)
                if key in seen:
                    continue
                seen.add(key)
                line, col, name = c.location.line, c.location.column, c.spelling
                if c.kind in type_kinds:
                    self.check_type_name(path, line, col, name, c.kind == K.ENUM_DECL)
                self.check_identifier(path, line, col, name)
                if c.kind == K.FIELD_DECL:
                    self.check_pointer_member(path, line, col, c, cindex)


def main() -> int:
    here = Path(__file__).resolve().parent
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", type=Path, default=here.parent,
                    help="racine du dépôt (défaut : dossier parent de tools/)")
    ap.add_argument("--acronyms", type=Path, default=here / "acronyms.txt")
    ap.add_argument("--no-fail", action="store_true", help="toujours sortir avec le code 0")
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args()

    chk = Checker(args.root, args.acronyms)
    files = chk.scope()
    chk.check_names()
    for f in files:
        chk.check_text(f)
    chk.check_ast([f for f in files], args.verbose)

    items = chk.report.sorted()
    for path, line, col, rule, msg in items:
        print(f"{path}:{line}:{col}: error: [{rule}] {msg}")
    counts = Counter(i[3] for i in items)
    print(f"\n{len(items)} violation(s) dans {len({i[0] for i in items})} fichier(s)")
    for rule, n in sorted(counts.items(), key=lambda kv: (-kv[1], kv[0])):
        print(f"  {rule:16} {n}")
    return 0 if (not items or args.no_fail) else 1


if __name__ == "__main__":
    sys.exit(main())
